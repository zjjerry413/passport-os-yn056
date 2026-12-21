// main/ui/ui_pixel.c —— 全机共享的像素风设计系统实现。见 ui_pixel.h。
#include "ui_pixel.h"
#include "bsp_pins.h"   // [YN056] BSP_LCD_H:footer 按屏幕高度贴底,兼容 240/320

#include <stdio.h>
#include <string.h>

static ui_theme_t s_ui_theme = UI_THEME_CLASSIC;

/* Palettes share fonts, images and layout; colour data adds no live UI tree. */
static const uint32_t s_palettes[UI_THEME_COUNT][UI_COLOR_COUNT] = {
    // [YN056 v14] 雾白蓝主题:改用从 1944 官方固件 v1.2.13 的 DROM 中
    // 反编译出的**原始调色板**(13 角色,原样烧录值)。此前 v12/v13 是照截图
    // 目测近似,现以固件真值替代。浅底深字 + 多彩强调(蓝/红/青/橙/紫)。
    // 角色顺序: BG,SURFACE,SURFACE_ALT,BORDER,TEXT,TEXT_DIM,ACCENT,DANGER,
    //           ON_ACCENT,SUCCESS,WARNING,SECONDARY,TERTIARY
    [UI_THEME_CLASSIC] = {
        0xF8FCFF, 0xFFFFFF, 0xE2F3FF, 0xCCDDEB, 0x142D46,
        0x425D78, 0x105EB1, 0xB7313A, 0xFFFFFF, 0x007464, 0x97500B,
        0x006E8F, 0x6245AC,
    },
    [UI_THEME_TRAVEL] = {
        0x181B1C, 0x202526, 0x303738, 0x59605D, 0xEEE7D6,
        0xB3B2A5, 0xDDB36C, 0xF09B87, 0x181B1C, 0x9DB89A, 0xDDB36C,
        0xDDB36C, 0xDDB36C,
    },
    [UI_THEME_PLAYFUL] = {
        0xF5F7F6, 0xE8EFEC, 0xD7E9E1, 0x7B8885, 0x252D30,
        0x56635F, 0xA5315B, 0xAE302E, 0xFFFFFF, 0x286B59, 0x805710,
        0x28648B, 0xA64B29,
    },
    [UI_THEME_NEON] = {
        0x0A0B10, 0x17151F, 0x252B32, 0x596373, 0xF4F4F6,
        0xA4AFC0, 0x38E8E1, 0xFF747D, 0x10131A, 0xAAEE6D, 0xFFD45A,
        0xFF78CA, 0xFFB75E,
    },
    [UI_THEME_STUDIO] = {
        0x16171A, 0x212328, 0x2C3038, 0x3E434E, 0xF5F3EE,
        0x9A9FA8, 0xFF6B35, 0xFF4D5E, 0x141210, 0x34D399, 0xFBBF24,
        0x38BDF8, 0xC084FC,
    },
    // [YN056 v14] 深海青:1944 官方固件原始调色板(从 DROM 0x153d5c 提取)。
    [UI_THEME_TEAL] = {
        0xF1FAF8, 0xFFFFFF, 0xD3EFEA, 0xBBD8D3, 0x103733,
        0x4D696A, 0x00695E, 0xBA3442, 0xFFFFFF, 0x007062, 0x965102,
        0x564399, 0x236798,
    },
    // [YN056 v14] 麦芽黄:1944 官方固件原始调色板(从 DROM 0x153dc4 提取)。
    [UI_THEME_MALT] = {
        0xFFF9EB, 0xFFFEF8, 0xFFEDBB, 0xE5D9BB, 0x352D21,
        0x71644F, 0x955203, 0xAF2833, 0xFFFFFF, 0x186955, 0x894605,
        0x166856, 0x5D469B,
    },
};

