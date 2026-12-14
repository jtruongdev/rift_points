#pragma once
#include <lvgl.h>

// Shared look and helpers for the screens.

// Arcane tabletop: deep navy, gold trim, ivory numbers.
static const lv_color_t COLOR_BG = lv_color_hex(0x070F1C);        // outer edge of each half
static const lv_color_t COLOR_BG_INNER = lv_color_hex(0x10223B);  // toward the divider
static const lv_color_t COLOR_SELECTED = lv_color_hex(0x1F4470);  // selected half, toward the divider
static const lv_color_t COLOR_DIVIDER = lv_color_hex(0x182B44);   // empty point segments
static const lv_color_t COLOR_BUTTON = lv_color_hex(0x10223B);
static const lv_color_t COLOR_BUTTON_PRESSED = lv_color_hex(0x1F4470);
static const lv_color_t COLOR_DIM = lv_color_hex(0x8C97A8);
static const lv_color_t COLOR_GOLD = lv_color_hex(0xE2B95C);
static const lv_color_t COLOR_GOLD_DIM = lv_color_hex(0x8A6D35);
static const lv_color_t COLOR_IVORY = lv_color_hex(0xF4EBD7);

static const lv_coord_t SCREEN = 360;
static const lv_coord_t RING_SIZE = 356;  // accent ring sits just inside the screen edge
static const lv_coord_t RING_WIDTH = 6;
static const lv_coord_t CENTER_BUTTON = 40;

// A plain object with no theme styling, not clickable or scrollable.
static inline lv_obj_t *make_box(lv_obj_t *parent) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static inline lv_obj_t *make_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color) {
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    return l;
}

// A rounded button with a text label.
static inline lv_obj_t *make_button(lv_obj_t *parent, const char *text, lv_coord_t w, lv_coord_t h,
                                    lv_event_cb_t cb) {
    lv_obj_t *btn = make_box(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_style_radius(btn, h / 2, 0);
    lv_obj_set_style_bg_color(btn, COLOR_BUTTON, 0);
    lv_obj_set_style_bg_color(btn, COLOR_BUTTON_PRESSED, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, COLOR_GOLD_DIM, 0);
    lv_obj_set_style_border_color(btn, COLOR_GOLD, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *label = make_label(btn, &lv_font_montserrat_20, COLOR_IVORY);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return btn;
}

// Angles in degrees, 0 at 3 o'clock, clockwise; any integers, end after start.
static inline void set_arc_angles(lv_obj_t *arc, int start, int end) {
    // LVGL wraps an arc whose end is below its start through 0; a full circle is 0..360.
    if (end - start >= 360) lv_arc_set_bg_angles(arc, 0, 360);
    else lv_arc_set_bg_angles(arc, ((start % 360) + 360) % 360, ((end % 360) + 360) % 360);
}

// An arc around the screen centre, `width` thick inwards from its outer edge.
static inline lv_obj_t *make_arc(lv_obj_t *parent, lv_coord_t size, lv_coord_t width,
                                 int start, int end, lv_color_t color) {
    lv_obj_t *arc = lv_arc_create(parent);
    lv_obj_remove_style_all(arc);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(arc, size, size);
    lv_obj_center(arc);
    set_arc_angles(arc, start, end);
    lv_obj_set_style_arc_width(arc, width, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, color, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, false, LV_PART_MAIN);
    return arc;
}
