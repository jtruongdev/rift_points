#include "riftbound.h"
#include <Arduino.h>
#include <stdio.h>
#include "flipped_font.h"
#include "ui_common.h"

LV_FONT_DECLARE(font_memory_150);

static const lv_color_t COLOR_VICTORY = lv_color_hex(0xFFD36B);
static const lv_coord_t NUMBER_Y = 88;  // from the screen centre, away from the centre button
static const lv_coord_t HALF_H = (SCREEN - 4) / 2;  // a 4px gap holds the divider

// The frame, from the edge in: a gold trim, the point segments, a fine gold inner line.
static const lv_coord_t TRIM_SIZE = 358;
static const lv_coord_t TRIM_WIDTH = 2;
static const lv_coord_t SEGMENT_SIZE = 348;
static const lv_coord_t SEGMENT_WIDTH = 9;
static const lv_coord_t INNER_SIZE = 326;
static const lv_coord_t MEDALLION_SIZE = 58;  // gold circle around the centre button

// Top player sits across the table and reads everything upside down.
struct Side {
    lv_color_t accent;
    lv_align_t align;
    int sy;               // -1 top, +1 bottom
    bool flipped;
    int ring_from;        // where the first point's segment starts, degrees, filling counter-clockwise
};

static const Side SIDES[2] = {
    {lv_color_hex(0xF0733C), LV_ALIGN_TOP_MID, -1, true, 360},    // top, ember: fills from its left (screen right)
    {lv_color_hex(0x3FB6F2), LV_ALIGN_BOTTOM_MID, +1, false, 180}, // bottom, azure: fills from its left
};

static lv_font_t flipped_150;
static int points[2];
static int selected = -1;
static lv_obj_t *bgs[2];
static lv_obj_t *numbers[2];
static lv_obj_t *trims[2];
static lv_obj_t *segments[2][RIFT_VICTORY];

static bool won(int i) {
    return points[i] >= RIFT_VICTORY && points[i] > points[1 - i];
}

// Each half darkens toward the screen edge and glows toward the divider; brighter when selected.
static void set_half_gradient(int i) {
    lv_color_t inner = selected == i ? COLOR_SELECTED : COLOR_BG_INNER;
    bool top = SIDES[i].sy < 0;
    lv_obj_set_style_bg_color(bgs[i], top ? COLOR_BG : inner, 0);
    lv_obj_set_style_bg_grad_color(bgs[i], top ? inner : COLOR_BG, 0);
}

static void render() {
    for (int i = 0; i < 2; i++) {
        const Side &s = SIDES[i];
        bool w = won(i);
        set_half_gradient(i);

        char buf[8];
        snprintf(buf, sizeof buf, "%d", points[i]);
        if (s.flipped) flipped_font_reverse(buf);
        lv_label_set_text(numbers[i], buf);
        lv_obj_set_style_text_color(numbers[i], w ? COLOR_VICTORY : COLOR_IVORY, 0);

        // One segment per point toward victory; that side's whole frame turns gold once it has won.
        lv_obj_set_style_arc_color(trims[i], w ? COLOR_VICTORY : COLOR_GOLD_DIM, LV_PART_MAIN);
        for (int k = 0; k < RIFT_VICTORY; k++) {
            lv_color_t c = w ? COLOR_VICTORY : k < points[i] ? s.accent : COLOR_DIVIDER;
            lv_obj_set_style_arc_color(segments[i][k], c, LV_PART_MAIN);
        }
    }
}

static void on_half_clicked(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    selected = (selected == i) ? -1 : i;
    Serial.printf("riftbound tap: player %d, selected %d\n", i, selected);
    render();
}

// Half of the divider: a gold line that fades into the background toward the screen edge.
static void make_divider_half(lv_obj_t *screen, bool left) {
    lv_obj_t *line = make_box(screen);
    lv_obj_set_size(line, SCREEN / 2, 2);
    lv_obj_align(line, left ? LV_ALIGN_LEFT_MID : LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_grad_dir(line, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_bg_color(line, left ? COLOR_BG_INNER : COLOR_GOLD, 0);
    lv_obj_set_style_bg_grad_color(line, left ? COLOR_GOLD : COLOR_BG_INNER, 0);
}

void riftbound_build(lv_obj_t *screen) {
    flipped_font_init(&flipped_150, &font_memory_150);

    for (int i = 0; i < 2; i++) {
        const Side &s = SIDES[i];
        bgs[i] = make_box(screen);
        lv_obj_set_size(bgs[i], SCREEN, HALF_H);
        lv_obj_align(bgs[i], s.align, 0, 0);
        lv_obj_set_style_bg_opa(bgs[i], LV_OPA_COVER, 0);
        lv_obj_set_style_bg_grad_dir(bgs[i], LV_GRAD_DIR_VER, 0);
        lv_obj_add_flag(bgs[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(bgs[i], on_half_clicked, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);
    }

    make_divider_half(screen, true);
    make_divider_half(screen, false);
    make_arc(screen, MEDALLION_SIZE, 2, 0, 360, COLOR_GOLD_DIM);

    for (int i = 0; i < 2; i++) {
        const Side &s = SIDES[i];
        trims[i] = make_arc(screen, TRIM_SIZE, TRIM_WIDTH, s.ring_from - 180, s.ring_from, COLOR_GOLD_DIM);
        make_arc(screen, INNER_SIZE, 1, s.ring_from - 180, s.ring_from, COLOR_GOLD_DIM);
        // Half the ring split into equal segments, with small gaps between them.
        for (int k = 0; k < RIFT_VICTORY; k++) {
            int a0 = s.ring_from - 180 * (k + 1) / RIFT_VICTORY;
            int a1 = s.ring_from - 180 * k / RIFT_VICTORY;
            segments[i][k] = make_arc(screen, SEGMENT_SIZE, SEGMENT_WIDTH, a0 + 2, a1 - 2, COLOR_DIVIDER);
        }
        numbers[i] = make_label(screen, s.flipped ? &flipped_150 : &font_memory_150, COLOR_IVORY);
        lv_obj_align(numbers[i], LV_ALIGN_CENTER, 0, s.sy * NUMBER_Y);
    }
    render();
}

void riftbound_adjust(int delta) {
    if (selected < 0) return;
    points[selected] = constrain(points[selected] + delta, 0, RIFT_MAX);
    render();
}

void riftbound_reset() {
    points[0] = points[1] = 0;
    selected = -1;
    render();
}

void riftbound_deselect() {
    selected = -1;
    render();
}
