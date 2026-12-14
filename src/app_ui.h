#pragma once

// The whole app: the Riftbound points screen, with a centre button that opens a small menu
// (battery and New game) and, held, starts a new game.
void app_ui_init();

// Knob clicks: change the selected player's points. Does nothing while the menu is open.
void app_ui_adjust(int delta);
