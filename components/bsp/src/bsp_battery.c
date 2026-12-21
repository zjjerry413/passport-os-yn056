// components/bsp/src/bsp_battery.c
// [YN056 port] 电量检测:ADC1_CH0 (GPIO1) 分压采样 + GPIO7 充电指示。
// YN056 没有 CW2017 电量计(原 FoloToy-Card 才有),原版小智固件用 ADC 读电池。
// 这里移植原版 webdav-player 的 power_manager.h 算法,保持 passport-os 的
// bsp_battery_* API 不变,上层 UI/低电量保护/亮度全部无需改动。
#include "bsp_battery.h"
#include "bsp_pins.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include <stdbool.h>

static const char *TAG = "bsp_batt";

static adc_oneshot_unit_handle_t s_adc;
static SemaphoreHandle_t s_lock;
static int s_soc = -1;         // 当前显示 SOC(%)
static int s_mv  = -1;         // 电池电压(mV)
static bool s_charging = false;

// YN056 原厂小智固件的 ADC 值→电量百分比表(12bit, ADC_ATTEN_DB_12)。
// 来自 webdav-player/main/boards/yeniu/yn056/power_manager.h,真机标定过。
static const struct {
    uint16_t adc;
    uint8_t  level;
} kBatteryLevels[] = {
    {1970, 0},
    {2062, 20},
    {2154, 40},
    {2246, 60},
    {2338, 80},
    {2430, 100},
};
#define kBatteryLevelCount (sizeof(kBatteryLevels) / sizeof(kBatteryLevels[0]))

esp_err_t bsp_battery_init(void) {
    if (!s_lock) s_lock = xSemaphoreCreateMutex();

    // 充电脚:高电平=充电中
    gpio_config_t gc = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << BSP_BATTERY_CHARGING_GPIO),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
    };
    gpio_config(&gc);
    s_charging = (gpio_get_level(BSP_BATTERY_CHARGING_GPIO) == 1);

    // ADC1 单次转换
    adc_oneshot_unit_init_cfg_t ucfg = {
        .unit_id = BSP_BATTERY_ADC_UNIT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    esp_err_t e = adc_oneshot_new_unit(&ucfg, &s_adc);
    if (e != ESP_OK) { ESP_LOGE(TAG, "ADC 单元创建失败: %s", esp_err_to_name(e)); return e; }

    adc_oneshot_chan_cfg_t chcfg = {
        .atten = BSP_BATTERY_ADC_ATTEN,
        .bitwidth = BSP_BATTERY_ADC_WIDTH,
    };
    e = adc_oneshot_config_channel(s_adc, BSP_BATTERY_ADC_CH, &chcfg);
    if (e != ESP_OK) { ESP_LOGE(TAG, "ADC 通道配置失败: %s", esp_err_to_name(e)); return e; }

    bsp_battery_poll();
    ESP_LOGI(TAG, "YN056 ADC 电量检测就绪: ADC1_CH%d(GPIO%d), 充电脚 GPIO%d, charging=%d",
             BSP_BATTERY_ADC_CH, BSP_BATTERY_ADC_GPIO,
             BSP_BATTERY_CHARGING_GPIO, s_charging);
    bsp_battery_log_status();
    return ESP_OK;
}

void bsp_battery_poll(void) {
    if (!s_adc) return;
    if (s_lock && xSemaphoreTake(s_lock, pdMS_TO_TICKS(200)) != pdTRUE) return;

    s_charging = (gpio_get_level(BSP_BATTERY_CHARGING_GPIO) == 1);

    // 多次采样取平均,抑制噪声
    const int kSamples = 5;
    int raw_sum = 0;
    for (int i = 0; i < kSamples; i++) {
        int raw = 0;
        if (adc_oneshot_read(s_adc, BSP_BATTERY_ADC_CH, &raw) == ESP_OK) raw_sum += raw;
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    const int avg = raw_sum / kSamples;

    // 电压:统一用原版 ADC 查找表区间(1970..2430 ↔ 约 3500..4200mV)线性映射。
    // 分压比未知,不用 adc_cali 的引脚电压直接换算,避免给出离谱电压影响
    // companion_api 上报与低电量判断。SOC 已经由同一张表给出,两者一致。
    const int lo_adc = kBatteryLevels[0].adc;                       // 1970
    const int hi_adc = kBatteryLevels[kBatteryLevelCount - 1].adc;  // 2430
    if (avg <= lo_adc) s_mv = 3500;
    else if (avg >= hi_adc) s_mv = 4200;
    else s_mv = 3500 + (avg - lo_adc) * (4200 - 3500) / (hi_adc - lo_adc);

    // SOC:用原版标定的 ADC 值表线性插值(与供电电压解耦,真机更准)
    int level;
    if (avg < kBatteryLevels[0].adc) {
        level = 0;
    } else if (avg >= kBatteryLevels[kBatteryLevelCount - 1].adc) {
        level = 100;
    } else {
        level = 0;
        for (size_t i = 0; i + 1 < kBatteryLevelCount; i++) {
            if (avg >= kBatteryLevels[i].adc && avg < kBatteryLevels[i + 1].adc) {
                float ratio = (float)(avg - kBatteryLevels[i].adc) /
                              (kBatteryLevels[i + 1].adc - kBatteryLevels[i].adc);
                level = kBatteryLevels[i].level + ratio *
                        (kBatteryLevels[i + 1].level - kBatteryLevels[i].level);
                break;
            }
        }
    }
    s_soc = level;
    if (s_lock) xSemaphoreGive(s_lock);
}

int bsp_battery_soc(void) { return s_soc; }
int bsp_battery_mv(void)  { return s_mv; }

esp_err_t bsp_battery_prepare_sleep(void) {
    // ADC 方案无电量计需要挂起,直接返回成功。
    return ESP_OK;
}

void bsp_battery_log_status(void) {
    ESP_LOGI(TAG, "Battery: soc=%d%% voltage=%dmV charging=%d (ADC avg-based, YN056)",
             s_soc, s_mv, s_charging);
}
