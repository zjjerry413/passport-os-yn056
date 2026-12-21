// components/bsp/include/bsp_pins.h
// FoloToy-Card 硬件引脚与参数的【单一事实来源】。换板/改硬件只需改这一个文件。
// 每项都注明"为什么是这个值",便于二次开发时判断能不能改。
#pragma once

#include "driver/spi_master.h"
#include "driver/i2c_types.h"
#include "hal/adc_types.h"

// ============================================================================
// [YN056 port] 显示:ST7789 240x240 方屏,4-line SPI
// 引脚取自 YN056 板型 config.h (DISPLAY_*)
// ============================================================================
#define BSP_LCD_W            240
#define BSP_LCD_H            240
#define BSP_LCD_SPI_HOST     SPI2_HOST
#define BSP_LCD_MOSI         40
#define BSP_LCD_SCLK         39
#define BSP_LCD_CS           41
#define BSP_LCD_DC           38
#define BSP_LCD_RST          45
#define BSP_LCD_BL           42          // 背光,LEDC PWM 调光
#define BSP_LCD_PCLK_HZ      (40 * 1000 * 1000)
// ST7789 SCK 空闲低、上升沿采样 → SPI mode 0。
#define BSP_LCD_SPI_MODE     0
// YN056 原厂固件用 ST7789;先按不反色,若画面负片改 1。
#define BSP_LCD_INVERT_COLOR 0
// 方屏无需镜像/翻转。
#define BSP_LCD_MIRROR_X     0
#define BSP_LCD_MIRROR_Y     0
#define BSP_LCD_SWAP_XY      0

// 背光 LEDC 参数
#define BSP_BL_LEDC_TIMER    LEDC_TIMER_0
#define BSP_BL_LEDC_MODE     LEDC_LOW_SPEED_MODE
#define BSP_BL_LEDC_CHANNEL  LEDC_CHANNEL_0
#define BSP_BL_LEDC_RES      LEDC_TIMER_10_BIT
/* 20kHz:移出人耳可听范围。原 5kHz 在主亮度<100% 时会让背光升压电路
   发出可闻嗡鸣(占空比 100% 时为直流不响)。80MHz APB 下 20kHz@10bit 合法。 */
#define BSP_BL_LEDC_FREQ_HZ  20000

// ============================================================================
// [YN056 port] 按键:三个独立 GPIO,低电平按下(内部上拉)
// 物理键位(由用户两次一致锚点锁定,从左到右): GPIO3 / GPIO0 / GPIO4
//   - 物理最左=音量减(两次都确认),音量减只绑 UP 语义 -> 最左=GPIO3
//   - v7 用户实测: 中间=音量加(DOWN) -> 中=GPIO0; 最右=确定(OK) -> 右=GPIO4
// 目标(v8): 最左=向左+音量减, 中间=确定, 最右=向右+音量加。
// 音量符号已在 v6 翻好(UP->音量减, DOWN->音量加),本次不动音量,只重排语义宏:
//   UP(向左/音量减)  = GPIO3 最左键
//   OK(确定)         = GPIO0 中间键
//   DOWN(向右/音量加)= GPIO4 最右键(BOOT)
// 唤醒脚固定 BOOT 键 GPIO4(与"确定"解耦),用户要求保留唤醒键。
// ============================================================================
#define BSP_BTN_COUNT        3
#define BSP_BTN_UP_GPIO      3      // 最左键 — 向左 + 音量减
#define BSP_BTN_DOWN_GPIO    4      // 最右键(BOOT) — 向右 + 音量加
#define BSP_BTN_OK_GPIO      0      // 中间键 — 确定/长按返回
#define BSP_BTN_ACTIVE_LEVEL 0      // 低电平按下
// 深睡唤醒脚固定为物理 BOOT 键 GPIO4,与"确定"语义解耦。
#define BSP_WAKE_GPIO        4

// bsp_button_read_mv() 兼容接口:GPIO 按键没有 ADC 分压,
// 这里用"哪键按下"编码成伪电压,供依赖该接口的 UI 使用。
// 区间索引=语义(0=UP,1=DOWN,2=OK):[0,150)→UP / [150,450)→DOWN / [450,1000)→OK。
// 松开→3000mV(超出所有区间=无按键)。bsp_button.c 的伪电压须与此顺序一致。
#define BSP_BTN_MV_TABLE  { {0, 150}, {150, 450}, {450, 1000} }

// ============================================================================
// [YN056 port] I2C:ES8311 codec (YN056 无 CW2017 电量计,用电量 ADC 代替)
// ============================================================================
#define BSP_I2C_PORT         I2C_NUM_0
#define BSP_I2C_SDA          11
#define BSP_I2C_SCL          12
#define BSP_I2C_ES8311_ADDR  0x18    // 7 位地址(8 位形式为 0x30)
#define BSP_I2C_CW2017_ADDR  0x63    // YN056 无此芯片,保留定义避免编译错误

// ============================================================================
// [YN056 port] 电量:ADC1_CH0 (GPIO1) 分压采样 + GPIO7 充电指示
// 取自 YN056 原厂板型 config.h: BATTERY_ADC_PIN=GPIO1, CHARGING_GPIO=GPIO7
// YN056 无 CW2017 电量计,改用 ADC 电压 + 线性插值估算 SOC。
// ============================================================================
#define BSP_BATTERY_ADC_GPIO   1
#define BSP_BATTERY_ADC_CH     ADC_CHANNEL_0
#define BSP_BATTERY_ADC_UNIT   ADC_UNIT_1
#define BSP_BATTERY_ADC_ATTEN  ADC_ATTEN_DB_12
#define BSP_BATTERY_ADC_WIDTH  ADC_BITWIDTH_12
#define BSP_BATTERY_CHARGING_GPIO 7   // 高电平=正在充电

// ============================================================================
// [YN056 port] 音频:ES8311,I2S 全双工
// 引脚取自 YN056 config.h: MCLK13/WS10/BCLK5/DIN6/DOUT9, PA=GPIO14
// ============================================================================
#define BSP_I2S_PORT         I2S_NUM_0
#define BSP_I2S_MCLK         13
#define BSP_I2S_BCLK         5
#define BSP_I2S_WS           10
#define BSP_I2S_DOUT         9       // 播放:MCU → codec
#define BSP_I2S_DIN          6       // 录音:codec → MCU
#define BSP_I2S_PA_CTRL      14      // YN056 功放使能 GPIO14
