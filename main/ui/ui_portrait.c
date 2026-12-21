// 头像风格与主题色阶：只依赖 ui_theme_t 枚举，供固件和主机测试共用。
#include "ui_palette.h"
#include "app_locale.h"

static const uint32_t s_portrait_theme_palettes[UI_THEME_COUNT][4] = {
    {0x142D46, 0x105EB1, 0x425D78, 0xE2F3FF},  // 雾白蓝:1944 原版色阶(DROM 提取)
    {0x484D43, 0x797D69, 0xB6B7A0, 0xEEE7D6},
    {0x374543, 0x637771, 0xADBFB1, 0xF1EEE6},
    {0x343C55, 0x657593, 0xB3C5D8, 0xF4F4F6},
    {0x343740, 0x646978, 0xA8AEB8, 0xF5F3EE},
    // [YN056 v14] 深海青 / 麦芽黄:1944 原版头像色阶,取自对应主题调色板。
    {0x103733, 0x00695E, 0x4D696A, 0xD3EFEA},
    {0x352D21, 0x955203, 0x71644F, 0xFFEDBB},
};

uint32_t ui_theme_portrait_theme_color(ui_theme_t theme, uint8_t level)
{
    if ((unsigned)theme >= UI_THEME_COUNT) theme = UI_THEME_CLASSIC;
    return s_portrait_theme_palettes[theme][level > 3 ? 3 : level];
}

const char *ui_theme_name(ui_theme_t theme)
{
    switch (theme) {
        case UI_THEME_TRAVEL: return PASSPORT_TR("旅行仪器", "旅行儀器");
        case UI_THEME_PLAYFUL: return "像素白";
        case UI_THEME_NEON: return "霓虹黑";
        case UI_THEME_STUDIO: return "曜石工坊";
        case UI_THEME_TEAL: return "深海青";
        case UI_THEME_MALT: return "麦芽黄";
        default: return PASSPORT_TR("雾白蓝", "霧白藍");
    }
}

size_t ui_portrait_style_count(void)
{
    return UI_THEME_COUNT + 1;
}

bool ui_portrait_style_valid(uint8_t id)
{
    return id < UI_THEME_COUNT + 1;
}

ui_portrait_style_t ui_portrait_style_get(size_t index)
{
    ui_portrait_style_t style = {.id = 0, .label = "", .palette = {0, 0, 0, 0}};
    if (index >= ui_portrait_style_count()) return style;
    style.id = (uint8_t)index;
    if (index == 0) {
        style.label = PASSPORT_TR("原图", "原圖");
        return style;
    }
    const ui_theme_t theme = (ui_theme_t)(index - 1);
    style.label = ui_theme_name(theme);
    for (uint8_t level = 0; level < 4; ++level)
        style.palette[level] = ui_theme_portrait_theme_color(theme, level);
    return style;
}
