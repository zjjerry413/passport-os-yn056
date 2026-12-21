#pragma once
#include "lvgl.h"

// Tiny draw vocabulary: no image decoding, retained child objects or canvas.
namespace pixel_scene {
struct Ink {
    lv_layer_t *layer;
    lv_area_t origin;
    lv_draw_rect_dsc_t paint;
    explicit Ink(lv_event_t *event) : layer(lv_event_get_layer(event)) {
        lv_obj_get_coords(static_cast<lv_obj_t *>(lv_event_get_target(event)), &origin);
        lv_draw_rect_dsc_init(&paint);
        paint.bg_opa = LV_OPA_COVER;
    }
    // The panel is refreshed in 12-row bands and every band replays the whole
    // scene. Skip shapes outside the band instead of allocating a draw task
    // that LVGL would discard later (the Home scene has ~70 shapes per band).
    bool visible(const lv_area_t &a) const {
        const lv_area_t &clip = layer->_clip_area;
        return a.x2 >= clip.x1 && a.x1 <= clip.x2 && a.y2 >= clip.y1 && a.y1 <= clip.y2;
    }
    void box(int x, int y, int w, int h, uint32_t color) {
        lv_area_t a{origin.x1 + x, origin.y1 + y, origin.x1 + x + w - 1, origin.y1 + y + h - 1};
        if (!visible(a)) return;
        paint.bg_color = lv_color_hex(color);
        lv_draw_rect(layer, &paint, &a);
    }
    void frame(int x, int y, int w, int h, uint32_t color, int t = 1) {
        box(x, y, w, t, color); box(x, y + h - t, w, t, color);
        box(x, y, t, h, color); box(x + w - t, y, t, h, color);
    }
    void rbox(int x, int y, int w, int h, uint32_t fill, int radius,
              uint32_t border = 0, int border_w = 0) {
        lv_area_t a{origin.x1 + x, origin.y1 + y, origin.x1 + x + w - 1, origin.y1 + y + h - 1};
        if (!visible(a)) return;
        lv_draw_rect_dsc_t d;
        lv_draw_rect_dsc_init(&d);
        d.bg_color = lv_color_hex(fill);
        d.bg_opa = LV_OPA_COVER;
        d.radius = radius;
        if (border_w > 0) {
            d.border_color = lv_color_hex(border);
            d.border_width = border_w;
            d.border_opa = LV_OPA_COVER;
        }
        lv_draw_rect(layer, &d, &a);
    }
    // 圆/椭圆:网页演示图的圆润卡通图标基础形状 (radius 足以覆盖短边即为正圆)。
    void circle(int cx, int cy, int r, uint32_t fill, uint32_t border = 0, int border_w = 0) {
        ellipse(cx, cy, r, r, fill, border, border_w);
    }
    void ellipse(int cx, int cy, int rx, int ry, uint32_t fill,
                 uint32_t border = 0, int border_w = 0) {
        lv_area_t a{origin.x1 + cx - rx, origin.y1 + cy - ry,
                    origin.x1 + cx + rx, origin.y1 + cy + ry};
        if (!visible(a)) return;
        lv_draw_rect_dsc_t d;
        lv_draw_rect_dsc_init(&d);
        d.bg_color = lv_color_hex(fill);
        d.bg_opa = LV_OPA_COVER;
        d.radius = (rx < ry ? rx : ry);  // LVGL 用 radius 近似椭圆圆角
        if (border_w > 0) {
            d.border_color = lv_color_hex(border);
            d.border_width = border_w;
            d.border_opa = LV_OPA_COVER;
        }
        lv_draw_rect(layer, &d, &a);
    }
    // 线段(水平/垂直/斜):用 LVGL line 描述符,给图标画天线/指针/斜杠。
    void line(int x1, int y1, int x2, int y2, uint32_t color, int w = 2) {
        lv_area_t a{origin.x1 + (x1 < x2 ? x1 : x2) - w, origin.y1 + (y1 < y2 ? y1 : y2) - w,
                    origin.x1 + (x1 > x2 ? x1 : x2) + w, origin.y1 + (y1 > y2 ? y1 : y2) + w};
        if (!visible(a)) return;
        lv_draw_line_dsc_t d;
        lv_draw_line_dsc_init(&d);
        d.p1.x = origin.x1 + x1; d.p1.y = origin.y1 + y1;
        d.p2.x = origin.x1 + x2; d.p2.y = origin.y1 + y2;
        d.color = lv_color_hex(color);
        d.width = w;
        d.opa = LV_OPA_COVER;
        d.round_start = 1;
        d.round_end = 1;
        lv_draw_line(layer, &d);
    }
    // 从 1944 官方宣传图抠出的彩色图标(ARGB8888),直接按原尺寸绘制。
    void image(const lv_image_dsc_t *dsc, int x, int y) {
        if (!dsc) return;
        lv_area_t a{origin.x1 + x, origin.y1 + y,
                    origin.x1 + x + (int)dsc->header.w - 1,
                    origin.y1 + y + (int)dsc->header.h - 1};
        if (!visible(a)) return;
        lv_draw_image_dsc_t d;
        lv_draw_image_dsc_init(&d);
        d.src = dsc;
        d.opa = LV_OPA_COVER;
        lv_draw_image(layer, &d, &a);
    }
};
} // namespace pixel_scene