// [YN056 v14] 三套 1944 主题的深色变体,均从固件 DROM 提取原值。
static const uint32_t s_mist_dark[UI_COLOR_COUNT] = {
    0x101A2E, 0x192842, 0x233B65, 0x415575, 0xF1F6FF,
    0xB5C5DE, 0x9DBEFF, 0xFFA4A4, 0x0B2147, 0x66E2C2, 0xFFD787,
    0x8FDADD, 0xC7B7FF,
};
static const uint32_t s_teal_dark[UI_COLOR_COUNT] = {
    0x0D2236, 0x14344D, 0x17445B, 0x335372, 0xF3FAFF,
    0xBED2EE, 0x65F1CF, 0xFFA5A5, 0x092923, 0x7CE7D7, 0xFFD371,
    0xC4B8FE, 0x86CBFF,
};
static const uint32_t s_malt_dark[UI_COLOR_COUNT] = {
    0x24231E, 0x343127, 0x514527, 0x5D5644, 0xFFF6DB,
    0xD0C3A5, 0xFFD366, 0xFFAD9F, 0x342A10, 0x8FDFC0, 0xFFD488,
    0x96E4C2, 0xB6CAFF,
};

static const uint32_t s_playful_dark[UI_COLOR_COUNT] = {
    0x181B1C, 0x202725, 0x2D3935, 0x53605D, 0xE9EDEB,
    0xAFBDB7, 0xF58FAA, 0xFF968A, 0x181B1C, 0x8DDFC5, 0xFFD37D,
    0x86C9FF, 0xFFAD78,
};

void ui_theme_set(ui_theme_t theme)
{
    s_ui_theme = (unsigned)theme < UI_THEME_COUNT ? theme : UI_THEME_CLASSIC;
}

ui_theme_t ui_theme_get(void) { return s_ui_theme; }
bool ui_theme_is_classic(void) { return s_ui_theme == UI_THEME_CLASSIC; }
bool ui_theme_is_studio(void) { return s_ui_theme == UI_THEME_STUDIO; }
bool ui_theme_is_multicolor(void)
{
    // v12: 雾白蓝(CLASSIC)也是多彩主题,图标/图标文字按 app 分色。
    // v14: 1944 原版三套浅色主题(雾白蓝/深海青/麦芽黄)均为多彩。
    return s_ui_theme == UI_THEME_CLASSIC || s_ui_theme == UI_THEME_PLAYFUL ||
           s_ui_theme == UI_THEME_NEON || s_ui_theme == UI_THEME_STUDIO ||
           s_ui_theme == UI_THEME_TEAL || s_ui_theme == UI_THEME_MALT;
}
bool ui_theme_is_light(void)
{
    // 浅底主题:前景用深墨色(UI_TEXT),而非白色(ON_ACCENT)。
    // v14: 1944 原版三套浅色主题都走浅底分支。
    return s_ui_theme == UI_THEME_CLASSIC || s_ui_theme == UI_THEME_PLAYFUL ||
           s_ui_theme == UI_THEME_TEAL || s_ui_theme == UI_THEME_MALT;
}
uint32_t ui_theme_color(ui_color_role_t role)
{
    if ((unsigned)role >= UI_COLOR_COUNT) role = UI_COLOR_TEXT;
    return s_palettes[s_ui_theme][role];
}
uint32_t ui_theme_color_on_dark(ui_color_role_t role)
{
    if ((unsigned)role >= UI_COLOR_COUNT) role = UI_COLOR_TEXT;
    // v14: 保持 v13 既有观感——浅色主题(雾白蓝/深海青/麦芽黄)首页仍用浅底。
    // 原版深色变体(s_mist_dark/s_teal_dark/s_malt_dark)已随固件一并提取并
    // 保留在文件内,供后续"夜间模式"启用;此处不切换以免破坏已验收的浅色首页。
    return s_ui_theme == UI_THEME_PLAYFUL ? s_playful_dark[role] : ui_theme_color(role);
}
uint32_t ui_theme_dark_color(ui_theme_t theme, ui_color_role_t role)
{
    if ((unsigned)role >= UI_COLOR_COUNT) role = UI_COLOR_TEXT;
    switch (theme) {
        case UI_THEME_CLASSIC: return s_mist_dark[role];
        case UI_THEME_TEAL:    return s_teal_dark[role];
        case UI_THEME_MALT:    return s_malt_dark[role];
        case UI_THEME_PLAYFUL: return s_playful_dark[role];
        default:               return ui_theme_color(role);
    }
}

