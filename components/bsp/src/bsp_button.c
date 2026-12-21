// components/bsp/src/bsp_button.c
// [YN056 port] 三个独立 GPIO 按键,物理键位(左→右)= GPIO3 / GPIO0 / GPIO4。
// v8: UP=GPIO3(最左,向左+音量减) / OK=GPIO0(中间,确定) / DOWN=GPIO4(最右,向右+音量加,BOOT)。
// 音量符号已在 v6 翻好(UP->音量减, DOWN->音量加),本次不动音量,只重排 GPIO。
// 唤醒脚固定 BOOT 键 GPIO4(见 bsp_pins.h BSP_WAKE_GPIO),与确定解耦。
// 原版是 ADC 三键共用一脚;YN056 是独立 GPIO,改用 iot_button 的 GPIO 设备。
// 为保持上层接口不变,bsp_button_read_mv() 用 GPIO 电平模拟原 ADC 电压语义:
//   松开 -> 3000mV;按下 UP->80 / DOWN->300 / OK->600 mV
//   ⚠ 必须与 BSP_BTN_MV_TABLE 区间顺序一致:button_from_mv() 把
//   [0,150)→语义0(UP), [150,450)→语义1(DOWN), [450,1000)→语义2(OK)。
//   原 {600,300,80} 导致 UP↔OK 对调,是历次改键"越改越乱"的根因。
#include "bsp_button.h"
#include "bsp_pins.h"
#include "iot_button.h"
#include "button_gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/gpio.h"

static const char *TAG = "bsp_btn";

#define BSP_BTN_PANEL_GLITCH_US (600 * 1000)
static volatile int64_t s_ignore_until_us = 0;
static int s_last_logged_gpio = -1;  // [诊断] 按键按下沿去重

static button_handle_t s_btn[BSP_BTN_COUNT];
static bsp_btn_cb_t    s_cb;
static void           *s_user;

// YN056 三键对应的 GPIO,顺序与 bsp_btn_t 枚举一致 (UP/DOWN/OK)
static const int BTN_GPIO[BSP_BTN_COUNT] = {
    BSP_BTN_UP_GPIO,
    BSP_BTN_DOWN_GPIO,
    BSP_BTN_OK_GPIO,
};
// 按下时回报的伪电压:索引顺序=UP/DOWN/OK,必须与 BSP_BTN_MV_TABLE 区间对齐。
// UP=80→区间[0,150)→语义0(UP); DOWN=300→区间[150,450)→语义1(DOWN);
// OK=600→区间[450,1000)→语义2(OK)。
static const uint16_t BTN_PRESSED_MV[BSP_BTN_COUNT] = { 80, 300, 600 };
#define BTN_RELEASED_MV 3000

static const char *btn_name(int idx) {
    return idx == 0 ? "UP(左/音量减)" : (idx == 1 ? "DOWN(右/音量加)" : "OK(确定)");
}
static void on_event(void *arg, void *usr_data, bsp_btn_ev_t ev) {
    (void)arg;
    if (!s_cb) return;
    const int idx = (int)(intptr_t)usr_data;
    // [诊断] 按键按下时打印语义与 GPIO,用于客观定位物理键位(可长期保留,无害)
    if (ev == BSP_BTN_PRESS) {
        ESP_LOGI(TAG, ">>> 按键按下 sem=%s (idx=%d, GPIO%d)", btn_name(idx), idx, BTN_GPIO[idx]);
    }
    s_cb((bsp_btn_t)idx, ev, s_user);
}
static void cb_press  (void *a, void *u) { on_event(a, u, BSP_BTN_PRESS);   }
static void cb_release(void *a, void *u) { on_event(a, u, BSP_BTN_RELEASE); }
static void cb_click  (void *a, void *u) { on_event(a, u, BSP_BTN_CLICK);   }
static void cb_double (void *a, void *u) { on_event(a, u, BSP_BTN_DOUBLE);  }
static void cb_long   (void *a, void *u) { on_event(a, u, BSP_BTN_LONG);    }
static void cb_long_up(void *a, void *u) { on_event(a, u, BSP_BTN_LONG_UP); }

esp_err_t bsp_button_init(bsp_btn_cb_t cb, void *user) {
    s_cb = cb; s_user = user;

    for (int i = 0; i < BSP_BTN_COUNT; i++) {
        button_config_t bc = {
            .long_press_time  = 500,
            .short_press_time = 0,
        };
        button_gpio_config_t gc = {
            .gpio_num = BTN_GPIO[i],
            .active_level = BSP_BTN_ACTIVE_LEVEL,
            .enable_power_save = false,
            .disable_pull = false,
        };
        esp_err_t e = iot_button_new_gpio_device(&bc, &gc, &s_btn[i]);
        if (e != ESP_OK || !s_btn[i]) {
            ESP_LOGE(TAG, "按键 %d (GPIO%d) 创建失败: %s",
                     i, BTN_GPIO[i], esp_err_to_name(e));
            return e == ESP_OK ? ESP_FAIL : e;
        }
        if (cb) {
            void *idx = (void *)(intptr_t)i;
            iot_button_register_cb(s_btn[i], BUTTON_PRESS_DOWN,       NULL, cb_press,   idx);
            iot_button_register_cb(s_btn[i], BUTTON_PRESS_UP,         NULL, cb_release, idx);
            iot_button_register_cb(s_btn[i], BUTTON_SINGLE_CLICK,     NULL, cb_click,   idx);
            iot_button_register_cb(s_btn[i], BUTTON_DOUBLE_CLICK,     NULL, cb_double,  idx);
            iot_button_register_cb(s_btn[i], BUTTON_LONG_PRESS_START, NULL, cb_long,    idx);
            iot_button_register_cb(s_btn[i], BUTTON_LONG_PRESS_UP,    NULL, cb_long_up, idx);
        }
        ESP_LOGI(TAG, "按键 %d -> GPIO%d 就绪", i, BTN_GPIO[i]);
    }
    return ESP_OK;
}

void bsp_button_suppress_panel_glitch(void) {
    s_ignore_until_us = esp_timer_get_time() + BSP_BTN_PANEL_GLITCH_US;
}

int bsp_button_read_mv(void) {
    if (esp_timer_get_time() < s_ignore_until_us) return -1;  // 抑制窗内不可信
    // 返回"当前按下键"的伪电压;多键同按时取最小索引,松开返回高电平。
    for (int i = 0; i < BSP_BTN_COUNT; i++) {
        if (gpio_get_level((gpio_num_t)BTN_GPIO[i]) == BSP_BTN_ACTIVE_LEVEL) {
            // [诊断] 按下沿打印一次:物理GPIO + 伪电压 -> 识别语义(可长期保留)
            if (s_last_logged_gpio != BTN_GPIO[i]) {
                s_last_logged_gpio = BTN_GPIO[i];
                ESP_LOGI(TAG, ">>> 物理按键 GPIO%d 按下 -> %dmV -> 识别为 %s",
                         BTN_GPIO[i], BTN_PRESSED_MV[i], btn_name(i));
            }
            return BTN_PRESSED_MV[i];
        }
    }
    s_last_logged_gpio = -1;
    return BTN_RELEASED_MV;
}
