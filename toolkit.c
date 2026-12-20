/*
 * tinySA Toolkit: task oriented screens for radio amateurs and repeater technicians.
 * Copyright (c) 2026 Tom Kerns
 *
 * This is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3, or (at your option)
 * any later version.
 *
 * The software is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

// This file is not compiled on its own: ui.c #includes it (as it does with vna_browser.c), so the
// code here can use the menu system of ui.c, including its static functions and variables.
//
// Menus are constant tables of menuitem_t, stored in flash: { type, data, label, reference }.
//  - MT_FORM: drawn as full width "form" buttons (as the signal generator screens).
//  - MT_SUBMENU: reference is the menu to open. MT_CANCEL: back one level.
//  - MT_ADV_CALLBACK: reference is a function, called with b != NULL to fill in the button
//    (label, colours) while drawing, and with b == NULL when the button is pressed.
//  - The last row, MT_NONE, ends the menu; its reference can name a menu whose rows are added
//    (menu_back adds "<- BACK").
// The menu system keeps a stack of open menus (menu_stack[], level menu_current_level). Level 0 is
// the classic main menu (menu_top), the Toolkit home screen is always level 1.

// ----------------------------------------------------------------------------------------------
// Band Scan: receive scan ranges. These are display ranges for the spectrum analyzer only; they
// are not authorised transmit ranges and are never used for the signal generator.
// US frequencies, checked 2026-12 against 47 CFR 97.301 (amateur), 95.1763 (GMRS),
// the USCG marine VHF channel table, NOAA Weather Radio and FAA AC 90-50D (see docs/toolkit.md).

typedef struct {
  const char *name;           // shown on the button and in the side menu title
  const char *range;          // shown on the button
  freq_t start;               // Hz
  freq_t stop;                // Hz
} toolkit_band_t;

enum {                        // index into toolkit_bands[], used as the menu "data" value
  TB_HF_ALL, TB_160M, TB_80M, TB_60M, TB_40M, TB_30M, TB_20M, TB_17M, TB_15M, TB_12M, TB_10M,
  TB_6M, TB_2M, TB_125CM, TB_70CM, TB_23CM,
  TB_MARINE, TB_NOAA, TB_GMRS, TB_AIR,
};

static const toolkit_band_t toolkit_bands[] = {
  [TB_HF_ALL] = { "All HF",   "1.8 - 30 MHz",          1800000,   30000000 },
  [TB_160M]   = { "160m",     "1.8 - 2.0 MHz",         1800000,    2000000 },
  [TB_80M]    = { "80m",      "3.5 - 4.0 MHz",         3500000,    4000000 },
  [TB_60M]    = { "60m",      "5.33 - 5.41 MHz",       5330000,    5410000 },  // 5.3515-5.3665 band + old channels
  [TB_40M]    = { "40m",      "7.0 - 7.3 MHz",         7000000,    7300000 },
  [TB_30M]    = { "30m",      "10.1 - 10.15 MHz",     10100000,   10150000 },
  [TB_20M]    = { "20m",      "14.0 - 14.35 MHz",     14000000,   14350000 },
  [TB_17M]    = { "17m",      "18.068 - 18.168 MHz",  18068000,   18168000 },
  [TB_15M]    = { "15m",      "21.0 - 21.45 MHz",     21000000,   21450000 },
  [TB_12M]    = { "12m",      "24.89 - 24.99 MHz",    24890000,   24990000 },
  [TB_10M]    = { "10m",      "28.0 - 29.7 MHz",      28000000,   29700000 },
  [TB_6M]     = { "6m",       "50 - 54 MHz",          50000000,   54000000 },
  [TB_2M]     = { "2m",       "144 - 148 MHz",       144000000,  148000000 },
  [TB_125CM]  = { "1.25m",    "222 - 225 MHz",       222000000,  225000000 },
  [TB_70CM]   = { "70cm",     "420 - 450 MHz",       420000000,  450000000 },
  [TB_23CM]   = { "23cm",     "1240 - 1300 MHz",    1240000000, 1300000000 },  // needs ULTRA mode
  [TB_MARINE] = { "Marine",   "156.0 - 162.05 MHz",  156000000,  162050000 },  // ch 1A 156.050 .. AIS2 162.025
  [TB_NOAA]   = { "NOAA WX",  "162.375 - 162.575",   162375000,  162575000 },  // 7 ch 162.400 .. 162.550
  [TB_GMRS]   = { "GMRS",     "462.5 - 467.75 MHz",  462500000,  467750000 },  // 462.550-.725 and 467.550-.725
  [TB_AIR]    = { "Air (AM)", "118 - 137 MHz",       118000000,  137000000 },  // 118.000 .. 136.975 voice
};

static uint8_t toolkit_band = TB_2M;  // the band last selected, for the side menu title

// Go to a menu at a given level of the menu stack, as menu_push_submenu() and menu_move_back() do
// for one level. Used to jump to the Toolkit home (level 1) or the classic main menu (level 0).
static void toolkit_goto(int level, const menuitem_t *menu)
{
  bool form = current_menu_is_form();
  erase_menu_buttons();
  menu_current_level = level;
  menu_stack[level] = menu;
  if (form != current_menu_is_form())   // form <-> side menu: the whole screen changes
    redraw_request |= REDRAW_AREA | REDRAW_BATTERY | REDRAW_FREQUENCY | REDRAW_CAL_STATUS;
  selection = -1;
  ui_mode_menu();
}

static const menuitem_t menu_toolkit_scan[];

// Configure the spectrum analyzer for a band and show the sweep.
static void toolkit_band_scan(int band_index)
{
  const toolkit_band_t *band = &toolkit_bands[band_index];

  // Above NORMAL_MAX_FREQ (800 MHz on the Ultra) the low input mode needs ULTRA mode
  // (update_min_max_freq() in sa_core.c). Check first, so nothing changes when it is off.
  if (!config.ultra && band->stop > NORMAL_MAX_FREQ) {
    drawMessageBox("Needs ULTRA mode", "CONFIG > MORE > ENABLE ULTRA", 3000);
    return;                             // menu_invoke() redraws the form over the message
  }

  // Known starting point, as PRESET > LOAD DEFAULTS: spectrum analyzer (low input) mode, which
  // also stops any signal generator output, auto RBW, auto attenuation, auto reference level,
  // traces and markers reset. Saved presets, the startup preset and calibration are not touched.
  reset_settings(M_LOW);
  set_refer_output(-1);                 // calibration output off, as LOAD DEFAULTS does
  // reset_settings() keeps EXTERNAL GAIN (sa_core.c, the reset is commented out there), so an
  // attenuator correction from an earlier measurement would silently shift every level: clear it.
  set_external_gain(0.0);

  // START first: it moves STOP up when needed, then STOP. Limits come from update_min_max_freq(),
  // called by reset_settings(): with ULTRA on, maxFreq is far above 1300 MHz.
  set_sweep_frequency(ST_START, band->start);
  set_sweep_frequency(ST_STOP, band->stop);
  toolkit_band = band_index;

  // Put the Band Scan side menu on the stack, then close the menu: the sweep shows full screen,
  // and a touch or a jog press opens the side menu (ui_process_touch() opens the menu stack top).
  erase_menu_buttons();
  if (menu_current_level < MENU_STACK_DEPTH_MAX-1)
    menu_current_level++;
  menu_stack[menu_current_level] = menu_toolkit_scan;
  selection = -1;
  redraw_request |= REDRAW_AREA | REDRAW_BATTERY | REDRAW_FREQUENCY | REDRAW_CAL_STATUS;
  ui_mode_normal();
}

// ---- Callbacks -------------------------------------------------------------------------------

// Entry to the Toolkit, from the classic main menu and from the MODE screen.
static UI_FUNCTION_ADV_CALLBACK(menu_toolkit_acb)
{
  (void)item;
  (void)data;
  if (b)
    return;                             // drawing: the label is fixed
  if (MODE_OUTPUT(setting.mode)) {      // signal generator: switch its output off
    set_mode(M_LOW);                    // as MODE > Spectrum Analyzer: reset_settings() mutes it
    set_refer_output(-1);               // and the calibration output
  }
  toolkit_goto(1, menu_toolkit);
}

static UI_FUNCTION_ADV_CALLBACK(menu_toolkit_band_acb)
{
  (void)item;
  const toolkit_band_t *band = &toolkit_bands[data];
  if (b) {                              // drawing: "2m   144 - 148 MHz"
    plot_printf(b->text, sizeof b->text, "%-8s %s", band->name, band->range);
    return;
  }
  toolkit_band_scan(data);
}

static UI_FUNCTION_ADV_CALLBACK(menu_toolkit_scan_title_acb)
{
  (void)item;
  (void)data;
  if (b)
    plot_printf(b->text, sizeof b->text, "%s", toolkit_bands[toolkit_band].name);
}

static UI_FUNCTION_CALLBACK(menu_toolkit_home_cb)
{
  (void)item;
  (void)data;
  toolkit_goto(1, menu_toolkit);
}

static UI_FUNCTION_CALLBACK(menu_toolkit_classic_cb)
{
  (void)item;
  (void)data;
  toolkit_goto(0, menu_top);
}

// ---- Menus -----------------------------------------------------------------------------------
// Form screens hold at most 10 rows (LCD_HEIGHT/10 = 32 pixels each), the title and BACK included.

#define TOOLKIT_BAND(b)   { MT_FORM | MT_ADV_CALLBACK, b, MT_CUSTOM_LABEL, menu_toolkit_band_acb }

static const menuitem_t menu_toolkit_hf2[] = {
  { MT_FORM | MT_TITLE,   0, "HF BANDS 20m - 10m (receive scan)", NULL },
  TOOLKIT_BAND(TB_20M),
  TOOLKIT_BAND(TB_17M),
  TOOLKIT_BAND(TB_15M),
  TOOLKIT_BAND(TB_12M),
  TOOLKIT_BAND(TB_10M),
  { MT_FORM | MT_NONE,    0, NULL, menu_back }
};

static const menuitem_t menu_toolkit_hf[] = {
  { MT_FORM | MT_TITLE,   0, "HF BANDS (receive scan)", NULL },
  TOOLKIT_BAND(TB_HF_ALL),
  TOOLKIT_BAND(TB_160M),
  TOOLKIT_BAND(TB_80M),
  TOOLKIT_BAND(TB_60M),
  TOOLKIT_BAND(TB_40M),
  TOOLKIT_BAND(TB_30M),
  { MT_FORM | MT_SUBMENU, 0, "20m - 10m       "S_RARROW, menu_toolkit_hf2 },
  { MT_FORM | MT_NONE,    0, NULL, menu_back }
};

static const menuitem_t menu_toolkit_services[] = {
  { MT_FORM | MT_TITLE,   0, "SERVICES (receive scan)", NULL },
  TOOLKIT_BAND(TB_MARINE),
  TOOLKIT_BAND(TB_NOAA),
  TOOLKIT_BAND(TB_GMRS),
  TOOLKIT_BAND(TB_AIR),
  { MT_FORM | MT_NONE,    0, NULL, menu_back }
};

static const menuitem_t menu_toolkit_bands[] = {
  { MT_FORM | MT_TITLE,   0, "BAND SCAN (receive only)", NULL },
  { MT_FORM | MT_SUBMENU, 0, "HF bands        "S_RARROW, menu_toolkit_hf },
  TOOLKIT_BAND(TB_6M),
  TOOLKIT_BAND(TB_2M),
  TOOLKIT_BAND(TB_125CM),
  TOOLKIT_BAND(TB_70CM),
  TOOLKIT_BAND(TB_23CM),
  { MT_FORM | MT_SUBMENU, 0, "Marine, WX, GMRS, Air "S_RARROW, menu_toolkit_services },
  { MT_FORM | MT_NONE,    0, NULL, menu_back }
};

// Home screen. New tools are added as rows here (at most 8 tools besides the title and BACK; more
// tools go into group submenus as the bands do).
static const menuitem_t menu_toolkit[] = {
  { MT_FORM | MT_TITLE,   0, "tinySA Toolkit " TOOLKIT_VERSION, NULL },
  { MT_FORM | MT_SUBMENU, 0, "Band Scan       "S_RARROW, menu_toolkit_bands },
  { MT_FORM | MT_CANCEL,  0, S_LARROW" Classic analyzer", NULL },
  { MT_FORM | MT_NONE,    0, NULL, NULL }  // sentinel
};

// Side menu while a band is shown (normal menu buttons at the right, the sweep stays visible).
static const menuitem_t menu_toolkit_scan[] = {
  { MT_TITLE,    0, MT_CUSTOM_LABEL,     menu_toolkit_scan_title_acb },
  { MT_CANCEL,   0, S_LARROW" BANDS",     NULL },
  { MT_CALLBACK, 0, "TOOLKIT\nHOME",      menu_toolkit_home_cb },
  { MT_CALLBACK, 0, "CLASSIC\nMENU",      menu_toolkit_classic_cb },
  { MT_NONE,     0, NULL, NULL }  // sentinel
};