uint32_t ui_theme_portrait_color(uint8_t level)
{
    const uint32_t bg = ui_theme_color_on_dark(UI_COLOR_BG);
    const uint32_t fg = s_ui_theme == UI_THEME_PLAYFUL ? 0xF1EEE6 : ui_theme_color_on_dark(UI_COLOR_TEXT);
    if (level > 3) level = 3;
    uint32_t color = 0;
    for (int shift = 0; shift <= 16; shift += 8) {
        const unsigned a = (bg >> shift) & 255, b = (fg >> shift) & 255;
        color |= ((a * (3-level) + b * level) / 3) << shift;
    }
    return color;
}
uint32_t ui_theme_portrait_subject_color(uint8_t level)
{
    return ui_theme_portrait_theme_color(s_ui_theme, level);
}

uint32_t ui_studio_meter_color(unsigned index, unsigned count, uint8_t value)
{
    if (value == 0) return ui_theme_color(UI_COLOR_BORDER);
    const uint32_t c0 = ui_theme_color(UI_COLOR_SUCCESS);
    const uint32_t c1 = ui_theme_color(UI_COLOR_SECONDARY);
    const uint32_t c2 = ui_theme_color(UI_COLOR_TERTIARY);
    if (count <= 1) return c1;
    if (index >= count) index = count - 1;
    const unsigned span = count - 1;
    const unsigned pos = index * 2;
    uint32_t a, b;
    unsigned t;
    if (pos <= span) {
        a = c0; b = c1; t = pos;
    } else {
        a = c1; b = c2; t = pos - span;
    }
    const unsigned r = (((a >> 16) & 0xFF) * (span - t) + ((b >> 16) & 0xFF) * t + span / 2) / span;
    const unsigned g = (((a >> 8)  & 0xFF) * (span - t) + ((b >> 8)  & 0xFF) * t + span / 2) / span;
    const unsigned bl = ((a & 0xFF)        * (span - t) + (b & 0xFF)         * t + span / 2) / span;
    return (r << 16) | (g << 8) | bl;
}

static void start_blink(lv_obj_t *eye);

static lv_obj_t *block(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    return obj;
}

lv_obj_t *ui_pixel_label_ls(lv_obj_t *parent, const char *text,
                            const lv_font_t *font, uint32_t color,
                            int letter_space)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_letter_space(label, letter_space, 0);
    return label;
}

lv_obj_t *ui_pixel_label(lv_obj_t *parent, const char *text,
                         const lv_font_t *font, uint32_t color)
{
    return ui_pixel_label_ls(parent, text, font, color, UI_LS_BODY);
}

void ui_pixel_label_set_text(lv_obj_t *label, const char *text)
{
    if (label && text && strcmp(lv_label_get_text(label), text) != 0)
        lv_label_set_text(label, text);
}

void ui_pixel_bg_color(lv_obj_t *obj, uint32_t color)
{
    if (obj && !lv_color_eq(lv_obj_get_style_bg_color(obj, 0), lv_color_hex(color)))
        lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
}

void ui_pixel_text_color(lv_obj_t *obj, uint32_t color)
{
    if (obj && !lv_color_eq(lv_obj_get_style_text_color(obj, 0), lv_color_hex(color)))
        lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
}

static void focus_opa(void *obj, int32_t value)
{
    lv_obj_set_style_bg_opa((lv_obj_t *)obj, value, 0);
}

void ui_pixel_focus_feedback(lv_obj_t *obj)
{
    if (!obj) return;
    lv_anim_delete(obj, focus_opa);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, focus_opa);
    lv_anim_set_values(&a, LV_OPA_70, LV_OPA_COVER);
    lv_anim_set_duration(&a, 140);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

static void action_text_opa(void *obj, int32_t value)
{
    lv_obj_set_style_text_opa((lv_obj_t *)obj, value, 0);
}

void ui_pixel_action_press(lv_obj_t *label)
{
    if (!label) return;
    lv_anim_delete(label, action_text_opa);
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, label);
    lv_anim_set_exec_cb(&anim, action_text_opa);
    lv_anim_set_values(&anim, LV_OPA_40, LV_OPA_COVER);
    lv_anim_set_duration(&anim, 140);
    lv_anim_start(&anim);
}

