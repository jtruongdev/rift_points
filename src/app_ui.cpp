#include "app_ui.h"
#include <Arduino.h>
#include <lvgl.h>
#include "battery.h"
#include "riftbound.h"
#include "ui_common.h"

static const lv_color_t COLOR_LOW = lv_color_hex(0xFF5A36);
static const lv_color_t COLOR_CHARGE = lv_color_hex(0x34C759);

static const lv_coord_t MENU_BUTTON_W = 156;
static const lv_coord_t MENU_BUTTON_H = 44;

static bool menu_open = false;
static lv_obj_t *menu;
static lv_obj_t *center_icon;
static lv_obj_t *bat_body;
static lv_obj_t *bat_nub;
static lv_obj_t *bat_bars[3];
static lv_obj_t *bat_bolt;
static lv_obj_t *bat_text;

// Battery outline with three level bars and a terminal nub.
static lv_obj_t *make_battery_icon(lv_obj_t *parent) {
    lv_obj_t *icon = make_box(parent);
    lv_obj_set_size(icon, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(icon, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(icon, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(icon, 1, 0);

    bat_body = make_box(icon);
    lv_obj_set_size(bat_body, 38, 20);
    lv_obj_set_style_border_width(bat_body, 2, 0);
    lv_obj_set_style_radius(bat_body, 4, 0);
    lv_obj_set_style_pad_all(bat_body, 3, 0);
    lv_obj_set_style_pad_column(bat_body, 2, 0);
    lv_obj_set_flex_flow(bat_body, LV_FLEX_FLOW_ROW);

    for (auto &bar : bat_bars) {
        bar = make_box(bat_body);
        lv_obj_set_height(bar, LV_PCT(100));
        lv_obj_set_flex_grow(bar, 1);
        lv_obj_set_style_radius(bar, 1, 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    }

    bat_bolt = make_label(bat_body, &lv_font_montserrat_14, COLOR_CHARGE);
    lv_obj_add_flag(bat_bolt, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_label_set_text(bat_bolt, LV_SYMBOL_CHARGE);
    lv_obj_center(bat_bolt);

    bat_nub = make_box(icon);
    lv_obj_set_size(bat_nub, 3, 8);
    lv_obj_set_style_radius(bat_nub, 1, 0);
    lv_obj_set_style_bg_opa(bat_nub, LV_OPA_COVER, 0);
    return icon;
}

// High (>60%): 3 bars, medium (>25%): 2 bars, low: 1 bar in red.
// Charging: green outline with a lightning bolt in place of the bars.
static void update_battery(lv_timer_t *) {
    battery_update();
    bool charging = battery_charging();
    int pct = battery_percent();
    int bars = charging ? 0 : pct > 60 ? 3 : pct > 25 ? 2 : 1;
    lv_color_t c = charging ? COLOR_CHARGE : bars == 1 ? COLOR_LOW : COLOR_DIM;
    lv_obj_set_style_border_color(bat_body, c, 0);
    lv_obj_set_style_bg_color(bat_nub, c, 0);
    for (int i = 0; i < 3; i++) {
        lv_obj_set_style_bg_color(bat_bars[i], c, 0);
        lv_obj_set_style_bg_opa(bat_bars[i], i < bars ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
    if (charging) lv_obj_clear_flag(bat_bolt, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(bat_bolt, LV_OBJ_FLAG_HIDDEN);

    // The voltage reads high while charging, so the percentage means little then.
    if (charging) {
        lv_label_set_text(bat_text, "Charging");
        lv_obj_set_style_text_color(bat_text, COLOR_CHARGE, 0);
    } else {
        lv_label_set_text_fmt(bat_text, "%d%%", pct);
        lv_obj_set_style_text_color(bat_text, COLOR_IVORY, 0);
    }
}

static void set_menu_open(bool open) {
    menu_open = open;
    if (open) {
        riftbound_deselect();
        update_battery(nullptr);
        lv_obj_clear_flag(menu, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(center_icon, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(menu, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(center_icon, LV_OBJ_FLAG_HIDDEN);
    }
}

static void on_center_clicked(lv_event_t *) {
    set_menu_open(!menu_open);
}

// Holding the centre button on the points screen starts a new game.
static void on_center_long_pressed(lv_event_t *) {
    if (!menu_open) riftbound_reset();
}

static void on_new_game(lv_event_t *) {
    riftbound_reset();
    set_menu_open(false);
}

static void make_menu(lv_obj_t *scr) {
    // Covers the points screen and takes its taps while open.
    menu = make_box(scr);
    lv_obj_set_size(menu, SCREEN, SCREEN);
    lv_obj_set_style_bg_color(menu, COLOR_BG_INNER, 0);
    lv_obj_set_style_bg_grad_color(menu, COLOR_BG, 0);
    lv_obj_set_style_bg_grad_dir(menu, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(menu, LV_OPA_COVER, 0);
    make_arc(menu, 358, 2, 0, 360, COLOR_GOLD_DIM);
    lv_obj_add_flag(menu, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *title = make_label(menu, &lv_font_montserrat_14, COLOR_GOLD);
    lv_obj_set_style_text_letter_space(title, 3, 0);
    lv_label_set_text(title, "RIFTBOUND");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -124);

    // Battery: icon and percentage in a row above the centre button.
    lv_obj_t *battery = make_box(menu);
    lv_obj_set_size(battery, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(battery, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(battery, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(battery, 10, 0);
    lv_obj_align(battery, LV_ALIGN_CENTER, 0, -70);
    make_battery_icon(battery);
    bat_text = make_label(battery, &lv_font_montserrat_20, COLOR_IVORY);

    lv_obj_t *new_game = make_button(menu, "New game", MENU_BUTTON_W, MENU_BUTTON_H, on_new_game);
    lv_obj_align(new_game, LV_ALIGN_CENTER, 0, 72);
}

void app_ui_init() {
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, COLOR_BG, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    riftbound_build(scr);
    make_menu(scr);

    // Centre button, above the menu so it can also close it.
    lv_obj_t *center = make_box(scr);
    lv_obj_set_size(center, CENTER_BUTTON, CENTER_BUTTON);
    lv_obj_center(center);
    lv_obj_set_style_radius(center, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(center, COLOR_BUTTON, 0);
    lv_obj_set_style_bg_color(center, COLOR_BUTTON_PRESSED, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(center, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(center, COLOR_GOLD, 0);
    lv_obj_set_style_border_width(center, 2, 0);
    lv_obj_add_flag(center, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(center, 10);  // easier to hit than it looks
    lv_obj_add_event_cb(center, on_center_clicked, LV_EVENT_SHORT_CLICKED, nullptr);
    lv_obj_add_event_cb(center, on_center_long_pressed, LV_EVENT_LONG_PRESSED, nullptr);

    center_icon = make_label(center, &lv_font_montserrat_14, COLOR_GOLD);
    lv_label_set_text(center_icon, LV_SYMBOL_CLOSE);
    lv_obj_center(center_icon);
    lv_obj_add_flag(center_icon, LV_OBJ_FLAG_HIDDEN);

    update_battery(nullptr);
    lv_timer_create(update_battery, 5000, nullptr);
}

void app_ui_adjust(int delta) {
    if (!menu_open) riftbound_adjust(delta);
}
