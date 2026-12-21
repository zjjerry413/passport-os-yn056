// components/bsp/include/bsp_battery.h
// [YN056 port] 电量检测:ADC1_CH0 (GPIO1) 分压 + GPIO7 充电指示。
// YN056 无 CW2017 电量计,沿用原厂小智固件的 ADC 采样 + 线性插值表。
// 对外 API 与原 CW2017 版本完全一致,上层无需改动。
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// 初始化。内部会调 bsp_i2c_init()(幂等)。
// 芯片不应答时返回 ESP_ERR_NOT_FOUND —— 上层可据此在 UI 上标记该项不可用。
esp_err_t bsp_battery_init(void);

// Display SOC from the ADC estimate. Invalid readings return -1.
int bsp_battery_soc(void);
void bsp_battery_poll(void);

// Terminal shutdown only. Prevent further polls until reset.
esp_err_t bsp_battery_prepare_sleep(void);
void bsp_battery_log_status(void);

// 电池电压 mV;读失败返回 -1。
int bsp_battery_mv(void);

#ifdef __cplusplus
}
#endif