lv_obj_t *ui_pixel_footer(lv_obj_t *parent, const char *action, const char *navigation,
                          const lv_font_t *font)
{
    // [YN056 v12] 借鉴 AI Passport 宣传图:底部按键提示做成**亮色圆角胶囊**
    // (黄底深蓝字),像"上下选择 / 确定打开"那种活泼标签,不再是灰色小字。
    // 仍只占底部约 22px,返回同一 label,调用点动态 set_text 照常生效。
    const char *text = (action && action[0]) ? action : navigation;
    // [YN056 v14] 胶囊文字用当前主题正文色,雾白蓝即 1944 原版深蓝 #142D46。
    lv_obj_t *line = ui_pixel_label(parent, text, font, ui_theme_color(UI_COLOR_TEXT));
    lv_obj_set_pos(line, 12, BSP_LCD_H - 23);
    lv_obj_set_size(line, 216, 19);
    lv_obj_set_style_text_align(line, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_opa(line, LV_OPA_COVER, 0);
    // 胶囊背景:暖黄标签色,深蓝描边,圆角。文字垂直居中靠 pad 调整。
    lv_obj_set_style_bg_color(line, lv_color_hex(ui_theme_is_light() ? 0xFFD75E : 0xF2C94C), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(line, 9, 0);
    lv_obj_set_style_pad_top(line, 1, 0);
    lv_obj_set_style_pad_bottom(line, 1, 0);
    lv_obj_set_style_border_width(line, 1, 0);
    lv_obj_set_style_border_color(line, lv_color_hex(0xE0A93A), 0);
    lv_label_set_long_mode(line, LV_LABEL_LONG_MODE_DOTS);
    return line;
}

// Preserve the clock-theme API without retaining pointers to deleted screens.
static bool s_night;
bool ui_pixel_theme_is_night(void) { return s_night; }
bool ui_pixel_set_hour_theme(int hour)
{
    const bool night = hour >= 0 && hour < 24 && (hour >= 19 || hour < 6);
    if (night == s_night) return false;
    s_night = night;
    return true;
}
void ui_pixel_background(lv_obj_t *scr)
{
    lv_obj_set_style_bg_color(scr, lv_color_hex(UI_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_radius(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}
bool ui_pixel_theme_apply(lv_obj_t *scr)
{
    if (!scr) return false;
    lv_obj_set_style_bg_color(scr, lv_color_hex(UI_BG), 0);
    return true;
}

lv_obj_t *ui_pixel_screen_create(const char *title)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    ui_pixel_background(scr);

    ui_pixel_title_plate(scr, 10, title, &lv_font_montserrat_20);
    return scr;
}

lv_obj_t *ui_pixel_panel_create(lv_obj_t *parent, int x, int y, int w, int h,
                                uint32_t color)
{
    lv_obj_t *panel = block(parent, x, y, w, h, color);
    lv_obj_set_style_border_color(panel, lv_color_hex(UI_BORDER), 0);
    lv_obj_set_style_border_width(panel, ui_theme_is_classic() || ui_theme_is_studio() ? 1 : 0, 0);
    if (ui_theme_is_studio()) lv_obj_set_style_radius(panel, 6, 0);
    lv_obj_set_style_pad_all(panel, 7, 0);
    return panel;
}

lv_obj_t *ui_pixel_mascot_create(lv_obj_t *parent, int x, int y)
{
    lv_obj_t *m = lv_obj_create(parent);
    lv_obj_remove_flag(m, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(m, x, y);
    lv_obj_set_size(m, 38, 48);
    lv_obj_set_style_bg_opa(m, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(m, 0, 0);
    lv_obj_set_style_pad_all(m, 0, 0);

    /* 原创“小电视机器人”：天线、发光屏幕脸、橙色围巾与履带脚。 */
    block(m, 18, 0, 3, 6, UI_INK);
    block(m, 16, 0, 7, 3, UI_ORANGE);
    block(m, 3, 6, 32, 24, UI_INK);
    block(m, 0, 12, 5, 10, 0x7557D9);
    block(m, 33, 12, 5, 10, 0x7557D9);
    block(m, 7, 10, 24, 16, 0xB9F3FF);
    lv_obj_t *left_eye = block(m, 11, 14, 4, 6, 0x294B7A);
    lv_obj_t *right_eye = block(m, 23, 14, 4, 6, 0x294B7A);
    block(m, 16, 22, 7, 2, 0x7557D9);
    block(m, 10, 29, 18, 4, UI_ORANGE);
    block(m, 8, 33, 22, 11, 0x7557D9);
    block(m, 3, 35, 5, 7, 0xB9F3FF);
    block(m, 30, 35, 5, 7, 0xB9F3FF);
    block(m, 8, 44, 9, 4, UI_INK);
    block(m, 21, 44, 9, 4, UI_INK);
    start_blink(left_eye);
    start_blink(right_eye);
    return m;
}

static void jump_y(void *obj, int32_t value)
{
    lv_obj_set_y((lv_obj_t *)obj, value);
}

static void blink_eye(void *obj, int32_t value)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)value, 0);
}

static void start_blink(lv_obj_t *eye)
{
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, eye);
    lv_anim_set_exec_cb(&anim, blink_eye);
    lv_anim_set_values(&anim, LV_OPA_COVER, LV_OPA_20);
    lv_anim_set_duration(&anim, 70);
    lv_anim_set_playback_duration(&anim, 70);
    lv_anim_set_repeat_delay(&anim, 1700);
    lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&anim, lv_anim_path_step);
    lv_anim_start(&anim);
}

void ui_pixel_mascot_jump(lv_obj_t *mascot)
{
    if (!mascot) return;
    int y = lv_obj_get_y(mascot);
    lv_anim_delete(mascot, jump_y);
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, mascot);
    lv_anim_set_exec_cb(&anim, jump_y);
    lv_anim_set_values(&anim, y, y - 5);
    lv_anim_set_duration(&anim, 110);
    lv_anim_set_playback_duration(&anim, 140);
    lv_anim_set_path_cb(&anim, lv_anim_path_step);
    lv_anim_start(&anim);
}

