#pragma once
#include <stdint.h>
#include "lvgl.h"

#define PASSPORT_ICON_W 88
#define PASSPORT_ICON_H 88

extern const lv_image_dsc_t passport_icon_song;
extern const lv_image_dsc_t passport_icon_podcast;
extern const lv_image_dsc_t passport_icon_weather;
extern const lv_image_dsc_t passport_icon_radio;
extern const lv_image_dsc_t passport_icon_remind;
extern const lv_image_dsc_t passport_icon_tomato;
extern const lv_image_dsc_t passport_icon_mascot;
extern const lv_image_dsc_t *passport_icon_by_name(const char *name);

