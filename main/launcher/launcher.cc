// Application drawer: shared phosphor palette and pixel icons.
#include "launcher/launcher.h"
#include "apps/voice/time_sync.h"
#include "launcher/app_registry.h"
#include "wifi_manager.h"
#include "ssid_manager.h"
#include "bsp_battery.h"
#include "bsp_display.h"
#include "ui_pixel.h"
#include "ui/pixel_scene.h"
#include "ui/assets/passport1944_icons.h"
#include "app_fonts.h"
#include "esp_log.h"
#include "lvgl.h"

#include <cstdio>
#include <initializer_list>
#include "app_locale.h"

static const char *TAG = "launcher";

namespace {

constexpr int kIconSize = 88;
constexpr int kTitleY = 94;

// 旅行仪器配色:与首页(app_home.cc)完全同源,风格统一。
#define kBg (UI_BG)          // 屏底炭黑
#define kCardBg (UI_SURFACE)      // 卡片底
#define kPhos (UI_ACCENT)        // 琥珀:图标/标题/选中态
#define kPhosDim (UI_TEXT_DIM)     // 灰米色:副标题/未选中
#define kPhosBorder (UI_BORDER)  // 卡片/底板描边
#define kStatus (ui_theme_is_multicolor() ? UI_TEXT : kPhos)

lv_obj_t *s_screen;
lv_obj_t *s_card;
lv_obj_t *s_previous, *s_next;
lv_obj_t *s_app_title;
lv_obj_t *s_clock;
lv_obj_t *s_page_number;
lv_obj_t *s_icon;
passport_app_id_t s_icon_id = APP_ID_COUNT;
uint32_t s_icon_color = 0;
lv_obj_t *s_wifi_bars[3];
ui_pixel_battery_t s_battery;
size_t s_selected_index;

void draw_catalogue_stage(lv_event_t *event) {
    pixel_scene::Ink ink(event);
    if (ui_theme_is_studio()) {
        ink.rbox(0, 0, 216, 120, UI_SURFACE, 10, UI_BORDER, 1);
        ink.rbox(14, 12, 24, 4, s_icon_color ? s_icon_color : UI_ACCENT, 2);
        ink.rbox(74, 20, 68, 68, UI_SURFACE_ALT, 10);
        return;
    }
    // A single ticket: notched corners and one accent tab. The page number in
    // the corner is the only position cue, so no brackets or pager dots.
    ink.box(0, 0, 216, 120, UI_SURFACE);
    for (int x : {0, 210}) {
        ink.box(x, 0, 6, 6, UI_BG); ink.box(x, 114, 6, 6, UI_BG);
    }
    ink.box(14, 12, 14, 2, UI_ACCENT);
}

// Up/down neighbours read as a wheel: a 7x4 pixel chevron before the name.
void draw_neighbour_chevron(lv_event_t *event) {
    auto *label = static_cast<lv_obj_t *>(lv_event_get_target(event));
    const char *text = lv_label_get_text(label);
    if (!text || !text[0]) return;
    lv_point_t size;
    lv_text_get_size(&size, text, lv_obj_get_style_text_font(label, LV_PART_MAIN), 0, 0,
                     LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    const int w = lv_obj_get_width(label);
    const int x = (w - size.x) / 2 - 14;
    const bool up = lv_event_get_user_data(event) != nullptr;
    pixel_scene::Ink ink(event);
    for (int row = 0; row < 4; ++row) {
        const int half = up ? row : 3 - row;
        ink.box(x + 3 - half, 8 + row, 1 + half * 2, 1, UI_BORDER);
    }
}

const char *app_chinese_name(passport_app_id_t id) {
    // 2026-09-13 修复(D1):名称原本在 launcher 里硬编码一份、在 passport_app_t
    // 里又各写一份,两边悄悄跑偏(注册表"城市收音机" vs 抽屉"收音机",
    // "随身 AI 语音" vs "AI语音")。改成**以注册表为唯一来源**,只有没注册进
    // 注册表的内置页(配网/设置)才走兜底表。
    const passport_app_t *app = app_registry_get_by_id(id);
    if (app != nullptr && app->name != nullptr && app->name[0] != '\0') {
        return app->name;
    }
    switch (id) {
        case APP_ID_WIFI: return PASSPORT_TR("无线网络", "無線網路");
        case APP_ID_SETTINGS: return PASSPORT_TR("设置", "設定");
        default: return "";
    }
}

// Shared neon accents stay outside every application's 88x88 icon geometry.
void draw_icon_accents(lv_event_t *event) {
    auto *icon = static_cast<lv_obj_t *>(lv_event_get_target(event));
    lv_area_t origin;
    lv_obj_get_coords(icon, &origin);
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_draw_rect_dsc_t paint;
    lv_draw_rect_dsc_init(&paint);
    paint.bg_opa = LV_OPA_COVER;
    if (ui_theme_get() == UI_THEME_NEON) {
        const lv_area_t traces[] = {
            {origin.x1 + 2, origin.y1 + 12, origin.x1 + 3, origin.y1 + 31},
            {origin.x1 + 2, origin.y1 + 7, origin.x1 + 15, origin.y1 + 8},
            {origin.x2 - 18, origin.y2 - 5, origin.x2 - 2, origin.y2 - 4},
            {origin.x2 - 5, origin.y2 - 19, origin.x2 - 4, origin.y2 - 9},
        };
        for (int i = 0; i < 4; ++i) {
            paint.bg_color = lv_color_hex(i < 2 ? UI_ACCENT : UI_SECONDARY);
            lv_draw_rect(layer, &paint, &traces[i]);
        }
    }
}

// One line-icon vocabulary: a 17x17 grid of 3px cells drawn in the app color,
// strokes one cell wide, no fills or second tone. Each glyph is centered on
// the grid, so new apps add one table entry instead of hand-placed strokes.
// ============================================================================
// [YN056 v12] 彩色圆润矢量图标
// 借鉴 AI Passport 1944 演示图:扁平卡通、多色、深色描边。全部用 LVGL 绘图
// API 画在 88x88 图标对象内,不加载图片、不增加 flash。中心 (44,44)。
// ============================================================================
namespace iconart {
constexpr uint32_t INK   = 0x17324F;  // 深海军蓝描边
constexpr uint32_t WHITE = 0xFFFFFF;
constexpr uint32_t BLUE  = 0x2F6FD0;
constexpr uint32_t LBLUE = 0x8FC0F0;
constexpr uint32_t CYAN  = 0x17A2A8;
constexpr uint32_t GREEN = 0x1FA871;
constexpr uint32_t ORANGE= 0xF0952A;
constexpr uint32_t RED   = 0xE0524E;
constexpr uint32_t PURPLE= 0x8C5AD6;
constexpr uint32_t PINK  = 0xF07BA8;
constexpr uint32_t YELLOW= 0xF5C542;
constexpr uint32_t CREAM = 0xFFF3D6;

// 机器人脸(小智):圆角方头 + 天线 + 两只眼 + 腮红
void robot(pixel_scene::Ink &k) {
    k.line(44, 20, 44, 28, INK, 3); k.circle(44, 18, 4, RED, INK, 2);
    k.rbox(20, 28, 48, 40, WHITE, 12, INK, 3);
    k.circle(33, 44, 6, BLUE); k.circle(55, 44, 6, BLUE);
    k.circle(31, 42, 2, WHITE); k.circle(53, 42, 2, WHITE);
    k.circle(26, 54, 4, PINK); k.circle(62, 54, 4, PINK);
    k.line(38, 58, 50, 58, INK, 2);
}
// 收音机:机身 + 喇叭圆 + 调谐窗 + 天线
void radio(pixel_scene::Ink &k) {
    k.line(58, 30, 72, 14, INK, 3);
    k.rbox(14, 30, 60, 40, CYAN, 6, INK, 3);
    k.circle(33, 50, 11, WHITE, INK, 2); k.circle(33, 50, 4, INK);
    k.rbox(50, 38, 18, 12, YELLOW, 2, INK, 2);
    k.line(53, 44, 65, 44, RED, 2);
    k.circle(58, 60, 4, RED, INK, 2);
}
// 播客:话筒 + 声波
void podcast(pixel_scene::Ink &k) {
    k.rbox(36, 24, 16, 30, PURPLE, 8, INK, 2);
    k.line(30, 46, 58, 46, INK, 2); k.line(44, 54, 44, 64, INK, 3);
    k.line(34, 66, 54, 66, INK, 3);
    k.box(24, 34, 4, 12, LBLUE); k.box(18, 38, 4, 4, LBLUE);
    k.box(60, 34, 4, 12, LBLUE); k.box(66, 38, 4, 4, LBLUE);
}
// 麦克风(AI语音)
void mic(pixel_scene::Ink &k) {
    k.rbox(36, 20, 16, 30, BLUE, 8, INK, 2);
    k.line(28, 42, 28, 48, INK, 3); k.line(60, 42, 60, 48, INK, 3);
    k.line(28, 48, 60, 48, INK, 3);
    k.line(44, 48, 44, 62, INK, 3); k.line(34, 64, 54, 64, INK, 3);
}
// WiFi
void wifi(pixel_scene::Ink &k) {
    k.circle(44, 58, 5, BLUE, INK, 2);
    for (int r = 14; r <= 30; r += 8) {
        for (int a = 210; a <= 330; a += 15) {
            int x = 44 + (r * a) / 40, y = 58 - ((r * (a - 210)) / 24);
            if (a % 30 == 0) k.circle(x, y, 2, BLUE);
        }
    }
    k.line(30, 50, 36, 44, BLUE, 3); k.line(58, 50, 52, 44, BLUE, 3);
}
// 设置齿轮(简化:圆 + 中心)
void settings(pixel_scene::Ink &k) {
    k.circle(44, 44, 24, INK);
    k.circle(44, 44, 16, WHITE);
    k.circle(44, 44, 8, INK);
    for (int a = 0; a < 360; a += 45) {
        int x = 44 + (26 * a) / 40, y = 44 - ((26 * (a % 90)) / 30);
        k.circle(x, y, 3, INK);
    }
}
// 首页/房子
void home(pixel_scene::Ink &k) {
    k.line(20, 44, 44, 22, INK, 4); k.line(44, 22, 68, 44, INK, 4);
    k.rbox(26, 42, 36, 28, ORANGE, 3, INK, 3);
    k.rbox(39, 54, 10, 16, WHITE, 1, INK, 2);
}
// 俄罗斯方块:T 方块
void tetris(pixel_scene::Ink &k) {
    k.rbox(18, 30, 52, 14, PURPLE, 2, INK, 2);
    k.rbox(34, 44, 20, 28, CYAN, 2, INK, 2);
}
// 游戏手柄
void game(pixel_scene::Ink &k) {
    k.rbox(18, 34, 52, 28, GREEN, 12, INK, 3);
    k.circle(32, 48, 7, WHITE, INK, 2); k.circle(56, 48, 7, RED, INK, 2);
    k.line(28, 48, 36, 48, INK, 2); k.line(32, 44, 32, 52, INK, 2);
}
// 秒表
void stopwatch(pixel_scene::Ink &k) {
    k.circle(44, 50, 22, WHITE, INK, 3);
    k.circle(44, 50, 15, CREAM);
    k.line(44, 50, 44, 36, RED, 3); k.line(44, 50, 54, 56, BLUE, 2);
    k.rbox(38, 20, 12, 8, INK, 2); k.line(62, 32, 68, 26, INK, 3);
}
// 发声跳跳(跳跃小人)
void jump(pixel_scene::Ink &k) {
    k.circle(44, 28, 8, ORANGE, INK, 2);
    k.line(44, 36, 44, 54, BLUE, 4);
    k.line(44, 54, 32, 66, BLUE, 4); k.line(44, 54, 56, 66, BLUE, 4);
    k.line(44, 42, 30, 38, BLUE, 3); k.line(44, 42, 58, 38, BLUE, 3);
}
// Muse(聊天气泡 + 星)
void muse(pixel_scene::Ink &k) {
    k.rbox(16, 28, 52, 32, PURPLE, 10, INK, 2);
    k.line(28, 60, 24, 70, PURPLE, 4);
    k.circle(30, 44, 3, WHITE); k.circle(44, 44, 3, WHITE); k.circle(58, 44, 3, WHITE);
    k.line(70, 18, 70, 30, YELLOW, 3); k.line(64, 24, 76, 24, YELLOW, 3);
}
// 番茄钟
void pomodoro(pixel_scene::Ink &k) {
    k.circle(44, 50, 22, RED, INK, 3);
    k.rbox(38, 22, 12, 8, GREEN, 3, INK, 2);
    k.line(40, 24, 36, 18, GREEN, 3); k.line(48, 24, 52, 18, GREEN, 3);
    k.line(44, 50, 44, 38, WHITE, 3); k.line(44, 50, 54, 54, WHITE, 2);
}
// 网易云音乐:音符唱片
void netease(pixel_scene::Ink &k) {
    k.circle(44, 44, 24, RED, INK, 2);
    k.circle(44, 44, 10, WHITE); k.circle(44, 44, 4, RED);
    k.line(58, 26, 58, 50, WHITE, 3); k.circle(54, 52, 6, WHITE, INK, 1);
}
// QQ音乐:耳机
void qqmusic(pixel_scene::Ink &k) {
    k.line(24, 50, 24, 42, INK, 4); k.line(64, 50, 64, 42, INK, 4);
    k.line(24, 42, 64, 42, INK, 4);
    k.rbox(18, 48, 14, 20, BLUE, 5, INK, 2); k.rbox(56, 48, 14, 20, BLUE, 5, INK, 2);
}
// 提醒铃铛
void reminders(pixel_scene::Ink &k) {
    k.circle(44, 46, 18, YELLOW, INK, 3);
    k.line(30, 60, 58, 60, INK, 3);
    k.circle(44, 24, 4, YELLOW, INK, 2);
    k.circle(44, 66, 4, RED, INK, 2);
}
// 清单
void lists(pixel_scene::Ink &k) {
    k.rbox(24, 16, 40, 56, WHITE, 4, INK, 3);
    for (int y = 32; y <= 60; y += 14) {
        k.rbox(30, y, 6, 6, GREEN, 1); k.line(42, y + 3, 56, y + 3, LBLUE, 3);
    }
}
// 有声书:打开的书
void audiobook(pixel_scene::Ink &k) {
    k.rbox(14, 30, 30, 36, LBLUE, 3, INK, 2);
    k.rbox(44, 30, 30, 36, LBLUE, 3, INK, 2);
    k.line(44, 32, 44, 64, INK, 3);
    for (int y = 40; y <= 56; y += 8) { k.line(20, y, 38, y, WHITE, 2); k.line(50, y, 68, y, WHITE, 2); }
}
}  // namespace iconart

// 1944 官方图标派发:优先用从官方宣传图抠出的彩色图标(与网页截图一致),
// 其余 app 回退到矢量重画图标。
static const lv_image_dsc_t *official_icon(passport_app_id_t id) {
    switch (id) {
        case APP_ID_NETEASE:   case APP_ID_QQ_MUSIC: case APP_ID_MUSE: return &passport_icon_song;
        case APP_ID_PODCAST:   return &passport_icon_podcast;
        case APP_ID_VOICE:     case APP_ID_HOME:     case APP_ID_WIFI: return &passport_icon_weather;
        case APP_ID_RADIO:     return &passport_icon_radio;
        case APP_ID_REMINDERS: case APP_ID_LISTS:    return &passport_icon_remind;
        case APP_ID_POMODORO:  case APP_ID_STOPWATCH:return &passport_icon_tomato;
        case APP_ID_XIAOZHI:   return &passport_icon_mascot;
        default: return nullptr;
    }
}

// 彩色矢量图标派发:按 app id 画不同的圆润卡通图标。
void draw_app_icon_event(lv_event_t *event) {
    pixel_scene::Ink k(event);
    // 1944 官方图:图标本体 88x88 铺满卡片图标区,带透明背景。
    if (const lv_image_dsc_t *pic = official_icon(s_icon_id)) {
        k.image(pic, 0, 0);
        return;
    }
    using namespace iconart;
    switch (s_icon_id) {
        case APP_ID_XIAOZHI:  robot(k); break;
        case APP_ID_RADIO:    radio(k); break;
        case APP_ID_PODCAST:  podcast(k); break;
        case APP_ID_VOICE:    mic(k); break;
        case APP_ID_WIFI:     wifi(k); break;
        case APP_ID_SETTINGS: settings(k); break;
        case APP_ID_HOME:     home(k); break;
        case APP_ID_TETRIS:   tetris(k); break;
        case APP_ID_GAME:     game(k); break;
        case APP_ID_STOPWATCH:stopwatch(k); break;
        case APP_ID_SOUND_JUMP:jump(k); break;
        case APP_ID_MUSE:     muse(k); break;
        case APP_ID_POMODORO: pomodoro(k); break;
        case APP_ID_NETEASE:  netease(k); break;
        case APP_ID_QQ_MUSIC: qqmusic(k); break;
        case APP_ID_REMINDERS:reminders(k); break;
        case APP_ID_LISTS:    lists(k); break;
        case APP_ID_AUDIOBOOK:audiobook(k); break;
        default:              robot(k); break;
    }
}

void draw_app_icon(passport_app_id_t id, uint32_t color) {
    if (ui_theme_is_studio() && s_icon_color != color) {
        lv_area_t card;
        lv_obj_get_coords(s_card, &card);
        const lv_area_t tab{card.x1 + 14, card.y1 + 12, card.x1 + 37, card.y1 + 15};
        lv_obj_invalidate_area(s_card, &tab);
    }
    s_icon_id = id;
    s_icon_color = color;
    lv_obj_invalidate(s_icon);
}

void update_card_content() {
    if (s_selected_index >= app_registry_get_count()) s_selected_index = app_registry_get_count() - 1;
    const passport_app_t *app = app_registry_get_by_index(s_selected_index);
    if (!app) return;
    ui_pixel_label_set_text(s_app_title, app_chinese_name(app->id));
    lv_label_set_text_fmt(s_page_number, "%02u / %02u", (unsigned)s_selected_index + 1,
                          (unsigned)app_registry_get_count());
    uint32_t color = kPhos;
    if (ui_theme_is_studio()) {
        switch (app->id) {
            case APP_ID_XIAOZHI: case APP_ID_MUSE: color = UI_ACCENT; break;
            case APP_ID_RADIO: case APP_ID_VOICE: case APP_ID_TETRIS: color = UI_SECONDARY; break;
            case APP_ID_AUDIOBOOK: case APP_ID_GAME: color = UI_TERTIARY; break;
            case APP_ID_PODCAST: case APP_ID_REMINDERS: color = UI_WARNING; break;
            case APP_ID_NETEASE: case APP_ID_POMODORO: color = UI_DANGER; break;
            case APP_ID_QQ_MUSIC: case APP_ID_STOPWATCH: case APP_ID_LISTS: case APP_ID_SOUND_JUMP: color = UI_SUCCESS; break;
            default: color = UI_TEXT; break;
        }
    } else if (ui_theme_is_multicolor()) {
        switch (app->id) {
            case APP_ID_RADIO: case APP_ID_GAME: case APP_ID_POMODORO: color = UI_TERTIARY; break;
            case APP_ID_VOICE: case APP_ID_TETRIS: color = UI_SECONDARY; break;
            case APP_ID_XIAOZHI: case APP_ID_QQ_MUSIC: case APP_ID_STOPWATCH: case APP_ID_LISTS: color = UI_SUCCESS; break;
            case APP_ID_REMINDERS: case APP_ID_AUDIOBOOK: color = UI_WARNING; break;
            case APP_ID_NETEASE: color = UI_DANGER; break;
            default: break;
        }
    }
    draw_app_icon(app->id, color);

    const size_t count = app_registry_get_count();
    const auto *previous = app_registry_get_by_index((s_selected_index + count - 1) % count);
    const auto *next = app_registry_get_by_index((s_selected_index + 1) % count);
    ui_pixel_label_set_text(s_previous, previous ? app_chinese_name(previous->id) : "");
    ui_pixel_label_set_text(s_next, next ? app_chinese_name(next->id) : "");
}

// Restart on the new card, without queuing animations behind rapid presses.
void icon_y_anim(void *obj, int32_t v) { lv_obj_set_y((lv_obj_t *)obj, v); }

void card_nudge(int offset, uint32_t duration) {
    if (!s_icon) return;
    lv_anim_delete(s_icon, icon_y_anim);
    lv_anim_t b;
    lv_anim_init(&b);
    lv_anim_set_var(&b, s_icon);
    lv_anim_set_exec_cb(&b, icon_y_anim);
    lv_anim_set_values(&b, 4 + offset, 4);
    lv_anim_set_duration(&b, duration);
    lv_anim_set_path_cb(&b, lv_anim_path_ease_out);
    lv_anim_start(&b);
}

lv_obj_t *block(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    return obj;
}

}  // namespace

void launcher_ui_init(void) {
    bsp_lvgl_lock(-1);

    s_screen = lv_obj_create(nullptr);
    lv_obj_clear_flag(s_screen, LV_OBJ_FLAG_SCROLLABLE);
    // 与首页一致的绿磷光底(不再用天空/云/草地的像素风背景)
    lv_obj_set_style_bg_color(s_screen, lv_color_hex(kBg), 0);
    lv_obj_set_style_border_width(s_screen, 0, 0);
    lv_obj_set_style_pad_all(s_screen, 0, 0);

    // ---- 状态栏 (y0..24):与首页同款 —— 炭灰条 + 共享 Wi-Fi 格 + 电池 ----
    ui_pixel_top_bar(s_screen);
    ui_pixel_wifi_bars_create(s_screen, UI_STATUS_WIFI_X, 18, s_wifi_bars);
    s_battery = ui_pixel_battery_create(s_screen, UI_STATUS_BATTERY_X, 6, kStatus,
                                        &lv_font_montserrat_14);

    lv_obj_t *catalogue = ui_pixel_label(s_screen, PASSPORT_TR("应用", "應用"), &buddy_font_16, UI_TEXT);
    ui_pixel_status_text_align(catalogue, 42, 40, LV_TEXT_ALIGN_LEFT);
    s_clock = ui_pixel_label(s_screen, "--:--", &lv_font_montserrat_14, UI_TEXT);
    ui_pixel_status_text_align(s_clock, 92, 56, LV_TEXT_ALIGN_CENTER);
    s_previous = ui_pixel_label(s_screen, "", &buddy_font_16, UI_TEXT_DIM);
    s_next = ui_pixel_label(s_screen, "", &buddy_font_16, UI_TEXT_DIM);
    // [YN056 v12] 240 方屏:卡片压缩到 y76..190,邻居项分别放 y48 / y194,
    // 全部落在屏内。原 next=y242 溢出屏幕,导致"下一项"几乎看不见。
    lv_obj_set_pos(s_previous, 12, 46); lv_obj_set_size(s_previous, 216, 22);
    lv_obj_set_pos(s_next, 12, 193); lv_obj_set_size(s_next, 216, 22);
    for (lv_obj_t *peek : {s_previous, s_next}) {
        lv_obj_set_style_text_align(peek, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_opa(peek, LV_OPA_80, 0);
        lv_label_set_long_mode(peek, LV_LABEL_LONG_DOT);
    }
    lv_obj_add_event_cb(s_previous, draw_neighbour_chevron, LV_EVENT_DRAW_MAIN_END, s_previous);
    lv_obj_add_event_cb(s_next, draw_neighbour_chevron, LV_EVENT_DRAW_MAIN_END, nullptr);
    s_card = block(s_screen, 12, 70, 216, 120, kCardBg);
    if (ui_theme_is_studio()) lv_obj_set_style_bg_opa(s_card, LV_OPA_TRANSP, 0);
    lv_obj_add_event_cb(s_card, draw_catalogue_stage, LV_EVENT_DRAW_MAIN, nullptr);
    s_page_number = ui_pixel_label(s_card, "", &lv_font_montserrat_14, UI_TEXT_DIM);
    lv_obj_set_pos(s_page_number, 140, 6);
    lv_obj_set_size(s_page_number, 64, 18);
    lv_obj_set_style_text_align(s_page_number, LV_TEXT_ALIGN_RIGHT, 0);
    s_icon = lv_obj_create(s_card);
    lv_obj_remove_style_all(s_icon);
    lv_obj_set_size(s_icon, kIconSize, kIconSize);
    lv_obj_set_pos(s_icon, 64, 4);
    lv_obj_remove_flag(s_icon, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_icon, draw_icon_accents, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(s_icon, draw_app_icon_event, LV_EVENT_DRAW_MAIN, nullptr);
    s_app_title = ui_pixel_label(s_card, "", &ui_font_20, UI_TEXT);
    lv_obj_set_pos(s_app_title, 0, kTitleY); lv_obj_set_size(s_app_title, 216, 28);
    lv_label_set_long_mode(s_app_title, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(s_app_title, LV_TEXT_ALIGN_CENTER, 0);

    // [YN056] 原版 footer 两行贴底(y196/218)正好压在应用卡片(y84..230)下半部,
    // 遮挡主菜单内容。改为状态栏(y0..24)下方 y27 的空白行单行精简显示,
    // 不再占用卡片区域。
    lv_obj_t *keys_hint = ui_pixel_label(s_screen,
        PASSPORT_TR("上下选择 · 确定打开", "上下選擇 · 確定開啟"),
        &buddy_font_16, UI_TEXT_DIM);
    lv_obj_set_pos(keys_hint, 12, 27);
    lv_obj_set_size(keys_hint, 216, 20);
    lv_obj_set_style_text_align(keys_hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_opa(keys_hint, LV_OPA_80, 0);
    lv_label_set_long_mode(keys_hint, LV_LABEL_LONG_MODE_DOTS);

    update_card_content();
    launcher_ui_update_status();
    lv_scr_load(s_screen);
    bsp_lvgl_unlock();
    ESP_LOGI(TAG, "Launcher UI initialized (travel instrument), %u apps", (unsigned)app_registry_get_count());
}

void launcher_ui_select(passport_app_id_t id) {
    const size_t count = app_registry_get_count();
    for (size_t i = 0; i < count; ++i) {
        const passport_app_t *app = app_registry_get_by_index(i);
        if (app && app->id == id) { s_selected_index = i; return; }
    }
}

void launcher_ui_show(void) {
    if (!s_screen) {
        launcher_ui_init();
        return;
    }
    bsp_lvgl_lock(-1);
    update_card_content();
    launcher_ui_update_status();
    lv_scr_load(s_screen);
    bsp_lvgl_unlock();
}

void launcher_ui_refresh_apps(void) {
    bsp_lvgl_lock(-1);
    if (s_screen) update_card_content();
    bsp_lvgl_unlock();
}

void launcher_ui_hide(void) {
    // Launcher 不与重型 App 同时常驻。Radio 的音频驱动和复杂 UI 会把单核
    // C3 的内部堆推到极限，进入 App 前释放主页可避免 LVGL 分配失败崩溃。
    bsp_lvgl_lock(-1);
    if (s_screen) lv_obj_delete(s_screen);
    s_screen = nullptr;
    s_card = nullptr;
    s_previous = s_next = nullptr;
    s_app_title = nullptr;
    s_page_number = nullptr;
    s_icon = nullptr;
    s_battery = {nullptr, nullptr};
    for (lv_obj_t *&bar : s_wifi_bars) bar = nullptr;
    bsp_lvgl_unlock();
}

void launcher_ui_update_status(void) {
    if (!s_screen) return;
    char time[8]; time_sync_format_local(time, sizeof(time)); ui_pixel_label_set_text(s_clock, time);
    ui_pixel_battery_set(&s_battery, bsp_battery_soc());

    const bool connected = WifiManager::GetInstance().IsConnected();
    int bars = 0;
    uint32_t color = kPhosDim;
    if (connected) {
        const int rssi = WifiManager::GetInstance().GetRssi();
        bars = rssi >= -60 ? 3 : (rssi >= -75 ? 2 : 1);
        color = kStatus;
    }
    ui_pixel_wifi_bars_set(s_wifi_bars, bars, color);
}

void launcher_ui_on_key(uint8_t btn, app_btn_event_t event) {
    if (btn == BSP_BTN_OK && event == BTN_EVT_PRESS && s_icon) {
        bsp_lvgl_lock(-1);
        card_nudge(6, 140);
        bsp_lvgl_unlock();
        return;
    }
    if (event != BTN_EVT_CLICK && event != BTN_EVT_LONG) return;
    const size_t count = app_registry_get_count();
    if (!count) return;

    if ((btn == BSP_BTN_UP || btn == BSP_BTN_DOWN) && event == BTN_EVT_CLICK) {
        s_selected_index = (s_selected_index + (btn == BSP_BTN_UP ? count - 1 : 1)) % count;
        update_card_content();
        card_nudge(btn == BSP_BTN_UP ? -6 : 6, 170);
    } else if (btn == BSP_BTN_OK) {
        const passport_app_t *app = app_registry_get_by_index(s_selected_index);
        if (app) {
            ESP_LOGI(TAG, "User launched: %s (ID: %d)", app->name, app->id);
            app_registry_switch_to(app->id);
        }
    }
}