void ui_pixel_set_selected(lv_obj_t *panel, bool selected, bool enabled)
{
    uint32_t color = selected && enabled ? UI_SURFACE_ALT : UI_SURFACE;
    lv_obj_set_style_bg_color(panel, lv_color_hex(color), 0);
    const uint32_t active_border = ui_theme_is_studio() ? UI_ACCENT : UI_AMBER;
    lv_obj_set_style_border_color(panel,
        lv_color_hex(selected && enabled ? active_border : UI_BORDER), 0);
}

// ==================== 2026-09-13 新增共享构件 ====================

lv_obj_t *ui_pixel_title_plate(lv_obj_t *parent, int y, const char *text,
                               const lv_font_t *font)
{
    lv_obj_t *plate = block(parent, 0, y, 216, 36,
                            ui_theme_is_classic() ? UI_SURFACE : UI_BG);
    lv_obj_set_style_border_width(plate, 1, 0);
    lv_obj_set_style_border_side(plate, ui_theme_is_classic() ? LV_BORDER_SIDE_FULL
                                                               : LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(plate, lv_color_hex(UI_BORDER), 0);
    lv_obj_t *t = ui_pixel_label_ls(plate, text, font, UI_TEXT, UI_LS_TITLE);
    const int w = 216;
    const int h = (int)lv_font_get_line_height(font) + 12;
    lv_obj_set_size(plate, w, h);
    lv_obj_set_pos(plate, (240 - w) / 2, y);
    lv_obj_set_width(t, w - 8);
    lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_align(t, LV_ALIGN_LEFT_MID, 0, -2);
    return plate;
}

lv_obj_t *ui_pixel_hint_pill(lv_obj_t *parent, const char *text,
                             const lv_font_t *font)
{
    // A single label can be updated safely; no stale duplicate shadow text.
    lv_obj_t *t = ui_pixel_label(parent, text, font, UI_TEXT_DIM);
    lv_obj_set_width(t, 224);
    lv_obj_set_style_text_letter_space(t, 0, 0);
    lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_align(t, LV_ALIGN_BOTTOM_MID, 0, -6);
    return t;
}

lv_obj_t *ui_pixel_top_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = block(parent, 0, 0, 240, 26, UI_SURFACE);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(bar, lv_color_hex(UI_BORDER), 0);
    if (s_ui_theme == UI_THEME_NEON) {
        lv_obj_set_style_bg_color(bar, lv_color_hex(UI_BG), 0);
    }
    // [YN056 v12] 顶栏底部彩色装饰条(雾白蓝主题用品牌蓝),呼应宣传图
    // 状态栏下方的彩色分隔线,让浅色界面更有层次、不像单色屏。
    if (ui_theme_is_light()) {
        block(bar, 0, 25, 240, 1, UI_ACCENT);
    }
    return bar;
}

void ui_pixel_status_text_align(lv_obj_t *label, int x, int width,
                                lv_text_align_t align)
{
    const lv_font_t *font = lv_obj_get_style_text_font(label, LV_PART_MAIN);
    const int height = lv_font_get_line_height(font);
    lv_obj_set_pos(label, x, (25 - height) / 2);
    lv_obj_set_size(label, width, height);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(label, align, 0);
}

ui_pixel_battery_t ui_pixel_battery_create(lv_obj_t *parent, int x, int y,
                                           uint32_t frame_color,
                                           const lv_font_t *font)
{
    ui_pixel_battery_t b = { NULL, NULL };
    lv_obj_t *frame = block(parent, x, y, 24, 12, UI_INK);
    lv_obj_set_style_bg_opa(frame, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(frame, 2, 0);
    lv_obj_set_style_border_color(frame, lv_color_hex(frame_color), 0);
    lv_obj_set_style_radius(frame, 0, 0);
    block(parent, x + 24, y + 3, 3, 6, frame_color);      // 右缘触点

    b.fill = block(frame, 2, 2, 2, 6, frame_color);
    lv_obj_set_style_radius(b.fill, 0, 0);

    // Reserve the widest percentage as a single status-bar line.
    b.label = ui_pixel_label(parent, "--", font, frame_color);
    const int height = lv_font_get_line_height(font);
    lv_obj_set_pos(b.label, x - 46, y + (12 - height) / 2);
    lv_obj_set_size(b.label, 42, height);
    lv_label_set_long_mode(b.label, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_align(b.label, LV_TEXT_ALIGN_RIGHT, 0);
    return b;
}

static void battery_set(ui_pixel_battery_t *batt, int soc, bool dark)
{
    if (!batt || !batt->fill || !batt->label) return;
    char text[8];
    ui_color_role_t role;
    if (soc >= 0 && soc <= 100) {
        // 满电绿、中段黄、低电红 —— 与整机"状态色"语义一致。
        role = soc <= 15 ? UI_COLOR_DANGER
                        : (soc <= 35 ? UI_COLOR_WARNING : UI_COLOR_SUCCESS);
        snprintf(text, sizeof(text), "%d%%", soc);
        lv_obj_set_width(batt->fill, 1 + (17 * soc) / 100);
    } else {
        role = UI_COLOR_TEXT_DIM;
        snprintf(text, sizeof(text), "--");
        lv_obj_set_width(batt->fill, 1);
    }
    lv_obj_set_flag(batt->fill, LV_OBJ_FLAG_HIDDEN, soc <= 0 || soc > 100);
    ui_pixel_bg_color(batt->fill, dark ? ui_theme_color_on_dark(role) : ui_theme_color(role));
    ui_pixel_label_set_text(batt->label, text);
}

void ui_pixel_battery_set(ui_pixel_battery_t *batt, int soc)
{
    battery_set(batt, soc, false);
}

void ui_pixel_battery_set_on_dark(ui_pixel_battery_t *batt, int soc)
{
    battery_set(batt, soc, true);
}

void ui_pixel_wifi_bars_create(lv_obj_t *parent, int x, int y, lv_obj_t *bars[3])
{
    // y 为最低一条的底边;三条逐级升高,占位 16×13。
    for (int i = 0; i < 3; ++i) {
        const int h = 5 + i * 4;
        bars[i] = block(parent, x + i * 6, y - h, 4, h, UI_TEXT_DIM);
        lv_obj_set_style_radius(bars[i], 0, 0);
    }
}

void ui_pixel_wifi_bars_set(lv_obj_t *bars[3], int level, uint32_t color)
{
    for (int i = 0; i < 3; ++i) {
        if (!bars[i]) continue;
        ui_pixel_bg_color(bars[i], color);
        const lv_opa_t opa = i < level ? LV_OPA_COVER : LV_OPA_30;
        if (lv_obj_get_style_bg_opa(bars[i], 0) != opa)
            lv_obj_set_style_bg_opa(bars[i], opa, 0);
    }
}
