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
  uint32_t start_khz;         // kHz: every band edge is a whole kHz, and 32 bits instead of the
  uint32_t stop_khz;          // Ultra's 64 bit freq_t halve the table; the button text is made from them
} toolkit_band_t;

enum {                        // index into toolkit_bands[], used as the menu "data" value
  TB_HF_ALL, TB_160M, TB_80M, TB_60M, TB_40M, TB_30M, TB_20M, TB_17M, TB_15M, TB_12M, TB_10M,
  TB_6M, TB_2M, TB_125CM, TB_70CM, TB_23CM,
  TB_MARINE, TB_NOAA, TB_GMRS, TB_AIR,
};

static const toolkit_band_t toolkit_bands[] = {
  [TB_HF_ALL] = { "All HF",      1800,   30000 },
  [TB_160M]   = { "160m",        1800,    2000 },
  [TB_80M]    = { "80m",         3500,    4000 },
  [TB_60M]    = { "60m",         5330,    5410 },  // 5.3515-5.3665 band + old channels
  [TB_40M]    = { "40m",         7000,    7300 },
  [TB_30M]    = { "30m",        10100,   10150 },
  [TB_20M]    = { "20m",        14000,   14350 },
  [TB_17M]    = { "17m",        18068,   18168 },
  [TB_15M]    = { "15m",        21000,   21450 },
  [TB_12M]    = { "12m",        24890,   24990 },
  [TB_10M]    = { "10m",        28000,   29700 },
  [TB_6M]     = { "6m",         50000,   54000 },
  [TB_2M]     = { "2m",        144000,  148000 },
  [TB_125CM]  = { "1.25m",     222000,  225000 },
  [TB_70CM]   = { "70cm",      420000,  450000 },
  [TB_23CM]   = { "23cm",     1240000, 1300000 },  // needs ULTRA mode
  [TB_MARINE] = { "Marine",    156000,  162050 },  // ch 1A 156.050 .. AIS2 162.025
  [TB_NOAA]   = { "NOAA WX",   162375,  162575 },  // 7 ch 162.400 .. 162.550
  [TB_GMRS]   = { "GMRS",      462500,  467750 },  // 462.550-.725 and 467.550-.725
  [TB_AIR]    = { "Air (AM)",  118000,  137000 },  // 118.000 .. 136.975 voice
};

static uint8_t toolkit_band = TB_2M;  // the band last selected, for the side menu title

// Session memory: the tool last opened and each page's carrier frequency, kept while the tinySA
// is on, and in the RTC backup registers across power cycles (tk_bk_save()).
enum { TK_T_NONE, TK_T_BAND, TK_T_HARM, TK_T_PUR, TK_T_HUNT, TK_T_RX };
enum { TK_START_HOME, TK_START_CLASSIC, TK_START_LAST };
static uint8_t tk_last;                   // TK_T_...
static uint8_t tk_start;                  // startup screen preference, TK_START_...
static uint32_t tk_mem[3];                // 100 Hz units (as stored), 0: none. Harmonic Check, Spectral Purity, Signal Hunt NARROW
static void    tk_bk_save(void);

// Go to a menu at a given level of the menu stack, as menu_push_submenu() and menu_move_back() do
// for one level. Used to jump to the Toolkit home (level 1) or a tool (level 2).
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
static const menuitem_t menu_toolkit_hunt[];
static const menuitem_t menu_toolkit_bands[];
static bool sh_pick_band(int band);

// Configure the spectrum analyzer for a band and show the sweep.
static void toolkit_band_scan(int band_index)
{
  const toolkit_band_t *band = &toolkit_bands[band_index];

  // Above NORMAL_MAX_FREQ (800 MHz on the Ultra) the low input mode needs ULTRA mode
  // (update_min_max_freq() in sa_core.c). Check first, so nothing changes when it is off.
  if (!config.ultra && band->stop_khz * (freq_t)1000 > NORMAL_MAX_FREQ) {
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
  set_sweep_frequency(ST_START, band->start_khz * (freq_t)1000);
  set_sweep_frequency(ST_STOP, band->stop_khz * (freq_t)1000);
  toolkit_band = band_index;
  tk_last = TK_T_BAND;
  tk_bk_save();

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

// ---- Formatting helpers ----------------------------------------------------------------------

// plot_printf() with one float: C passes a float to a variable argument function as a double,
// and each call site converted it itself (a call to __aeabi_f2d). Done once here.
static void tk_f(char *buf, int size, const char *fmt, float v)
{
  plot_printf(buf, size, fmt, v);
}

// kHz as MHz without trailing zeros: 1800 -> "1.8", 144000 -> "144", 18068 -> "18.068".
// Writes at most 8 characters (and the terminating zero), returns the length.
static int tk_mhz(char *p, uint32_t khz)
{
  int n = plot_printf(p, 9, "%u.%03u", (unsigned)(khz / 1000), (unsigned)(khz % 1000));
  while (p[n - 1] == '0')
    n--;
  if (p[n - 1] == '.')
    n--;
  p[n] = 0;
  return n;
}

// A fixed button label
static void tk_label(ui_button_t *b, const char *s)
{
  plot_printf(b->text, sizeof b->text, "%s", s);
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
  if (b) {                              // drawing: "2m       144 - 148 MHz"
    char *p = b->text;
    p += plot_printf(p, 10, "%-8s ", band->name);
    p += tk_mhz(p, band->start_khz);
    p += plot_printf(p, 4, " - ");
    p += tk_mhz(p, band->stop_khz);
    plot_printf(p, 5, " MHz");          // 30 characters at most ("NOAA WX  162.375 - 162.575 MHz")
    return;
  }
  if (!sh_pick_band(data))              // Signal Hunt BROAD picks its range here
    toolkit_band_scan(data);
}

static UI_FUNCTION_ADV_CALLBACK(menu_toolkit_scan_title_acb)
{
  (void)item;
  (void)data;
  if (b)
    tk_label(b, toolkit_bands[toolkit_band].name);
}

static UI_FUNCTION_CALLBACK(menu_toolkit_home_cb)
{
  (void)item;
  (void)data;
  toolkit_goto(1, menu_toolkit);
}

// ==============================================================================================
// Harmonic Check: the levels of the 2nd to 8th harmonic of a transmitter, relative to its
// fundamental (dBc). It reuses upstream's MEASURE > HARMONIC (measurement M_IMD):
//  - multi band sweep (setting.bands[], __BANDS__): band 0 is the fundamental +/-100 kHz, band n-1
//    harmonic n. The sweep points are shared over the bands only, so the RBW is a few kHz instead
//    of the 850 kHz of a full 0 .. 8*f sweep: a noise floor about 20 dB lower.
//  - marker 0 tracks the strongest signal (the fundamental), markers 1..7 are delta markers that
//    upstream moves to the peak near n*f after every sweep (sa_core.c, search_maximum()).
// On top of that this code checks every sweep: the fundamental must be in band 0 and well above
// its noise floor, a harmonic counts as measured only when it is clearly above its band's floor.
// Upstream averages 4 sweeps; here every sweep stands alone (AV_OFF), so a carrier that goes
// away clears the results at once instead of fading out of an average.
//
// It all runs in the sweep thread: toolkit_process() is called from its loop (main.c) after
// every pass, the UI (ui_process()) runs in that same thread, so no locking is needed.

#define HC_HARMONICS      7               // H2 .. H8: bands 1..7 and markers 1..7
#if MARKERS_MAX < HC_HARMONICS + 1 || BANDS_MAX < HC_HARMONICS + 1
#error "Harmonic Check needs 8 markers and 8 bands"
#endif
#define HC_HALF_SPAN      100000U         // Hz, each band is n*f +/- 100 kHz
#define HC_MIN_FUND       1000000U        // Hz, lowest fundamental
#define HC_MAX_DRIFT      (HC_HALF_SPAN * 3 / 4 / (HC_HARMONICS + 1))   // Hz, about 9.4 kHz: H8 75 kHz off
#define HC_SETTLE         4               // sweeps averaged before the bands are moved
#define HC_FIND_START     1500000U        // Hz, AUTO FIND starts above the 0 Hz LO feedthrough
#define HC_FIND_ULTRA     1350000000U     // Hz, AUTO FIND stop with ULTRA on (covers 23 cm)
#define HC_ZOOM_HALF      2000000U        // Hz, AUTO FIND second sweep: peak +/-2 MHz
#define HC_FIND_MIN_DBM   (-60.0f)        // AUTO FIND ignores weaker signals (at the input)
#define HC_FUND_MIN_DB    20.0f           // fundamental: at least this far above its floor
#define HC_DETECT_DB      6.0f            // harmonic: at least this far above its floor
#define HC_APPROX_DB      10.0f           // below this margin it is shown as approximate (~)

enum { HC_OFF, HC_START, HC_FIND_WIDE, HC_FIND_ZOOM, HC_CONFIRM, HC_MEASURE };
enum { HC_OUT_OF_RANGE, HC_NOT_DETECTED, HC_APPROX, HC_MEASURED };

typedef struct {
  float   level;                          // dBm at the input connector
  float   floor;                          // dBm at the input, median of the band: the noise floor
  uint8_t status;                         // HC_OUT_OF_RANGE .. HC_MEASURED
  bool    lo_harmonic;                    // measured in the analyzer's LO harmonic mode
} hc_harmonic_t;

static struct {
  uint8_t state;                          // HC_OFF .. HC_MEASURE
  uint8_t sweeps;                         // sweeps analysed since the measurement was set up
  bool    valid;                          // the last sweep found the fundamental
  bool    shown;                          // the results page was drawn in the last pass
  bool    full;                           // redraw the whole page
  bool    dirty;                          // new values: redraw the values
  bool    menu_dirty;                     // button labels changed
  uint8_t seen;                           // sweeps in the average below, up to HC_SETTLE
  int32_t drift;                          // Hz, average of f_meas - f0 (Harmonic Check)
  const char *msg;                        // a note for the START page (why we are back there)
  freq_t  f0;                             // Hz, the fundamental the bands are set up for
  freq_t  f_meas;                         // Hz, measured fundamental (marker 0, interpolated)
  float   in0;                            // dBm, fundamental level at the input connector
  hc_harmonic_t h[HC_HARMONICS];          // h[0] is H2
} hc;

// ---- Spectral Purity ---------------------------------------------------------------------------
// The second mode of the same page: the carrier with a span of 200 kHz, 2 MHz or 20 MHz around
// it (one plain sweep, automatic RBW), and the strongest other peaks in that span in dBc. It shares
// with Harmonic Check the fundamental entry (FUND FREQ, AUTO FIND + USE THIS), the noise floor,
// the level lines, warnings, HOLD/RUN, EXT GAIN and SPECTRUM.
//
// Carrier lock: right after a setup (USE THIS, FUND FREQ, SPAN) the carrier is searched within
// +/-10 % of the span around the given frequency. Once found it is "acquired": from then on it is
// only searched within +/-3 points (at least 1 RBW) of where it was in the last valid sweep. A
// slowly drifting carrier is followed, a jump to a signal further away is not: then the carrier
// counts as lost and the results are cleared until it is back, or the user sets it up again.
// Limits: the setup takes the strongest signal within +/-10 % of the span, and a different
// signal within the +/-3 point window, 20 dB over the floor, is taken as the carrier: the lock
// follows frequency only.
#define SP_PEAKS          6               // peaks shown
#define SP_PROMINENCE     5.0f            // dB a peak must rise and fall, as upstream's default
                                          // peak margin (setting.noise, MARKER > SEARCH)
#define SP_EXCL_RBW       5               // carrier zone: at least +/-5 RBW (the filter skirt)
#define SP_FOLLOW_PART    10              // skirt follow: at most 1/10 of the points per side

static const freq_t sp_half[3] = { 100000U, 1000000U, 10000000U };   // half of the total span

static struct {
  bool     on;                            // the page is Spectral Purity, not Harmonic Check
  uint8_t  span;                          // 0 .. 2: 200 kHz, 2 MHz, 20 MHz
  bool     acquired;                      // the carrier was found since the setup: lock tight
  bool     clamped;                       // the span was cut at a frequency limit
  bool     capped;                        // the skirt follow hit its limit on a side
  uint8_t  n;                             // peaks found in the last valid sweep
  uint16_t ex_lo, ex_hi;                  // excluded points (carrier and skirts)
  uint16_t idx[SP_PEAKS];                 // their sweep points, strongest first
  float    level[SP_PEAKS];               // their levels, dBm at the input
  freq_t   start, stop;                   // the sweep as set up
} sp = { .span = 1 };

// ---- Peak persistence (Spectral Purity, Signal Hunt) -------------------------------------------
// How often each detected peak came back in the last 5 valid sweeps: seen in at least 3 of them,
// within 2 sweep points of where it was last seen, it counts as recurring. Peaks seen less often
// are not hidden: they are shown as unconfirmed (an intermittent signal, or noise that just
// crossed the detection level). Up to PP_MAX different peaks are followed; reset by every setup.
#define PP_MAX        8
#define PP_SWEEPS     5
#define PP_RECUR      3

static struct {
  freq_t  f[PP_MAX];                      // where the peak was last seen
  uint8_t seen[PP_MAX];                   // bit 0: the last sweep .. bit 4: five sweeps ago; 0: free
} pp;

static void pp_reset(void)
{
  memset(&pp, 0, sizeof pp);
}

static freq_t pp_tol(void)                // 2 sweep points, in Hz
{
  return 2 * get_sweep_frequency(ST_SPAN) / (sweep_points - 1);
}

static int pp_bits(uint8_t s)             // in how many sweeps an entry was seen
{
  int c = 0;
  for (; s; s >>= 1)
    c += s & 1;
  return c;
}

// The entry within tol of f; of several (a peak that moved), the one seen most often.
static int pp_find(freq_t f, freq_t tol)
{
  int r = -1;
  for (int k = 0; k < PP_MAX; k++)
    if (pp.seen[k] && (f > pp.f[k] ? f - pp.f[k] : pp.f[k] - f) <= tol
        && (r < 0 || pp_bits(pp.seen[k]) > pp_bits(pp.seen[r])))
      r = k;
  return r;
}

// After a valid sweep: age every entry by one sweep, then mark the peaks found. A new peak takes
// the entry seen least often (a free one first), never one marked in this sweep: so every peak
// of the sweep (at most PP_MAX) is followed and counts itself, and a peak on screen shows 1/5
// or more. (In the first 0.6.0 build a new peak found no free entry once noise peaks had taken
// them all, and showed 0/5.)
static void pp_update(const uint16_t *idx, int n)
{
  const freq_t tol = pp_tol();
  for (int k = 0; k < PP_MAX; k++)
    pp.seen[k] = (pp.seen[k] << 1) & ((1 << PP_SWEEPS) - 1);
  for (int j = 0; j < n; j++) {
    const freq_t f = getFrequency(idx[j]);
    int k = pp_find(f, tol);
    if (k < 0)
      for (int i = 0; i < PP_MAX; i++)    // the least seen entry not marked in this sweep
        if (!(pp.seen[i] & 1) && (k < 0 || pp_bits(pp.seen[i]) < pp_bits(pp.seen[k])))
          k = i;
    if (k >= 0) {
      pp.seen[k] |= 1;
      pp.f[k] = f;
    }
  }
}

static int pp_count(uint16_t i)           // in how many of the last 5 sweeps, this one included
{
  const int k = pp_find(getFrequency(i), pp_tol());
  return k < 0 ? 0 : pp_bits(pp.seen[k]);
}

// ---- Signal Hunt -------------------------------------------------------------------------------
// The third mode of the same page: a big, fast level reading for finding a signal or a noise source.
//  NARROW: one signal. A 200 kHz sweep of 101 points around it (auto RBW, about 10 kHz), the
//          signal tracked with Spectral Purity's lock (+/-10 % of the points after a setup, then
//          +/-3 points or 1 RBW); the level is its peak, at the input. Optional zero span: one
//          frequency, 10 kHz RBW, the strongest of the time samples; fastest, no tracking and
//          no noise floor reference.
//  BROAD:  noise over a band or a custom range: the median of the sweep (stations on less than
//          half of the points do not move it), as a density in dBm/Hz with upstream's noise
//          marker correction (plot.c). An estimate of the noise density, not total noise power.
// Peak hold and "from peak" compare readings: they are reset when the range, the RBW, EXT GAIN
// or the attenuation (LNA included) changes, because the readings would no longer compare.
#define SH_SPAN       200000U             // Hz, NARROW: the span around the signal
#define SH_POINTS     101                 // NARROW: fewer points than 450, faster updates
#define SH_ZERO_RBW   100                 // x10 kHz: 10 kHz RBW in zero span (auto would be 600)
#define SH_BAR_DB     100.0f              // the bar spans 100 dB: -120 .. -20 dBm, -170 .. -70 dBm/Hz
#define SH_BAR_W      384                 // pixels
#define SH_CONFIRM    3                   // NARROW: detections in a row before a level is shown

static struct {
  bool     on;                            // the page is Signal Hunt
  bool     broad;                         // BROAD instead of NARROW
  bool     zero;                          // NARROW in zero span
  uint8_t  hits;                          // NARROW: detections in a row near each other
  bool     peak_ok;                       // a peak is held
  bool     snap;                          // the settings for the peak comparison are taken
  bool     lna;                           // those settings: LNA,
  uint8_t  att_x2;                        // attenuation,
  uint16_t rbw_x10;                       // RBW,
  float    gain;                          // EXT GAIN
  const char *note;                       // what changed when the peak was reset
  const char *name;                       // BROAD: the band name, or "Custom"
  freq_t   bstart, bstop;                 // BROAD: the range
  freq_t   start, stop;                   // the sweep as set up
  freq_t   cand;                          // NARROW: where the last detection was
  float    level;                         // NARROW: dBm, BROAD: dBm/Hz, at the input
  float    peak;                          // highest level since the reset
  float    floor;                         // NARROW: noise floor, dBm at the input
  float    max;                           // strongest point of the sweep, dBm at the input
  uint8_t  n, recur;                      // BROAD: peaks found, of them recurring
  uint16_t best;                          // BROAD: the strongest recurring peak (sweep point)
} sh = { .name = "All HF", .bstart = 1800000U, .bstop = 30000000U };

bool toolkit_tone;                        // Signal Hunt tone on; read by sweep() (sa_core.c)
static uint16_t sh_pitch;                 // Hz of the tone sounding, 0: silent

// ---- Receiver Test -----------------------------------------------------------------------------
// The fourth mode of the page: upstream's low output generator (M_GENLOW) as a signal source for
// receiver sensitivity tests (12 dB SINAD or 10 dB S/N, squelch, MDS). The level is set and shown
// as the nominal level at the radio: generator output + EXT GAIN (an attenuator profile, -40 for
// 40 dB). RF is off on entry and after any change of frequency, modulation or EXT GAIN (also over
// USB), and when the tool is left; only RF ON switches it on. Level steps keep it on. Recorded
// results are cleared with any of those changes: they belong to one setup.
#define RX_RESULTS    4                   // SINAD or S/N, squelch opens, squelch closes, MDS

static const struct {
  uint8_t mo, dev_div100, depth;          // upstream's modulation, FM deviation / 100 Hz, AM depth %
  const char *text, *label;
} rx_mods[] = {                           // FM is upstream's MO_WFM: the Ultra's adjustable FM
  { MO_NONE, 0,  0,  "CW",                    "CW" },
  { MO_WFM,  30, 0,  "FM 1 kHz +/-3 kHz",     "FM 3k" },
  { MO_WFM,  15, 0,  "FM 1 kHz +/-1.5 kHz",   "FM 1.5k" },
  { MO_AM,   0,  30, "AM 1 kHz 30%",          "AM 30%" },
};

static struct {
  bool     on;                            // the page is Receiver Test
  bool     meter;                         // the SINAD / S/N result was read on a meter
  bool     mute;                          // seen: RF off
  uint8_t  mod, step;                     // rx_mods[] preset; level step 1, 3 or 10 dB
  uint8_t  have;                          // results recorded, one bit each
  uint8_t  mo, dev, depth;                // seen: modulation settings
  freq_t   f;                             // the test frequency (also: seen)
  float    gain, level;                   // seen: EXT GAIN, generator output level
  float    mark[RX_RESULTS];              // results: nominal dBm at the radio
  const char *note;                       // why the results were cleared
} rx = { .f = 146520000U, .mod = 1, .level = -73.0f };

static void rx_draw(void);
static void rx_check(void);
static void rx_off(void);
static const menuitem_t menu_toolkit_rx[], menu_rx_mark[];

// ---- Attenuator profiles: storage --------------------------------------------------------------
// Eight named attenuators (name and loss), kept in the last 2 KB flash page, 0x0803F800. Upstream
// does not use that page (STM32F303xC.ld: flash7 = 0x0803C000, 16 KB; nanovna.h: config 4 KB, then
// 5 presets of 2 KB end at 0x0803F800), clearconfig erases only upstream's 14 KB, and the SD card
// update never writes at or above 0x0803C000. A full chip erase does destroy it.
// Flash reads like memory, so the page is read in place. Writing it means: unlock, erase the whole
// 2 KB page (about 20-40 ms, the CPU waits), program 16 bit words. That happens only on SAVE,
// never at startup, and the result is read back and compared.
// Not assumed for later upstream versions: the #if checks below stop the build if upstream's save
// area ever reaches this page; magic, version, size and checksum make a page written by anything
// else read as "no profiles".
#define TKP_COUNT     8
#define TKP_NAME_LEN  12                  // 11 characters and the terminating 0
#define TKP_ADDR      0x0803F800U
#define TKP_MAGIC     0x31504B54U         // "TKP1"
#if (TKP_ADDR % FLASH_PAGESIZE) != 0
#error "Attenuator profile page is not on a flash page boundary"
#endif
#if TKP_ADDR < SAVE_CONFIG_ADDR + SAVE_CONFIG_AREA_SIZE
#error "Attenuator profile page overlaps upstream's config / preset save area"
#endif
#if TKP_ADDR + FLASH_PAGESIZE > FLASH_END
#error "Attenuator profile page is past the end of flash"
#endif

typedef struct {
  char  name[TKP_NAME_LEN];               // empty: unused slot
  float loss;                             // dB, positive: EXT GAIN = -loss
} tkp_profile_t;

typedef struct {
  uint32_t      magic;
  uint16_t      version;
  uint16_t      size;                     // sizeof(tkp_page_t)
  tkp_profile_t p[TKP_COUNT];
  uint32_t      checksum;                 // upstream's checksum() of everything before it
} tkp_page_t;
typedef char tkp_assert_size[sizeof(tkp_page_t) <= FLASH_PAGESIZE && sizeof(tkp_page_t) % 4 == 0 ? 1 : -1];

// flash.c (upstream): not declared in nanovna.h
int  flash_erase_page(uint32_t page_address);
void flash_program_half_word(uint32_t address, uint16_t data);
void flash_unlock(void);

static tkp_page_t tkp;                    // RAM copy: edited here, written to flash only by SAVE
static bool   tkp_dirty;                  // edits not saved yet
static int8_t tkp_active = -1;            // profile applied as EXT GAIN, -1: none
static float  tkp_active_gain;            // the EXT GAIN it set

static bool tkp_valid(const tkp_page_t *p)
{
  return p->magic == TKP_MAGIC && p->version == 1 && p->size == sizeof(tkp_page_t)
      && checksum(p, offsetof(tkp_page_t, checksum)) == p->checksum;
}

static void tkp_load(void)                // read only; unsaved edits are kept
{
  if (tkp_dirty)
    return;
  const tkp_page_t *f = (const tkp_page_t *)TKP_ADDR;
  if (tkp_valid(f))
    memcpy(&tkp, f, sizeof tkp);
  else
    memset(&tkp, 0, sizeof tkp);          // empty, erased or foreign page: no profiles
  for (int k = 0; k < TKP_COUNT; k++)
    tkp.p[k].name[TKP_NAME_LEN - 1] = 0;
}

static bool tkp_save(void)
{
  tkp.magic = TKP_MAGIC;
  tkp.version = 1;
  tkp.size = sizeof tkp;
  tkp.checksum = checksum(&tkp, offsetof(tkp_page_t, checksum));
  const uint16_t *src = (const uint16_t *)&tkp;
  flash_unlock();
  flash_erase_page(TKP_ADDR);             // the one page, a constant address
  for (uint32_t i = 0; i < sizeof tkp / 2; i++)
    flash_program_half_word(TKP_ADDR + 2 * i, src[i]);
  const bool ok = memcmp((const void *)TKP_ADDR, &tkp, sizeof tkp) == 0;   // read back
  if (ok)
    tkp_dirty = false;
  return ok;
}

// Name of the profile behind the present EXT GAIN, or NULL. Any other EXT GAIN (typed, LEVEL menu,
// USB) clears it for good: the name is only shown while the gain is the one the profile set.
static const char *tkp_identity(void)
{
  if (tkp_active >= 0 && setting.external_gain != tkp_active_gain)
    tkp_active = -1;
  return tkp_active >= 0 ? tkp.p[tkp_active].name : NULL;
}

// ---- Distortion check -----------------------------------------------------------------------
// A strong input makes harmonics in the analyzer itself. Those depend on the level at its mixer,
// harmonics of the transmitter do not: with 10 dB more input attenuation an analyzer-made 2nd
// harmonic drops about 10 dB relative to the fundamental (a 3rd about 20 dB), a harmonic present
// at the input keeps its dBc value. The check measures every harmonic with the attenuation in use
// (baseline) and with up to 10 dB more (test), and compares. It never lowers the attenuation.
// A stable value is consistent with a harmonic at the input, it does not prove it (the attenuator,
// cables or an amplifier can make harmonics too); a drop is suspected analyzer distortion.

#define DC_STEP_X2        20              // half dB: the 10 dB step
#define DC_MIN_STEP_X2    12              // half dB: no check with less than 6 dB of range left
#define DC_MAX_X2         63              // half dB: 31.5 dB, the attenuator's maximum
#define DC_SWEEPS         3               // sweeps averaged in each phase
#define DC_STABLE_DB      1.5f            // |change| up to this: stable
#define DC_SUSPECT_PART   0.3f            // change of -0.3 x step or more: suspected distortion

enum { DC_OFF, DC_BASE, DC_TEST, DC_DONE };          // phases
enum { DC_NONE, DC_INCONCLUSIVE, DC_STABLE, DC_SUSPECT };   // result of a harmonic

static struct {
  uint8_t phase;                          // DC_OFF .. DC_DONE
  uint8_t count;                          // valid sweeps in this phase, the settling ones included
  uint8_t ok;                             // bit k: H(k+2) clearly measured in every sweep so far
  bool    saved_auto;                     // attenuation state at the start, restored at the end
  uint8_t saved_step;
  int16_t saved_x2;
  int16_t set_x2;                         // the attenuation the check set: anything else was set
                                          // elsewhere (a USB command) and is not overridden
  uint8_t step_x2;                        // the step used, half dB
  bool    restored;                       // the saved attenuation was put back
  const char *note;                       // why the check ended without a full result
  float   fund_sum[2], fund_min[2], fund_max[2];    // fundamental at the input, per phase
  float   sum[2][HC_HARMONICS];           // sums of the dBc values, per phase
  uint8_t result[HC_HARMONICS];
} dc;

static bool dc_running(void)
{
  return dc.phase == DC_BASE || dc.phase == DC_TEST;
}

// Put the attenuation back as it was at the start, through upstream's set_attenuation(): that
// sets attenuate_x2 and marks the settings dirty, so the first point of the next sweep writes the
// attenuator (PE4302) and recalculates the level correction (sweep setup in sa_core.c). Then the
// auto/manual flag and the step switch are put back as they were. If the attenuation is no longer
// what the check set, someone changed it (a USB command): leave their setting alone.
static void dc_restore(void)
{
  if (!dc_running())
    return;
  dc.restored = false;
  if (setting.mode == M_LOW && !setting.auto_attenuation && setting.attenuate_x2 == dc.set_x2) {
    dc.restored = true;
    set_attenuation(dc.saved_x2 / 2.0f);
    setting.atten_step = dc.saved_step;
    setting.auto_attenuation = dc.saved_auto;   // auto continues from the saved value
  }
}

// End a running check: restore, then show why (note) or go back to live results (note NULL).
static void dc_stop(const char *note)
{
  if (!dc_running())
    return;
  dc_restore();
  if (note) {
    for (int k = 0; k < HC_HARMONICS; k++)
      dc.result[k] = dc.result[k] == DC_NONE ? DC_NONE : DC_INCONCLUSIVE;
    dc.note = note;
    dc.phase = DC_DONE;
  } else {
    dc.phase = DC_OFF;
  }
}

static const menuitem_t menu_toolkit_harm[];
static const menuitem_t menu_tkp_pick[];

// The results page is drawn by this code instead of the spectrum: isFullScreenMode() (ui.c) asks
// this, so draw_all() and the sweep progress bar leave the screen alone. It is shown while the
// Harmonic Check side menu is open; with the menu closed the normal spectrum shows.
static bool tk_tool_menu(void)            // a side menu of the running tool is the open menu
{
  const menuitem_t *m = menu_stack[menu_current_level];
  return hc.state != HC_OFF
      && (rx.on ? m == menu_toolkit_rx || m == menu_rx_mark
                : m == (sh.on ? menu_toolkit_hunt : menu_toolkit_harm));
}

static bool toolkit_full_screen(void)
{
  return ui_mode == UI_MENU && tk_tool_menu();
}

// A Toolkit screen is shown: a tool's page, a form (home, bands, calculator, profiles), or a keypad
// or message box opened from one. The Toolkit home is always level 1 of the menu stack
// (toolkit_goto()), so the forms and keypads of the classic menus are not meant here, nor is the
// spectrum of Band Scan and SPECTRUM (menu closed, or a side menu that is not a tool's).
static bool toolkit_themed(void)
{
  return (ui_mode == UI_MENU || ui_mode == UI_KEYPAD)
      && menu_current_level >= 1 && menu_stack[1] == menu_toolkit
      && (current_menu_is_form() || tk_tool_menu());
}

// The Toolkit's look: the same colour numbers as upstream, other colours. Every text, fill and
// button gets its colours from ili9341_set_foreground() and ili9341_set_background() (ili9341.c),
// which ask this function. So while a Toolkit screen is shown, upstream's own code draws the menus,
// keypads and message boxes in these colours too; the classic interface and the spectrum keep
// config.lcd_palette, which is never changed (a user can edit and save it). A colour not listed
// here is 0 in the table and comes from config. Amber and red are for warnings only.
static const uint16_t tk_palette[] = {
  [LCD_BG_COLOR]          = RGB565( 24,  28,  32),   // charcoal
  [LCD_FG_COLOR]          = RGB565(232, 236, 232),   // readings: off-white
  [LCD_DARK_GREY]         = RGB565(144, 160, 168),   // labels, notes, buttons not available
  [LCD_GRID_COLOR]        = RGB565( 48,  60,  72),   // empty bar, lines
  [LCD_M_NOISE]           = RGB565( 56, 164, 176),   // level bar: teal
  [LCD_BRIGHT_COLOR_BLUE] = RGB565( 24,  72,  88),   // header
  [LCD_MENU_COLOR]        = RGB565( 40,  52,  64),   // buttons: slate
  [LCD_MENU_ACTIVE_COLOR] = RGB565( 32, 104, 120),   // the selected one
  [LCD_MENU_TEXT_COLOR]   = RGB565(232, 236, 232),
  [LCD_RISE_EDGE_COLOR]   = RGB565( 24,  28,  32),   // button edges as the background: flat
  [LCD_FALLEN_EDGE_COLOR] = RGB565( 24,  28,  32),   // tiles with a gap between them
  [LCD_TRACE_1_COLOR]     = RGB565(255, 184,  48),   // warning: amber
  [LCD_LOW_BAT_COLOR]     = RGB565(255,  92,  80),   // serious warning: red
  [LCD_TRACE_2_COLOR]     = RGB565(112, 208, 216),   // calculated results, not saved yet: light teal
  [LCD_INPUT_BG_COLOR]    = RGB565( 48,  60,  72),   // the input line of a keypad
  [LCD_INPUT_TEXT_COLOR]  = RGB565(232, 236, 232),
};

uint16_t toolkit_color(uint16_t idx)
{
  if (idx < sizeof tk_palette / sizeof tk_palette[0] && tk_palette[idx] && toolkit_themed())
    return tk_palette[idx];
  return config.lcd_palette[idx];
}

// After a setup that only re-centres the sweep the page shows the same things: no full redraw,
// which would clear it (flicker). reset_settings() asks for one (REDRAW_AREA); the spectrum, if it
// is shown instead of the page, still gets it. A full redraw already due (hc.full: a keypad just
// closed, a new screen) stays due.
static void hc_quiet(void)
{
  if (toolkit_full_screen())
    redraw_request &= ~REDRAW_AREA;
}

static void hc_set_state(uint8_t state)
{
  if (state != hc.state)                  // another screen: draw all of it, once
    hc.full = hc.menu_dirty = true;
  hc.state = state;
  hc.sweeps = 0;                          // sweeps counted from here
}

// Level at the tinySA input connector. The displayed levels have EXTERNAL GAIN taken out
// (display = input - external gain, so a 40 dB attenuator, EXT GAIN -40, shows the source level).
// All levels are kept as input levels: changing EXT GAIN can then never mix two corrections.
static float hc_input_level(float displayed)
{
  return displayed + setting.external_gain;
}

// Noise floor of the sweep points from..to: their median, found by bisection on the level, so no
// buffer is needed (the points of a band are not sorted, and the sweep thread has little stack).
// A narrow carrier covers only a few points of a band, so it does not move the median.
static float hc_floor(int from, int to)
{
  const float *v = measured[TRACE_ACTUAL];
  float lo = v[from], hi = v[from];
  for (int i = from; i <= to; i++) {
    if (v[i] < lo) lo = v[i];
    if (v[i] > hi) hi = v[i];
  }
  const int n = to - from + 1;
  for (int k = 0; k < 12; k++) {          // 12 halvings: (hi-lo)/4096, far below 0.1 dB
    float mid = (lo + hi) * 0.5f;
    int below = 0;
    for (int i = from; i <= to; i++)
      if (v[i] < mid) below++;
    if (2 * below < n) lo = mid; else hi = mid;
  }
  return (lo + hi) * 0.5f;
}

static int hc_peak_index(void)
{
  const float *v = measured[TRACE_ACTUAL];
  int best = 0;
  for (int i = 1; i < sweep_points; i++)
    if (v[i] > v[best]) best = i;
  return best;
}

// Known starting point for every step, as PRESET > LOAD DEFAULTS (see toolkit_band_scan()).
// EXTERNAL GAIN is not touched here: it is cleared on entry and set with the EXT GAIN button.
static void hc_defaults(void)
{
  dc_stop(NULL);                          // a running distortion check gives its attenuation back
  dc.phase = DC_OFF;
  reset_settings(M_LOW);
  set_refer_output(-1);
  sweep_mode |= SWEEP_ENABLE;             // a HOLD ends with any new step
}

// Peak detector, reusable (Signal Hunt): the peaks of measured[TRACE_ACTUAL] between the points
// from..to, skipping ex_lo..ex_hi, at least min_level high, strongest first, at most max of them.
// Same rule as upstream's add_to_peak_finding() (sa_core.c): a peak counts once the trace has
// risen SP_PROMINENCE above the last minimum and fallen SP_PROMINENCE below the peak again. A rise
// at the end of the range or at the edge of the skipped points is not a peak (it may be a slope).
static int tk_peaks(int from, int to, int ex_lo, int ex_hi, float min_level, uint16_t *idx, int max)
{
  const float *v = measured[TRACE_ACTUAL];
  int n = 0, pk = 0;
  bool up = false;
  float lo = 1e9f;
  for (int i = from; i <= to; i++) {
    if (i >= ex_lo && i <= ex_hi) {       // skipped: start over after it
      up = false;
      lo = 1e9f;
      continue;
    }
    if (!up) {
      if (v[i] < lo) lo = v[i];
      else if (v[i] > lo + SP_PROMINENCE) { up = true; pk = i; }
    } else if (v[i] > v[pk]) {
      pk = i;
    } else if (v[i] < v[pk] - SP_PROMINENCE) {   // fallen again: pk is a peak
      if (v[pk] >= min_level) {
        int j = n < max ? n++ : max;      // insert sorted, the weakest drops out when full
        while (j > 0 && v[idx[j - 1]] < v[pk]) {
          if (j < max) idx[j] = idx[j - 1];
          j--;
        }
        if (j < max) idx[j] = pk;
      }
      up = false;
      lo = v[i];
    }
  }
  return n;
}

static void hc_measure(freq_t f0);

// Carrier lock (Spectral Purity, Signal Hunt NARROW): the strongest point near the last measured
// frequency hc.f_meas, within +/-10 % of the points until acquired, then +/-3 points (at least
// 1 RBW). -1: that frequency is outside the sweep.
static int tk_track(freq_t start, freq_t stop, bool acquired)
{
  const float *v = measured[TRACE_ACTUAL];
  const int last = sweep_points - 1;
  const freq_t span = stop - start;
  const int rbw_pts = (int)(actual_rbw_x10 * 100.0f * last / span + 0.999f);
  const int c = (int)((hc.f_meas - start) * last / span);
  const int tol = acquired ? (rbw_pts > 3 ? rbw_pts : 3) : sweep_points / 10;
  int ic = c;
  for (int i = c - tol; i <= c + tol; i++)
    if (i >= 0 && i <= last && (ic < 0 || ic > last || v[i] > v[ic]))
      ic = i;
  return ic < 0 || ic > last ? -1 : ic;
}

static void hc_out_of_range(void)
{
  drawMessageBox("Frequency out of range",
                 config.ultra ? "1 MHz .. analyzer max" : "1 .. 800 MHz, more with ULTRA", 3000);
  hc.state = HC_OFF;                      // so that hc_set_state() draws the whole page again
  hc.msg = "Frequency out of range.";
  hc_set_state(HC_START);
}

// Set up the sweep around f0 (called by hc_measure() after its defaults and range check).
static void sp_setup(freq_t f0)
{
  const freq_t half = sp_half[sp.span];
  const freq_t start = f0 > HC_MIN_FUND + half ? f0 - half : HC_MIN_FUND;
  const freq_t stop = f0 + half < maxFreq ? f0 + half : maxFreq;
  set_sweep_frequency(ST_START, start);
  set_sweep_frequency(ST_STOP, stop);
  sp.start = get_sweep_frequency(ST_START);
  sp.stop = get_sweep_frequency(ST_STOP);
  sp.clamped = sp.stop - sp.start != 2 * half;
  set_average(TRACE_ACTUAL, AV_OFF);
  sp.acquired = false;
  sp.n = 0;
  pp_reset();
  hc.f0 = hc.f_meas = f0;
  hc.valid = false;
  hc_set_state(HC_MEASURE);
}

// After every complete sweep: find the carrier, exclude it and its skirts, then the peaks.
static void sp_analyze(void)
{
  const float *v = measured[TRACE_ACTUAL];
  const int last = sweep_points - 1;
  if (hc.sweeps < 255)
    hc.sweeps++;
  hc.dirty = true;
  hc.valid = false;
  sp.n = 0;
  if (hc.sweeps < 2)
    return;                               // the first sweep may have started before the setup
  const freq_t span = sp.stop - sp.start;
  const float step = (float)span / last;  // Hz between points
  int rbw_pts = (int)(actual_rbw_x10 * 100.0f / step + 0.999f);
  // Where the carrier should be: the measured frequency of the last valid sweep (or the given one)
  const int ic = tk_track(sp.start, sp.stop, sp.acquired);
  if (ic < 0)
    return;                               // the carrier would be outside the sweep
  const float floor = hc_floor(0, last);
  if (v[ic] < floor + HC_FUND_MIN_DB)
    return;                               // not found: no results (the page says so)
  markers[0].index = ic;
  interpolate_maximum(0);                 // upstream's peak interpolation, also for SPECTRUM
  hc.f_meas = markers[0].frequency;
  hc.in0 = hc_input_level(v[ic]);
  hc.valid = sp.acquired = true;
  // Keep the carrier near the centre: off by more than 1/10 of the span, set the sweep up again
  // around it (the lock stays: a new setup searches near this carrier only).
  const freq_t centre = (sp.start + sp.stop) / 2;
  const freq_t off = hc.f_meas > centre ? hc.f_meas - centre : centre - hc.f_meas;
  if (!sp.clamped && off * 10 > span) {
    hc_measure((hc.f_meas + 50) / 100 * 100);
    sp.acquired = true;
    hc_quiet();                           // no full redraw: nothing on the page moves
    return;
  }
  // Excluded: the carrier +/-5 RBW, then further out as long as the skirt still falls (a rise of
  // more than 1 dB ends it: a peak on the skirt) and is above the detection level, at most
  // 1/10 of the points per side. Where that limit was hit the page says so.
  const int zone = SP_EXCL_RBW * rbw_pts + 1, cap = sweep_points / SP_FOLLOW_PART;
  const float detect = floor + HC_DETECT_DB;
  int lo = ic - zone, hi = ic + zone, k;
  sp.capped = false;
  for (k = 0; k < cap && lo > 0 && v[lo - 1] <= v[lo] + 1.0f && v[lo] > detect; k++) lo--;
  if (k == cap) sp.capped = true;
  for (k = 0; k < cap && hi < last && v[hi + 1] <= v[hi] + 1.0f && v[hi] > detect; k++) hi++;
  if (k == cap) sp.capped = true;
  sp.ex_lo = lo < 0 ? 0 : lo;
  sp.ex_hi = hi > last ? last : hi;
  sp.n = tk_peaks(0, last, sp.ex_lo, sp.ex_hi, detect, sp.idx, SP_PEAKS);
  for (k = 0; k < sp.n; k++)
    sp.level[k] = hc_input_level(v[sp.idx[k]]);
  pp_update(sp.idx, sp.n);
}

// Signal Hunt: common end of every setup.
static void sh_start(void)
{
  set_average(TRACE_ACTUAL, AV_OFF);
  sh.start = get_sweep_frequency(ST_START);
  sh.stop = get_sweep_frequency(ST_STOP);
  sh.peak_ok = sh.snap = false;
  sh.note = NULL;
  pp_reset();
  hc.valid = false;
  hc_set_state(HC_MEASURE);
}

// NARROW around f (called by hc_measure() after its defaults and range check).
static void sh_narrow(freq_t f)
{
  if (sh.zero) {
    set_sweep_frequency(ST_CENTER, f);
    set_sweep_frequency(ST_SPAN, 0);
    set_RBW(SH_ZERO_RBW);
  } else {
    set_sweep_frequency(ST_START, f > HC_MIN_FUND + SH_SPAN / 2 ? f - SH_SPAN / 2 : HC_MIN_FUND);
    set_sweep_frequency(ST_STOP, f + SH_SPAN / 2);
  }
  set_sweep_points(SH_POINTS);
  hc.f0 = hc.f_meas = f;
  sh.hits = 0;
  sh_start();
}

// BROAD over start..stop (a band, or a custom range).
static void sh_broad(freq_t start, freq_t stop, const char *name)
{
  hc_defaults();                          // also updates maxFreq (ULTRA on or off)
  if (start < HC_MIN_FUND || start >= stop || stop > maxFreq) {
    hc_out_of_range();
    return;
  }
  set_sweep_frequency(ST_START, start);
  set_sweep_frequency(ST_STOP, stop);
  sh.bstart = start;
  sh.bstop = stop;
  sh.name = name;
  sh_start();
}

static void sh_restart(void)              // after MODE or SPAN: set the mode up again
{
  if (sh.broad)
    sh_broad(sh.bstart, sh.bstop, sh.name);
  else if (hc.f0 >= HC_MIN_FUND)
    hc_measure(hc.f0);
  else {
    hc_defaults();
    hc.msg = NULL;
    hc_set_state(HC_START);
  }
}

// After every complete sweep.
static void sh_analyze(void)
{
  const float *v = measured[TRACE_ACTUAL];
  const int last = sweep_points - 1;
  if (hc.sweeps < 255)
    hc.sweeps++;
  hc.dirty = true;
  hc.valid = false;
  if (hc.sweeps < 2)
    return;                               // the first sweep may have started before the setup
  // Peak comparisons only hold with the same settings (actual_rbw_x10 is known after a sweep).
  const char *why = setting.external_gain != sh.gain ? "EXT GAIN"
                  : actual_rbw_x10 != sh.rbw_x10 ? "RBW"
                  : setting.attenuate_x2 != sh.att_x2 || setting.extra_lna != sh.lna ? "attenuation" : NULL;
  if (!sh.snap || why) {
    if (sh.snap) {
      sh.peak_ok = false;
      sh.note = why;
    }
    sh.gain = setting.external_gain;
    sh.rbw_x10 = actual_rbw_x10;
    sh.att_x2 = setting.attenuate_x2;
    sh.lna = setting.extra_lna;
    sh.snap = true;
  }
  sh.max = hc_input_level(v[hc_peak_index()]);
  const float floor = hc_floor(0, last);
  if (sh.broad) {
    // dBm in the RBW -> dBm/Hz: as upstream's noise marker (plot.c): - 10 log10(RBW in Hz)
    // + the filter's noise correction. logf() * 10/ln(10) = 10 log10().
    sh.level = hc_input_level(floor) - logf(actual_rbw_x10 * 100.0f) * 4.3429448f
             + SI4463_noise_correction_x10 / 10.0f;
    hc.valid = true;
    uint16_t idx[PP_MAX];
    sh.n = tk_peaks(0, last, last + 1, last + 1, floor + HC_DETECT_DB, idx, PP_MAX);
    pp_update(idx, sh.n);
    sh.recur = 0;
    for (int k = sh.n - 1; k >= 0; k--)   // strongest first in idx: the last one found is the best
      if (pp_count(idx[k]) >= PP_RECUR) {
        sh.recur++;
        sh.best = idx[k];
      }
  } else if (sh.zero) {
    sh.level = sh.max;                    // the strongest of the time samples
    hc.valid = true;
  } else {
    // Detected: the strongest point near the reference hc.f_meas (the frequency given, then the
    // last confirmed one), 6 dB above the floor; +/-10 % of the points while searching, +/-3
    // points once confirmed (tk_track, the lock of Spectral Purity). A detection counts only
    // after SH_CONFIRM of them in a row, each within 3 points of the one before: noise peaks
    // jump around, a signal stays. Only a confirmed signal moves the reference, so when the
    // signal goes, the search stays where it was and finds it there when it comes back.
    const int ic = tk_track(sh.start, sh.stop, sh.hits >= SH_CONFIRM);
    sh.floor = hc_input_level(floor);
    if (ic < 0 || v[ic] < floor + HC_DETECT_DB) {
      sh.hits = 0;
      return;                             // not detected: no level (the page says so)
    }
    markers[0].index = ic;
    interpolate_maximum(0);               // upstream's peak interpolation, also for SPECTRUM
    const freq_t f = markers[0].frequency, near = 3 * (sh.stop - sh.start) / last;
    if (sh.hits && (f > sh.cand ? f - sh.cand : sh.cand - f) > near)
      sh.hits = 0;                        // somewhere else: start counting again
    sh.cand = f;
    if (sh.hits < SH_CONFIRM)
      sh.hits++;
    if (sh.hits < SH_CONFIRM)
      return;                             // not confirmed yet: no level, no tone
    hc.f_meas = f;
    hc.f0 = (f + 50) / 100 * 100;         // MODE and SPAN set up around it again
    sh.level = hc_input_level(v[ic]);
    hc.valid = true;
    const freq_t centre = (sh.start + sh.stop) / 2;
    if ((f > centre ? f - centre : centre - f) * 4 > sh.stop - sh.start) {
      hc_measure(hc.f0);                  // drifted more than 50 kHz: centre it again,
      sh.hits = SH_CONFIRM;               // still confirmed,
      sh.note = "range";
      hc_quiet();                         // and no full redraw: nothing on the page moves
      return;
    }
  }
  if (!sh.peak_ok || sh.level > sh.peak) {
    sh.peak = sh.level;
    sh.peak_ok = true;
  }
}

static int sh_bar_x(float level)          // pixels from the left end of the bar
{
  int x = (int)((level - (sh.broad ? -170.0f : -120.0f)) * (SH_BAR_W / SH_BAR_DB));
  return x < 0 ? 0 : x > SH_BAR_W ? SH_BAR_W : x;
}

// The tone follows the bar: 300 Hz at its left end, up in 90 Hz steps (one per 13 pixels, about
// 3.4 dB) to 2910 Hz; silent without a valid reading or on HOLD. sweep() keeps the audio output
// in PWM mode while toolkit_tone is set (sa_core.c), and back in its own mode once it is cleared.
static void sh_tone(void)
{
  int f = 0;
  if (toolkit_tone && sh.on && hc.state == HC_MEASURE && hc.valid && !is_paused())
    f = 300 + sh_bar_x(sh.level) / 13 * 90;
  if (f != sh_pitch) {
    if (f)
      pwm_start(f);
    else
      pwm_stop();
    sh_pitch = f;
  }
}

// BAND in BROAD: the band menus call this; not hunting, they run Band Scan.
static bool sh_pick_band(int band)
{
  if (!sh.on)
    return false;
  const toolkit_band_t *b = &toolkit_bands[band];
  sh_broad(b->start_khz * (freq_t)1000, b->stop_khz * (freq_t)1000, b->name);
  toolkit_goto(2, menu_toolkit_hunt);
  return true;
}

// AUTO FIND, step 1: a wide sweep; hc_sweep_done() takes its strongest signal.
static void hc_find(void)
{
  hc_defaults();
  freq_t stop = config.ultra ? HC_FIND_ULTRA : NORMAL_MAX_FREQ;
  if (stop > maxFreq)
    stop = maxFreq;
  set_sweep_frequency(ST_START, HC_FIND_START);
  set_sweep_frequency(ST_STOP, stop);
  hc.msg = NULL;
  hc_set_state(HC_FIND_WIDE);
}

// Set up the harmonic measurement for fundamental f0, as upstream's MEASURE > HARMONIC does with
// a span of 200 kHz (ui.c, menu_measure_acb(), case M_IMD), then check every sweep.
static void hc_measure(freq_t f0)
{
  hc_defaults();                          // also updates maxFreq (ULTRA on or off)
  if (f0 < HC_MIN_FUND || f0 + HC_HALF_SPAN > maxFreq) {
    hc_out_of_range();
    return;
  }
  tk_mem[sh.on ? 2 : sp.on] = (uint32_t)(f0 / 100);   // typed, confirmed or tracked: this page's frequency
  if (sh.on) {
    sh_narrow(f0);
    return;
  }
  if (sp.on) {
    sp_setup(f0);
    return;
  }
  const freq_t lo_harmonic_from = config.harmonic_start ? config.harmonic_start : ULTRA_MAX_FREQ;
  for (int n = 1; n <= HC_HARMONICS + 1; n++) {
    band_t *b = &setting.bands[n - 1];
    const freq_t f = f0 * n;
    b->start = f - HC_HALF_SPAN;
    b->end = f + HC_HALF_SPAN;
    b->enabled = (b->end <= maxFreq);     // out of range: no band, the row says so
    b->name[0] = 0;
    if (n >= 2) {
      hc.h[n - 2].status = b->enabled ? HC_NOT_DETECTED : HC_OUT_OF_RANGE;
      hc.h[n - 2].lo_harmonic = config.ultra && f > lo_harmonic_from;
    }
  }
  setting.multi_band = true;
  setting.multi_trace = false;
  update_bands();                         // shares the sweep points over the enabled bands
  for (int i = 1; i < MARKERS_MAX; i++) { // delta markers relative to marker 0, as upstream
    markers[i].mtype = M_DELTA;
    markers[i].ref = 0;
    markers[i].trace = TRACE_ACTUAL;
    markers[i].enabled = M_DISABLED;      // upstream enables those it finds
  }
  set_average(TRACE_ACTUAL, AV_OFF);
  set_measurement(M_IMD);
  hc.f0 = hc.f_meas = f0;
  hc.valid = false;
  hc_set_state(HC_MEASURE);
}

// Compare the two phases, after the attenuation is restored.
static void dc_finish(void)
{
  const float step = dc.step_x2 / 2.0f;
  dc_restore();
  dc.phase = DC_DONE;
  dc.note = NULL;
  float mean[2];
  bool fund_ok = true;
  for (int p = 0; p < 2; p++) {
    mean[p] = dc.fund_sum[p] / DC_SWEEPS;
    if (dc.fund_max[p] - dc.fund_min[p] > DC_STABLE_DB)
      fund_ok = false;                    // the fundamental moved within a phase
  }
  if (mean[1] - mean[0] > DC_STABLE_DB || mean[0] - mean[1] > DC_STABLE_DB)
    fund_ok = false;                      // the corrected fundamental changed with the step
  if (!fund_ok)
    dc.note = "Fundamental not stable: inconclusive.";
  for (int k = 0; k < HC_HARMONICS; k++) {
    if (dc.result[k] == DC_NONE)
      continue;                           // out of range
    const float d = (dc.sum[1][k] - dc.sum[0][k]) / DC_SWEEPS;
    dc.sum[1][k] = d;                     // kept for the display: the change in dB
    if (!fund_ok || !(dc.ok & (1 << k)))
      dc.result[k] = DC_INCONCLUSIVE;     // not clearly measured in every sweep of both phases
    else if (d <= DC_STABLE_DB && d >= -DC_STABLE_DB)
      dc.result[k] = DC_STABLE;
    else if (d <= -DC_SUSPECT_PART * step)
      dc.result[k] = DC_SUSPECT;
    else
      dc.result[k] = DC_INCONCLUSIVE;
  }
}

// One valid sweep of a running check: skip the settling sweeps, then add up DC_SWEEPS sweeps.
static void dc_collect(void)
{
  const int p = dc.phase == DC_BASE ? 0 : 1;
  const int settle = p == 0 ? 1 : 2;      // after the step: 2, the first may have started before
  if (++dc.count <= settle)
    return;
  for (int k = 0; k < HC_HARMONICS; k++) {
    if (hc.h[k].status != HC_MEASURED)
      dc.ok &= ~(1 << k);
    else
      dc.sum[p][k] += hc.h[k].level - hc.in0;
  }
  dc.fund_sum[p] += hc.in0;
  if (hc.in0 < dc.fund_min[p]) dc.fund_min[p] = hc.in0;
  if (hc.in0 > dc.fund_max[p]) dc.fund_max[p] = hc.in0;
  if (dc.count < settle + DC_SWEEPS)
    return;
  if (p == 0) {                           // baseline done: the step
    set_attenuation((dc.set_x2 + dc.step_x2) / 2.0f);
    dc.set_x2 = setting.attenuate_x2;
    dc.phase = DC_TEST;
    dc.count = 0;
    hc.full = true;
  } else {
    dc_finish();
    hc.full = hc.menu_dirty = true;
  }
}

// DIST CHECK pressed: check the conditions, save the attenuation state, fix the attenuation.
static void dc_start(void)
{
  if (hc.state != HC_MEASURE || !hc.valid) {
    drawMessageBox("Distortion check", "Needs a valid measurement", 2000);
    hc.full = true;
    return;
  }
  if (setting.extra_lna || setting.atten_step) {
    drawMessageBox("Distortion check", "Not with LNA or step attenuator", 2000);
    hc.full = true;
    return;
  }
  int step = DC_MAX_X2 - setting.attenuate_x2;
  if (step > DC_STEP_X2)
    step = DC_STEP_X2;
  if (step < DC_MIN_STEP_X2) {
    drawMessageBox("Not enough attenuator range", "Add external attenuation", 3000);
    hc.full = true;
    return;
  }
  dc.saved_auto = setting.auto_attenuation;
  dc.saved_step = setting.atten_step;
  dc.saved_x2 = setting.attenuate_x2;
  set_attenuation(setting.attenuate_x2 / 2.0f);   // manual, same value: auto cannot change it now
  dc.set_x2 = setting.attenuate_x2;
  dc.step_x2 = step;
  dc.count = 0;
  dc.ok = 0xFF;
  dc.note = NULL;
  for (int p = 0; p < 2; p++) {
    dc.fund_sum[p] = 0;
    dc.fund_min[p] = 1000;
    dc.fund_max[p] = -1000;
    for (int k = 0; k < HC_HARMONICS; k++)
      dc.sum[p][k] = 0;
  }
  for (int k = 0; k < HC_HARMONICS; k++)
    dc.result[k] = hc.h[k].status == HC_OUT_OF_RANGE ? DC_NONE : DC_INCONCLUSIVE;
  sweep_mode |= SWEEP_ENABLE;             // no HOLD during the check
  dc.phase = DC_BASE;
  hc.full = hc.menu_dirty = true;
}

// Called after every complete sweep of a measurement: check the fundamental, then each harmonic.
static void hc_analyze(void)
{
  const float *v = measured[TRACE_ACTUAL];
  const band_t *b0 = &setting.bands[0];
  const int i0 = markers[0].index;
  if (dc.phase == DC_DONE)
    return;                               // the check result stays on the page until LIVE
  if (hc.sweeps < 255)
    hc.sweeps++;
  hc.dirty = true;
  // The first sweep after the setup is not used: auto attenuation may still change after it.
  // The fundamental must be in its own band (marker 0 follows the strongest signal anywhere)
  // and well above that band's floor, else there is nothing to relate the harmonics to.
  // Upstream only searches the harmonics when marker 0 is past point 10 (sa_core.c), else the
  // harmonic markers are left from an earlier sweep: such a sweep is not valid either.
  hc.valid = hc.sweeps >= 2
          && i0 > 10 && i0 >= b0->start_index && i0 <= b0->stop_index
          && v[i0] >= hc_floor(b0->start_index, b0->stop_index) + HC_FUND_MIN_DB;
  if (!hc.valid) {
    hc.seen = 0;                          // also the first sweep after a setup: a new average
    for (int i = 1; i < MARKERS_MAX; i++) // no stale harmonic markers on the spectrum either
      markers[i].enabled = M_DISABLED;
    if (dc_running() && hc.sweeps >= 2) {
      dc_stop("Fundamental lost during the check.");
      hc.full = hc.menu_dirty = true;     // the result screen, with LIVE instead of CANCEL
    }
    return;
  }
  hc.f_meas = markers[0].frequency;       // interpolated by upstream's peak tracking
  hc.in0 = hc_input_level(v[i0]);
  // The bands are centred on n*f0. A carrier off f0 (a typed frequency is rounded) puts harmonic
  // n n times as far off its band centre: H8 could fall outside its band and wrongly show as not
  // detected. Then set the bands up again around the carrier. With FM the strongest point jumps
  // up and down by the deviation from sweep to sweep, so one sweep decides nothing: the average
  // does, in which FM cancels out. The upstream search for the harmonics follows marker 0, so the
  // readings are good while the average is inside the limit. Outside it: "Measuring" until sure.
  if (!dc_running()) {                    // not during a check
    const int32_t d = (int32_t)(hc.f_meas - hc.f0);     // within the band: +/-100 kHz
    hc.drift = hc.seen ? hc.drift + (d - hc.drift) / HC_SETTLE : d;
    if (hc.seen < HC_SETTLE)
      hc.seen++;
    if (hc.drift > (int32_t)HC_MAX_DRIFT || hc.drift < -(int32_t)HC_MAX_DRIFT) {
      if (hc.seen == HC_SETTLE) {
        hc_measure((hc.f0 + hc.drift + 50) / 100 * 100);
      } else {
        hc.valid = false;
        hc.sweeps = 1;
      }
      return;
    }
  }
  for (int k = 0; k < HC_HARMONICS; k++) {
    const band_t *b = &setting.bands[k + 1];
    hc_harmonic_t *h = &hc.h[k];
    marker_t *m = &markers[k + 1];
    if (!b->enabled) {                    // upstream searched at index 0 for it: hide that
      m->enabled = M_DISABLED;
      continue;
    }
    h->floor = hc_input_level(hc_floor(b->start_index, b->stop_index));
    const bool found = m->enabled && m->index >= b->start_index && m->index <= b->stop_index;
    h->level = found ? hc_input_level(v[m->index]) : h->floor;
    if (found && h->level >= h->floor + HC_APPROX_DB)
      h->status = HC_MEASURED;
    else if (found && h->level >= h->floor + HC_DETECT_DB)
      h->status = HC_APPROX;
    else
      h->status = HC_NOT_DETECTED;
  }
  if (dc_running())
    dc_collect();
}

static void hc_sweep_done(void)
{
  if (hc.state != HC_FIND_WIDE && hc.state != HC_FIND_ZOOM && hc.state != HC_MEASURE)
    return;                               // nothing to do with the sweep
  // A running check: attenuation changed elsewhere (a USB command)? Then stop without restoring,
  // so that new setting stays.
  if (dc_running() && (setting.auto_attenuation || setting.attenuate_x2 != dc.set_x2)) {
    dc_stop("Attenuation changed elsewhere: check cancelled.");
    hc.full = hc.menu_dirty = true;
  }
  // Settings changed elsewhere (a USB command, ...): the results would not mean anything.
  const freq_t start = sh.on ? sh.start : sp.start, stop = sh.on ? sh.stop : sp.stop;
  if (setting.mode != M_LOW || (hc.state == HC_MEASURE && (sp.on || sh.on
        ? setting.measurement != M_OFF || setting.multi_band
          || get_sweep_frequency(ST_START) != start || get_sweep_frequency(ST_STOP) != stop
        : setting.measurement != M_IMD || !setting.multi_band))) {
    dc_stop(NULL);                        // restores only an attenuation that is still the check's
    dc.phase = DC_OFF;
    hc.msg = "Settings were changed elsewhere.";
    hc_set_state(HC_START);
    return;
  }
  switch (hc.state) {
  case HC_FIND_WIDE:
  case HC_FIND_ZOOM: {
    if (++hc.sweeps < 2)
      break;                              // the first sweep may have started before the change
    const int i = hc_peak_index();
    if (hc_input_level(measured[TRACE_ACTUAL][i]) < HC_FIND_MIN_DBM) {
      hc.msg = "No signal above -60 dBm found.";
      hc_set_state(HC_START);
      break;
    }
    if (hc.state == HC_FIND_WIDE) {       // step 2: sweep again, +/-2 MHz around the peak
      const freq_t f = getFrequency(i);
      set_sweep_frequency(ST_START, f > HC_ZOOM_HALF + HC_MIN_FUND ? f - HC_ZOOM_HALF : HC_MIN_FUND);
      set_sweep_frequency(ST_STOP, f + HC_ZOOM_HALF);
      hc_set_state(HC_FIND_ZOOM);
    } else {                              // found: the user confirms it before measuring
      markers[0].index = i;
      interpolate_maximum(0);             // upstream's peak interpolation between points
      hc.f0 = (markers[0].frequency + 50) / 100 * 100;   // to 100 Hz
      hc.in0 = hc_input_level(measured[TRACE_ACTUAL][i]);
      hc_set_state(HC_CONFIRM);
    }
    break;
  }
  case HC_MEASURE:
    if (sh.on)
      sh_analyze();
    else if (sp.on)
      sp_analyze();
    else
      hc_analyze();
    break;
  }
}

// ---- Results page ----------------------------------------------------------------------------
// 400 x 320 pixels left of the side menu. Fonts: 10x14 (as the form menus), 7x11 bold (footer),
// and the 16x22 keypad digits with smooth edges for the main reading (sh_number()).

#define HC_W          (LCD_WIDTH - MENU_BUTTON_WIDTH)
#define HC_HEADER_H   24
#define HC_BIG_Y      28
#define HC_LINE_A_Y   62
#define HC_LINE_B_Y   80
#define HC_TABLE_Y    100
#define HC_ROW_Y      118
#define HC_ROW_H      21
#define HC_FOOT_Y     268
#define HC_FOOT_H     17
#define HC_RULE_Y     (HC_FOOT_Y - 3)     // line above the footer
#define HC_COL_FREQ   40
#define HC_COL_LEVEL  184
#define HC_BAR_X      296
#define HC_BAR_W      96
// Receiver Test page (its big level is where Signal Hunt has it)
#define RX_UV_Y       104
#define RX_OUT_Y      124
#define RX_RANGE_Y    140
#define RX_HEAD_Y     160
#define RX_ROW_Y      176
#define RX_ROW_H      22
#define RX_COL_LEVEL  136
#define RX_COL_UV     250
#define RX_COL_HOW    352
// Spectral Purity columns
#define SP_COL_FREQ   30
#define SP_COL_OFFSET 150
#define SP_COL_LEVEL  285
#define SP_COL_SEEN   352

static void hc_fill(int y, int h)
{
  ili9341_set_background(LCD_BG_COLOR);
  ili9341_fill(0, y, HC_W, h);
}

static void hc_rule(int y)                // a thin line between two parts of a page
{
  ili9341_set_background(LCD_GRID_COLOR);
  ili9341_fill(8, y, HC_W - 16, 1);
}

// Draw a text at x, then clear from its end to x_end (0: nothing). Values that change every sweep
// are drawn over the old text this way: clearing first and drawing then shows the place empty
// for a moment, which is the flicker. size 0: the small bold font, 1..3: the 10x14 font scaled.
// Returns where the text ends.
static int hc_put(int x, int y, uint16_t fg, const char *s, int size, int x_end)
{
  int h = size * wFONT_GET_HEIGHT;
  ili9341_set_foreground(fg);
  ili9341_set_background(LCD_BG_COLOR);
  if (size)
    x = ili9341_drawstring_size(s, x, y, size, HC_W);
  else {
    ili9341_drawstring_7x13(s, x, y);
    while (*s)
      x += bFONT_GET_WIDTH((uint8_t)*s++);
    h = bFONT_GET_HEIGHT;
  }
  if (x < x_end)
    ili9341_fill(x, y, x_end - x, h);
  return x;
}

// Short forms (fewer arguments at the many call sites, less flash)
static void hc_text(int x, int y, uint16_t fg, const char *s)
{
  hc_put(x, y, fg, s, 1, 0);
}

static void hc_small(int x, int y, uint16_t fg, const char *s)
{
  hc_put(x, y, fg, s, 0, 0);
}

static void hc_line(int y, uint16_t fg, const char *s, int size)   // a whole line from the left
{
  hc_put(8, y, fg, s, size, HC_W);
}

static void hc_foot(int k, uint16_t fg, const char *s)   // footer line k (0..2), small font
{
  hc_line(HC_FOOT_Y + k * HC_FOOT_H, fg, s, 0);
}

// "146.5200 MHz": freq_t is 64 bit, so print MHz and the fraction as two 32 bit numbers.
// The texts on this page are kept short enough for 400 pixels (checked with the font widths).
static void hc_format_freq(char *buf, int size, freq_t f, const char *unit)
{
  plot_printf(buf, size, "%u.%04u%s", (uint32_t)(f / 1000000), (uint32_t)((f % 1000000) / 100), unit);
}

// Width in pixels of a text in the 10x14 font (proportional: 7 to 14 pixels a character).
static int hc_width(const char *s)
{
  int w = 0;
  while (*s)
    w += wFONT_GET_WIDTH((uint8_t)*s++);
  return w;
}

// Halfway between two colours. pixel_t is RGB565 with its bytes swapped for the display, so swap
// them back first. a & b holds the bits both have, half of the others (a ^ b) is added; the mask
// 0xF7DE drops the lowest bit of each colour, or it would shift into the next colour.
static uint16_t tk_mix(uint16_t a, uint16_t b)
{
  a = __REV16(a);
  b = __REV16(b);
  return __REV16((uint16_t)((a & b) + (((a ^ b) & 0xF7DE) >> 1)));
}

// Row r of a digit, one bit a dot, the left dot in bit 15. Empty above and below the digit.
static uint32_t tk_digit_row(const uint8_t *d, int r, int skip)
{
  if (r < 0 || r >= NUM_FONT_GET_HEIGHT)
    return 0;
  return ((d[r * 2] << 8 | d[r * 2 + 1]) << skip) & 0xFFFF;
}

// A big reading in the 16x22 digits of upstream's keypads (0..9, period, minus), right-aligned to
// x_r so that its unit stays in place. The part from x0 to the number is cleared, the number is
// drawn over the old one. size 2 is 44 pixels high; 34 x 44 pixels fit in spi_buffer (2048).
//
// The font has no smooth edges, they are calculated. A dot is at a corner of the shape when exactly
// one of the dots above and below it differs from it, and exactly one of those left and right.
// 1. size 2: each dot becomes 2 x 2 dots, and at a corner the outer one of the four takes the
//    colour of its neighbours (the Scale2x method): steps of 1 pixel instead of 2.
// 2. Then the pixels that are still at a corner get 1/4 of the other colour (anti-aliasing).
// Rows are handled as bits, all dots of a row at once: x >> 1 holds every dot's left neighbour,
// x << 1 the right one, and XOR (^) shows where two rows differ.
static void sh_number(int x0, int x_r, int y, uint16_t fg, const char *s, int size)
{
  uint32_t dots[NUM_FONT_GET_HEIGHT * 2 + 2];   // the left dot in bit 31, an empty row at both ends
  uint16_t color[4];                            // background, at a corner; digit, at a corner
  int x = x_r;
  for (const char *p = s; *p; p++)
    x -= size * (*p == '.' ? 8 : NUM_FONT_GET_WIDTH + 1);
  if (x < x0)
    x = x0;
  ili9341_set_foreground(fg);
  ili9341_set_background(LCD_BG_COLOR);
  ili9341_fill(x0, y, x - x0, size * NUM_FONT_GET_HEIGHT);
  color[0] = background_color;
  color[2] = foreground_color;
  color[1] = tk_mix(tk_mix(color[0], color[2]), color[0]);
  color[3] = tk_mix(tk_mix(color[0], color[2]), color[2]);
  const int h = size * NUM_FONT_GET_HEIGHT;
  dots[0] = dots[h + 1] = 0;
  for (; *s; s++) {
    int c = *s - '0', w = NUM_FONT_GET_WIDTH + 1, skip = 0;
    if (*s == '-')
      c = KP_MINUS;
    else if (*s == '.') {                 // the period is 5 dots wide, in columns 6 to 10
      c = KP_PERIOD;
      w = 8;
      skip = 5;
    }
    const uint8_t *d = NUM_FONT_GET_DATA(c);
    for (int r = 0; r < h; r++) {
      uint32_t row;
      if (size == 1)
        row = tk_digit_row(d, r, skip) << 16;
      else {
        const int k = r / 2, side = r & 1 ? 1 : -1;     // the lower row of the two looks down
        const uint32_t dot = tk_digit_row(d, k, skip);
        const uint32_t left = dot ^ (dot >> 1), right = dot ^ (dot << 1);   // 1: differs
        const uint32_t corner = (dot ^ tk_digit_row(d, k + side, skip))
                             & ~(dot ^ tk_digit_row(d, k - side, skip)) & (left ^ right);
        const uint32_t l = dot ^ (corner & left), rt = dot ^ (corner & right);
        row = 0;
        for (int b = NUM_FONT_GET_WIDTH - 1; b >= 0; b--)
          row = row << 2 | (l >> b & 1) << 1 | (rt >> b & 1);
      }
      dots[r + 1] = row;
    }
    pixel_t *buf = spi_buffer;
    for (int r = 1; r <= h; r++) {
      uint32_t dot = dots[r];
      uint32_t corner = (dots[r - 1] ^ dots[r + 1]) & ((dot >> 1) ^ (dot << 1));
      for (int k = 0; k < w * size; k++) {
        *buf++ = color[(dot >> 31) << 1 | corner >> 31];
        dot <<= 1;
        corner <<= 1;
      }
    }
    ili9341_bulk(x, y, w * size, h);
    x += w * size;
  }
}

#define HC_FREQ_R     162                 // right end of the big frequency ("5400.0000" fits)

static void hc_draw_big_freq(freq_t f, uint16_t fg)
{
  char buf[16];
  hc_format_freq(buf, sizeof buf, f, "");
  sh_number(8, HC_FREQ_R, HC_BIG_Y + 4, fg, buf, 1);
  hc_text(HC_FREQ_R + 8, HC_BIG_Y + 12, fg, "MHz");
}

// Input level warnings, from the measured level of the fundamental at the input connector.
// Limits from the tinySA Ultra specification: +6 dBm absolute maximum (0 dB attenuation),
// 0 dBm suggested maximum, below -25 dBm for best measurements. The software only sees the
// level after the signal has reached the input, so it warns; it cannot protect anything.
static const char *hc_warning(float input, uint16_t *color)
{
  *color = LCD_LOW_BAT_COLOR;
  if (input >= 6.0f)   return "+6 dBm or more at the input: ABOVE ABSOLUTE MAXIMUM!";
  if (input >= 0.0f)   return "Above the 0 dBm suggested maximum: add attenuation!";
  if (input >= -10.0f) return "Near the 0 dBm suggested maximum: add attenuation.";
  *color = LCD_TRACE_1_COLOR;
  if (input >= -25.0f) return "Above -25 dBm: the analyzer may add own harmonics.";
  *color = LCD_DARK_GREY;                 // no warning: the caller's note in the colour of notes
  return NULL;
}

// "At the source: ..." with the attenuator correction, or the note that there is none.
static void hc_source_text(char *buf, int size, float input, const char *unit)
{
  const char *name = tkp_identity();
  if (setting.external_gain != 0.0f)
    plot_printf(buf, size, "At the source: %.1f %s  (%s %+.1f dB)",
                input - setting.external_gain, unit, name ? name : "EXT GAIN", setting.external_gain);
  else
    plot_printf(buf, size, "EXT GAIN 0 dB: no attenuator correction");
}

// Signal Hunt page: what is measured, the level in big digits, the bar with the peak mark, the
// difference from the peak, then details, the source level, settings and warnings.
#define SH_INFO_Y     32
#define SH_BIG_Y      54                  // 2 x 22 = 44 pixels high, also in Receiver Test
#define SH_BAR_Y      108
#define SH_BAR_H      16
#define SH_SCALE_Y    128
#define SH_PEAK_Y     158                 // 22 pixels high
#define SH_LINE_Y     210
#define SH_SRC_Y      232
#define SH_COL_MODE   288                 // tracking, searching ..., the band name
#define SH_COL_PEAK   270

#define SH_NUM_R      194                 // right end of the big level ("-170.0" fits)

// One piece [a, b) of the bar: the level colour left of w, the empty colour right of it.
static void sh_bar_part(int a, int b, int w)
{
  const int m = w < a ? a : w > b ? b : w;
  ili9341_set_background(LCD_M_NOISE);
  if (m > a)
    ili9341_fill(8 + a, SH_BAR_Y, m - a, SH_BAR_H);
  ili9341_set_background(LCD_GRID_COLOR);
  if (b > m)
    ili9341_fill(8 + m, SH_BAR_Y, b - m, SH_BAR_H);
}

static void sh_draw(bool full)
{
  char buf[64], o1[16], o2[16];
  const bool v = hc.valid, measuring = hc.sweeps < 2;
  const char *unit = sh.broad ? "dBm/Hz" : "dBm";
  // Every part is drawn over the old one, only the rest of its line is cleared (hc_put): no
  // flicker, also at the many updates a second of zero span.
  if (full) {                             // what never changes: lines between the parts, bar scale
    for (int y = SH_PEAK_Y - 9; y < HC_FOOT_Y; y += 52)
      hc_rule(y);
    hc_small(8, SH_SCALE_Y, LCD_DARK_GREY, sh.broad ? "-170" : "-120");
    hc_small(8 + SH_BAR_W - 24, SH_SCALE_Y, LCD_DARK_GREY, sh.broad ? "-70" : "-20");
  }
  const char *mode = sh.name;
  if (sh.broad) {
    hc_format_freq(o1, sizeof o1, sh.start, "");
    hc_format_freq(o2, sizeof o2, sh.stop, " MHz");
    plot_printf(buf, sizeof buf, "%s - %s", o1, o2);
  } else {
    hc_format_freq(buf, sizeof buf, hc.f_meas, " MHz");
    mode = sh.zero ? "zero span" : v ? "tracking" : "searching";
  }
  hc_put(8, SH_INFO_Y, LCD_FG_COLOR, buf, 1, SH_COL_MODE);
  hc_put(SH_COL_MODE, SH_INFO_Y, LCD_DARK_GREY, mode, 1, HC_W);
  // The level, big, right-aligned: the unit stays in its place
  tk_f(buf, sizeof buf, v ? "%.1f" : "---", sh.level);
  sh_number(0, SH_NUM_R + 4, SH_BIG_Y, v ? LCD_FG_COLOR : LCD_DARK_GREY, buf, 2);
  hc_text(SH_NUM_R + 10, SH_BIG_Y + 26, LCD_FG_COLOR, unit);
  hc_small(SH_NUM_R + 10, SH_BIG_Y + 6, LCD_DARK_GREY, "at the input");
  // The bar (-120 .. -20 dBm, or -170 .. -70 dBm/Hz) and the peak mark, each pixel drawn once
  const int w = v ? sh_bar_x(sh.level) : 0;
  if (sh.peak_ok) {
    int p = sh_bar_x(sh.peak);
    if (p > SH_BAR_W - 3)
      p = SH_BAR_W - 3;
    sh_bar_part(0, p, w);
    ili9341_set_background(LCD_FG_COLOR);
    ili9341_fill(8 + p, SH_BAR_Y, 3, SH_BAR_H);
    sh_bar_part(p + 3, SH_BAR_W, w);
  } else
    sh_bar_part(0, SH_BAR_W, w);
  // Relative to the peak, big: the number that matters when turning an antenna
  hc_small(8, SH_PEAK_Y + 11, LCD_DARK_GREY, "From peak");
  tk_f(buf, sizeof buf, v && sh.peak_ok ? "%.1f" : "--", sh.level - sh.peak);
  sh_number(84, SH_NUM_R + 4, SH_PEAK_Y + 1, LCD_FG_COLOR, buf, 1);
  hc_text(SH_NUM_R + 10, SH_PEAK_Y + 9, LCD_FG_COLOR, "dB");
  buf[0] = 0;
  if (sh.peak_ok)
    tk_f(buf, sizeof buf, "Peak %.1f", sh.peak);
  hc_put(SH_COL_PEAK, SH_PEAK_Y + 9, LCD_DARK_GREY, buf, 1, HC_W);
  // Details
  if (measuring)
    plot_printf(buf, sizeof buf, "Measuring ...");
  else if (sh.broad) {
    // The strongest recurring peak (seen in 3 of the last 5 sweeps); recurring / all peaks found
    if (sh.recur) {
      hc_format_freq(o1, sizeof o1, getFrequency(sh.best), "");
      plot_printf(buf, sizeof buf, "Recurring %s MHz %.0f dBm  (%d/%d peaks)", o1,
                  hc_input_level(measured[TRACE_ACTUAL][sh.best]), sh.recur, sh.n);
    } else
      plot_printf(buf, sizeof buf, "No recurring peak  (0/%d peaks)", sh.n);
  } else if (sh.zero)
    plot_printf(buf, sizeof buf, "Zero span: no noise floor reference");
  else if (v)
    plot_printf(buf, sizeof buf, "Floor %.1f dBm, signal +%.1f dB", sh.floor, sh.level - sh.floor);
  else                                    // a normal state of a search, not a warning
    tk_f(buf, sizeof buf, "NOT DETECTED: floor %.1f dBm", sh.floor);
  hc_line(SH_LINE_Y, LCD_FG_COLOR, buf, !sh.broad);   // the longer peak line in the small font
  if (v)
    hc_source_text(buf, sizeof buf, sh.level, unit);
  else
    tk_f(buf, sizeof buf, "EXT GAIN %+.1f dB", setting.external_gain);
  hc_line(SH_SRC_Y, LCD_DARK_GREY, buf, 0);
  // Footer: settings (or why the peak was reset), then warnings or the limits of the reading
  if (sh.note)
    plot_printf(buf, sizeof buf, "Peak reset: %s changed.  RBW %.1f kHz", sh.note, actual_rbw_x10 / 10.0f);
  else
    plot_printf(buf, sizeof buf, "RBW %.1f kHz  %sATT %.1f dB  sweep %d%s", actual_rbw_x10 / 10.0f,
                sh.broad ? "" : sh.zero ? "zero span  " : "span 200 kHz  ", get_attenuation(),
                hc.sweeps, hc.sweeps == 255 ? "+" : "");
  hc_foot(0, sh.note ? LCD_FG_COLOR : LCD_DARK_GREY, buf);
  uint16_t color = LCD_DARK_GREY;
  const char *warn = measuring ? NULL : hc_warning(sh.max, &color);
  hc_foot(1, color, warn ? warn : sh.broad
          ? "Estimated median noise density, not total power."
          : "Level: strongest point at the signal, at input.");
  hc_foot(2, warn ? color : LCD_DARK_GREY, warn
          ? "Software cannot protect the input. Reduce the level."
          : "Auto attenuation and warnings do not protect it.");
}

// The two level lines (fundamental at the input, at the source) and the warning footer lines.
// "At the input" is the measured fundamental only: other signals add to the total input power.
// Only for screens with a frequency (CONFIRM, MEASURE): the setup and search screens have their
// instructions where the level lines are.
static void hc_draw_foot(float input, bool known);

static void hc_draw_levels(float input, bool known)
{
  char buf[64];
  buf[0] = 0;
  if (known)
    tk_f(buf, sizeof buf, "Fundamental at input: %.1f dBm", input);
  hc_line(HC_LINE_A_Y, LCD_FG_COLOR, buf, 1);
  if (known)
    hc_source_text(buf, sizeof buf, input, "dBm");
  else
    tk_f(buf, sizeof buf, "EXT GAIN %+.1f dB", setting.external_gain);
  hc_line(HC_LINE_B_Y, LCD_DARK_GREY, buf, 0);
  hc_draw_foot(input, known);
}

static void hc_draw_foot(float input, bool known)
{
  uint16_t color = LCD_DARK_GREY;
  const char *w = known ? hc_warning(input, &color) : NULL;
  if (w || !sh.on)                        // Signal Hunt shows no dBc
    hc_foot(1, color, w ? w : sp.on
            ? "dBc: relative to the carrier. No pass/fail."
            : "dBc: level relative to the measured fundamental.");
  hc_foot(2, w ? color : LCD_DARK_GREY,
          w ? "Software cannot protect the input. Reduce the level."
          : sp.on ? "Includes the analyzer's own phase noise and spurs."
          : "Other signals add to the total input power.");
}

static void hc_draw_row(int k)
{
  char buf[40];
  const hc_harmonic_t *h = &hc.h[k];
  const int n = k + 2;
  const int y = HC_ROW_Y + k * HC_ROW_H;
  const bool known = hc.valid || h->status == HC_OUT_OF_RANGE;
  const uint16_t fg = (known && h->status >= HC_APPROX) ? LCD_FG_COLOR : LCD_DARK_GREY;
  // Columns drawn over the old ones, each clearing up to the next column (hc_put)
  plot_printf(buf, sizeof buf, "H%d", n);
  hc_put(8, y + 3, fg, buf, 1, HC_COL_FREQ);
  if (dc.phase == DC_DONE && h->status != HC_OUT_OF_RANGE) {
    // Distortion check result: the baseline dBc (when it was clearly measured in every
    // baseline sweep of a complete check), then the verdict and the change with the step.
    const bool have = dc.note == NULL && (dc.ok & (1 << k));
    const freq_t f = hc.f_meas * n;
    plot_printf(buf, sizeof buf, "%u.%03u MHz", (uint32_t)(f / 1000000), (uint32_t)((f % 1000000) / 1000));
    hc_put(HC_COL_FREQ, y + 3, have ? LCD_FG_COLOR : LCD_DARK_GREY, buf, 1, HC_COL_LEVEL);
    if (have)
      tk_f(buf, sizeof buf, "%.1f dBc", dc.sum[0][k] / DC_SWEEPS);
    else
      plot_printf(buf, sizeof buf, "--");
    hc_put(HC_COL_LEVEL, y + 3, have ? LCD_FG_COLOR : LCD_DARK_GREY, buf, 1, HC_BAR_X);
    uint16_t c = LCD_DARK_GREY;
    plot_printf(buf, sizeof buf, "inconclusive");
    if (dc.result[k] == DC_STABLE) {
      tk_f(buf, sizeof buf, "stable %+.1f", dc.sum[1][k]);
      c = LCD_FG_COLOR;
    } else if (dc.result[k] == DC_SUSPECT) {
      tk_f(buf, sizeof buf, "SUSPECT %+.1f", dc.sum[1][k]);
      c = LCD_TRACE_1_COLOR;
    }
    hc_put(HC_BAR_X, y + 5, c, buf, 0, HC_W);
    return;
  }
  const freq_t f = (hc.valid ? hc.f_meas : hc.f0) * n;
  plot_printf(buf, sizeof buf, "%u.%03u MHz", (uint32_t)(f / 1000000), (uint32_t)((f % 1000000) / 1000));
  // No number without a valid fundamental: the frequency clears the rest of the row
  hc_put(HC_COL_FREQ, y + 3, fg, buf, 1, hc.valid || h->status == HC_OUT_OF_RANGE ? HC_COL_LEVEL : HC_W);
  if (h->status == HC_OUT_OF_RANGE) {
    hc_put(HC_COL_LEVEL, y + 3, fg, config.ultra ? "out of range" : "needs ULTRA", 1, HC_W);
    return;
  }
  if (!hc.valid)
    return;
  if (h->status == HC_NOT_DETECTED) {
    // Not a measured value: the level a harmonic would have needed to be detected here.
    tk_f(buf, sizeof buf, "N/D  (thr. %.0f dBc)", h->floor + HC_DETECT_DB - hc.in0);
    hc_put(HC_COL_LEVEL, y + 3, fg, buf, 1, HC_W);
    return;
  }
  const float dbc = h->level - hc.in0;
  plot_printf(buf, sizeof buf, "%s%.1f dBc%s", h->status == HC_APPROX ? "~" : "", dbc, h->lo_harmonic ? " *" : "");
  hc_put(HC_COL_LEVEL, y + 3, fg, buf, 1, HC_BAR_X);
  // The bar, as high as the text: it covers whatever an N/D text left in its column
  int w = (int)((dbc + HC_BAR_W) + 0.5f); // 1 pixel per dB: 0 dBc full, -96 dBc empty
  if (w > HC_BAR_W) w = HC_BAR_W;
  if (w < 0) w = 0;
  ili9341_set_background(LCD_M_NOISE);
  if (w)
    ili9341_fill(HC_BAR_X, y + 3, w, wFONT_GET_HEIGHT);
  ili9341_set_background(LCD_GRID_COLOR);
  if (w < HC_BAR_W)
    ili9341_fill(HC_BAR_X + w, y + 3, HC_BAR_W - w, wFONT_GET_HEIGHT);
  ili9341_set_background(LCD_BG_COLOR);
  ili9341_fill(HC_BAR_X + HC_BAR_W, y + 3, HC_W - HC_BAR_X - HC_BAR_W, wFONT_GET_HEIGHT);
}

// Footer while a distortion check runs or its result is shown (the line above the warnings).
static void dc_draw_footer(void)
{
  char buf[64];
  const float a = dc.saved_x2 / 2.0f, b = (dc.saved_x2 + dc.step_x2) / 2.0f;
  if (dc.phase == DC_BASE)
    tk_f(buf, sizeof buf, "Distortion check: baseline, attenuation %.1f dB", a);
  else if (dc.phase == DC_TEST)
    plot_printf(buf, sizeof buf, "Distortion check: attenuation %.1f dB (+%.1f)", b, b - a);
  else
    plot_printf(buf, sizeof buf, "Check +%.1f dB (%.1f to %.1f dB), %s", b - a, a, b,
                dc.restored ? "restored" : "not restored");
  hc_foot(0, LCD_FG_COLOR, buf);
  if (dc.phase != DC_DONE)
    return;
  hc_foot(1, dc.note ? LCD_TRACE_1_COLOR : LCD_DARK_GREY,
          dc.note ? dc.note : "SUSPECT: suspected analyzer distortion, not proof.");
  hc_foot(2, LCD_DARK_GREY, "stable: consistent with an input harmonic, not proof.");
}

static const char * const sp_span_text[3] = { "200 kHz", "2 MHz", "20 MHz" };

// Signed offset from the carrier: kHz with 0.1 kHz below 1 MHz, else MHz with 1 kHz.
static void sp_format_offset(char *buf, int size, int32_t hz)
{
  if (hz > -1000000 && hz < 1000000)
    tk_f(buf, size, "%+.1f kHz", hz / 1000.0f);
  else
    tk_f(buf, size, "%+.3f MHz", hz / 1000000.0f);
}

static void sp_draw_measure(void)
{
  char buf[64], o1[16], o2[16];
  hc_draw_big_freq(hc.valid ? hc.f_meas : hc.f0, hc.valid ? LCD_FG_COLOR : LCD_DARK_GREY);
  hc_draw_levels(hc.in0, hc.valid);
  if (sp.clamped) {                       // the actual range, not the chosen span
    hc_format_freq(o1, sizeof o1, sp.start, "");
    hc_format_freq(o2, sizeof o2, sp.stop, "");
    plot_printf(buf, sizeof buf, "RBW %.1f kHz  %s - %s MHz (cut)", actual_rbw_x10 / 10.0f, o1, o2);
  } else
    plot_printf(buf, sizeof buf, "RBW %.1f kHz   span %s   sweep %d%s", actual_rbw_x10 / 10.0f,
                sp_span_text[sp.span], hc.sweeps, hc.sweeps == 255 ? "+" : "");
  hc_foot(0, sp.clamped ? LCD_TRACE_1_COLOR : LCD_DARK_GREY, buf);
  if (!hc.valid) {                        // the message in the first row, the others cleared
    hc_line(HC_ROW_Y + 3, hc.sweeps < 2 ? LCD_FG_COLOR : LCD_LOW_BAT_COLOR,
            hc.sweeps < 2 ? "Measuring ..." : "CARRIER NOT FOUND: no results.", 1);
    hc_fill(HC_ROW_Y + HC_ROW_H, SP_PEAKS * HC_ROW_H);
    return;
  }
  // Rows drawn over the old ones, each column clearing up to the next (hc_put)
  for (int k = 0; k < sp.n; k++) {
    // Recurring peaks (seen in 3 of the last 5 sweeps) white, unconfirmed ones grey
    const int y = HC_ROW_Y + k * HC_ROW_H + 3, seen = pp_count(sp.idx[k]);
    const uint16_t fg = seen >= PP_RECUR ? LCD_FG_COLOR : LCD_DARK_GREY;
    const freq_t f = getFrequency(sp.idx[k]);
    plot_printf(buf, sizeof buf, "%d", k + 1);
    hc_put(8, y, fg, buf, 1, SP_COL_FREQ);
    hc_format_freq(buf, sizeof buf, f, "");
    hc_put(SP_COL_FREQ, y, fg, buf, 1, SP_COL_OFFSET);
    sp_format_offset(buf, sizeof buf, (int32_t)(f - hc.f_meas));
    hc_put(SP_COL_OFFSET, y, fg, buf, 1, SP_COL_LEVEL);
    tk_f(buf, sizeof buf, "%.1f", sp.level[k] - hc.in0);   // dBc, as the column header
    hc_put(SP_COL_LEVEL, y, fg, buf, 1, SP_COL_SEEN);
    plot_printf(buf, sizeof buf, "%d/5", seen);
    hc_put(SP_COL_SEEN, y + 2, fg, buf, 0, HC_W);
  }
  if (sp.n < SP_PEAKS) {
    const int y = HC_ROW_Y + sp.n * HC_ROW_H;
    hc_put(8, y + 3, LCD_DARK_GREY, "", 1, SP_COL_FREQ);
    hc_put(SP_COL_FREQ, y + 3, LCD_DARK_GREY, "No additional peaks detected.", 1, HC_W);
    if (sp.n < SP_PEAKS - 1)
      hc_fill(y + HC_ROW_H, (SP_PEAKS - 1 - sp.n) * HC_ROW_H);
  }
  // What was left out: the actual boundaries of the excluded carrier zone
  sp_format_offset(o1, sizeof o1, (int32_t)(getFrequency(sp.ex_lo) - hc.f_meas));
  sp_format_offset(o2, sizeof o2, (int32_t)(getFrequency(sp.ex_hi) - hc.f_meas));
  plot_printf(buf, sizeof buf, "Carrier excluded %s .. %s%s", o1, o2, sp.capped ? "  (skirt limit hit)" : "");
  hc_line(HC_ROW_Y + SP_PEAKS * HC_ROW_H + 5, sp.capped ? LCD_TRACE_1_COLOR : LCD_DARK_GREY, buf, 0);
}

static void hc_draw_measure(void)
{
  char buf[64];
  if (sp.on) {
    sp_draw_measure();
    return;
  }
  if (dc.phase == DC_DONE) {              // frozen: the distortion check result
    hc_draw_big_freq(hc.f_meas, LCD_FG_COLOR);
    hc_draw_levels(hc.in0, true);
    for (int k = 0; k < HC_HARMONICS; k++)
      hc_draw_row(k);
    dc_draw_footer();
    return;
  }
  hc_draw_big_freq(hc.valid ? hc.f_meas : hc.f0, hc.valid ? LCD_FG_COLOR : LCD_DARK_GREY);
  hc_draw_levels(hc.in0, hc.valid);
  for (int k = 0; k < HC_HARMONICS; k++)
    hc_draw_row(k);                       // without a valid fundamental: no levels
  if (!hc.valid) {                        // a message in place of the harmonic levels
    hc_foot(0, hc.sweeps < 2 ? LCD_FG_COLOR : LCD_LOW_BAT_COLOR, hc.sweeps < 2
            ? "Measuring ..." : "FUNDAMENTAL NOT FOUND: no harmonic results.");
    return;
  }
  if (dc_running()) {
    dc_draw_footer();
    return;
  }
  plot_printf(buf, sizeof buf, "RBW %.1f kHz   bands +/-100 kHz   sweep %d%s",
              actual_rbw_x10 / 10.0f, hc.sweeps, hc.sweeps == 255 ? "+" : "");
  hc_foot(0, LCD_DARK_GREY, buf);
}

static void hc_draw(bool full)
{
  char buf[64];
  if (full) {
    hc_fill(0, LCD_HEIGHT);
    ili9341_set_background(LCD_BRIGHT_COLOR_BLUE);
    ili9341_fill(0, 0, HC_W, HC_HEADER_H);
  }
  // Header: title and what the measurement is doing, drawn over the header bar (no clear, no
  // flicker); between them the end of a longer old status is painted over.
  const char *title = rx.on ? "RECEIVER TEST" : sh.on ? "SIGNAL HUNT" : sp.on ? "SPECTRAL PURITY"
                    : "HARMONIC CHECK", *status;
  ili9341_set_background(LCD_BRIGHT_COLOR_BLUE);
  ili9341_set_foreground(LCD_FG_COLOR);
  ili9341_drawstring_10x14(title, 8, 5);
  switch (hc.state) {
  case HC_FIND_WIDE:
  case HC_FIND_ZOOM: status = "SEARCHING"; break;
  case HC_CONFIRM:   status = "CONFIRM"; break;
  case HC_MEASURE:
    status = dc.phase == DC_BASE ? "DIST CHECK 1/2" : dc.phase == DC_TEST ? "DIST CHECK 2/2"
           : dc.phase == DC_DONE ? "CHECK RESULT" : is_paused() ? "HOLD" : "RUN";
    break;
  default:           status = sh.on ? "SET UP" : "SET FUNDAMENTAL"; break;
  }
  if (rx.on)
    status = setting.mute ? "RF OFF" : "RF ON";
  const int xt = 8 + hc_width(title), xs = HC_W - 8 - hc_width(status);
  if (xs > xt)
    ili9341_fill(xt, 5, xs - xt, wFONT_GET_HEIGHT);
  // HOLD and the distortion check stand out by brightness, the other states are subdued. Only
  // RF ON has a warning colour: the generator output is live.
  if (rx.on) {
    if (!setting.mute)
      ili9341_set_foreground(LCD_TRACE_1_COLOR);
  } else if (hc.state != HC_MEASURE || !(is_paused() || dc.phase != DC_OFF))
    ili9341_set_foreground(LCD_DARK_GREY);
  ili9341_drawstring_10x14(status, xs, 5);

  if (hc.state == HC_MEASURE && (sh.on || rx.on)) {
    if (rx.on) {
      if (full) {
        hc_rule(RX_HEAD_Y - 5);
        hc_rule(HC_RULE_Y);
      }
      rx_draw();
    } else
      sh_draw(full);
    return;
  }
  if (hc.state == HC_MEASURE) {
    if (full) {
      hc_rule(HC_TABLE_Y - 5);
      hc_rule(HC_RULE_Y);
    }
    if (full && sp.on) {
      hc_small(8, HC_TABLE_Y, LCD_DARK_GREY, "#");
      hc_small(SP_COL_FREQ, HC_TABLE_Y, LCD_DARK_GREY, "MHz");
      hc_small(SP_COL_OFFSET, HC_TABLE_Y, LCD_DARK_GREY, "Offset");
      hc_small(SP_COL_LEVEL, HC_TABLE_Y, LCD_DARK_GREY, "dBc");
      hc_small(SP_COL_SEEN, HC_TABLE_Y, LCD_DARK_GREY, "Seen");
    } else if (full) {
      hc_small(8, HC_TABLE_Y, LCD_DARK_GREY, "H");
      hc_small(HC_COL_FREQ, HC_TABLE_Y, LCD_DARK_GREY, "Frequency");
      hc_small(HC_COL_LEVEL, HC_TABLE_Y, LCD_DARK_GREY, "Level (dBc)");
    }
    hc_draw_measure();
    return;
  }
  if (!full)
    return;                               // the other pages do not change between sweeps
  switch (hc.state) {
  case HC_START:
    if (hc.msg)
      hc_text(8, 34, LCD_TRACE_1_COLOR, hc.msg);
    if (sh.on) {
      hc_text(8, 60, LCD_FG_COLOR, sh.broad ? "Set the range: BAND or CUSTOM RANGE" : "Set the signal: FREQ or AUTO FIND");
      hc_text(8, 82, LCD_DARK_GREY, "MODE: NARROW signal or BROAD noise");
    } else {
      hc_text(8, 60, LCD_FG_COLOR, "Set the fundamental:");
      hc_text(8, 82, LCD_FG_COLOR, "FUND FREQ: type it on the keypad");
      hc_text(8, 104, LCD_FG_COLOR, "AUTO FIND: strongest signal");
      hc_text(8, 136, LCD_DARK_GREY, "Use an unmodulated carrier.");
      hc_text(8, 158, LCD_DARK_GREY, "Keep the input below -25 dBm.");
    }
    hc_text(8, 180, LCD_DARK_GREY, "40 dB attenuator: EXT GAIN -40 dB");
    hc_draw_foot(0, false);
    break;
  case HC_FIND_WIDE:
  case HC_FIND_ZOOM:
    hc_text(8, 60, LCD_FG_COLOR, "Searching the strongest signal ...");
    plot_printf(buf, sizeof buf, "%s sweep, min. -60 dBm input",
                hc.state == HC_FIND_WIDE ? "Wide" : "Narrow");
    hc_text(8, 82, LCD_DARK_GREY, buf);
    hc_draw_foot(0, false);
    break;
  case HC_CONFIRM:
    hc_draw_big_freq(hc.f0, LCD_FG_COLOR);
    hc_draw_levels(hc.in0, true);
    hc_text(8, HC_TABLE_Y + 10, LCD_FG_COLOR, "Strongest signal found. Is it the");
    hc_text(8, HC_TABLE_Y + 32, LCD_FG_COLOR, sh.on ? "signal to track?" : "transmitter's fundamental?");
    hc_text(8, HC_TABLE_Y + 64, LCD_DARK_GREY, sh.on ? "USE THIS: track it" : sp.on ? "USE THIS: measure around it"
                                                     : "USE THIS: measure its harmonics");
    hc_text(8, HC_TABLE_Y + 86, LCD_DARK_GREY, "AUTO FIND: search again");
    hc_text(8, HC_TABLE_Y + 108, LCD_DARK_GREY, sh.on ? "FREQ: type the frequency" : "FUND FREQ: type the frequency");
    break;
  }
}

// No Toolkit screen is shown any more: clear it once, then upstream draws its own screen. Upstream
// repaints only parts when a menu closes, so the Toolkit's background would stay between them. A
// form menu (of the classic interface) has cleared the screen itself when it opened.
static void hc_give_back(void)
{
  if (UI_OFF || current_menu_is_form())
    return;
  redraw_frame();
  if (ui_mode == UI_MENU)
    draw_menu();
  redraw_request |= REDRAW_AREA | REDRAW_FREQUENCY | REDRAW_CAL_STATUS | REDRAW_BATTERY;
}

// End the tool: tone off, a distortion check gives its attenuation back, no HOLD left behind.
static void hc_stop(void)
{
  toolkit_tone = false;                   // Signal Hunt: tone off, sweep() takes the audio back
  sh.on = false;
  sh_tone();
  dc_stop(NULL);
  dc.phase = DC_OFF;
  hc.state = HC_OFF;
  sweep_mode |= SWEEP_ENABLE;
}

static bool hc_dist_ok(void)              // DIST CHECK can start now
{
  return hc.state == HC_MEASURE && hc.valid && dc.phase == DC_OFF;
}

#define HC_DIST_ITEM  4                   // DIST CHECK in menu_toolkit_harm[], the title is 0
#define SH_PEAK_ITEM  6                   // RESET PEAK in menu_toolkit_hunt[]

// Called by the sweep thread loop (main.c) after every pass, before the screen is drawn.
void toolkit_process(bool completed)
{
  if (sweep_mode & SWEEP_SELFTEST)
    return;
  // Left some other way (the USB menu command goes to the classic menu): the tool ends here too.
  // Its settings stay: the command may have set them. (Receiver Test: rx_check(), RF off.)
  if (hc.state != HC_OFF && !rx.on && (menu_current_level < 2
      || menu_stack[2] != (sh.on ? menu_toolkit_hunt : menu_toolkit_harm)))
    hc_stop();
  if (hc.state != HC_OFF) {
    tk_bk_save();                         // RTC backup registers: cheap, no flash wear
    if (rx.on)
      rx_check();                         // every pass: the generator settings, the way out
    else if (completed)
      hc_sweep_done();
    sh_tone();                            // also while the spectrum is shown
  }
  static bool themed;                     // a Toolkit screen was shown in the last pass
  const bool was = themed;
  themed = toolkit_themed();
  if (was && !themed)                     // SPECTRUM, Band Scan's sweep or the classic interface
    hc_give_back();
#ifdef __CAPTURE_RLE8__
  if (themed)
    capture_verify = true;                // screenshots: also look for colours not in config
#endif
  if (UI_OFF || !toolkit_full_screen()) {
    hc.shown = false;                     // drawn in full when the page comes back
    return;
  }
  static const menuitem_t *menu;          // MARK RESULT and its BACK: other buttons, the title row too
  if (menu != menu_stack[menu_current_level]) {
    menu = menu_stack[menu_current_level];
    hc.full = true;
  }
  // draw_all() leaves REDRAW_AREA set while the page is shown (it draws nothing then): a keypad
  // or message box closed, so draw the page again, and clear it. Not in zero span: there
  // upstream asks for it after almost every sweep (update_grid(), sa_core.c), which cleared the
  // whole page each time. The keypads of these pages ask for the full redraw themselves.
  const bool full = !hc.shown || hc.full || ((redraw_request & REDRAW_AREA) && !FREQ_IS_CW());
  redraw_request &= ~REDRAW_AREA;
  if (full) {
    // Upstream's side menu leaves parts of its column alone: the title row (a button without a
    // border is not filled) and the bottom 10 lines (cleared only down to NO_WATERFALL). Over the
    // spectrum that is fine, it redraws everything; here its labels would stay. Clear the
    // column and draw the menu again.
    ili9341_set_background(LCD_BG_COLOR);
    ili9341_fill(HC_W, 0, LCD_WIDTH - HC_W, LCD_HEIGHT);
    hc.menu_dirty = true;
  }
  if (full || hc.dirty)
    hc_draw(full);
  // A button that is grey while it cannot be used: DIST CHECK needs a valid fundamental, RESET PEAK a
  // peak. Those change with the sweeps, not with a touch. Draw that one button again, only when
  // its state changed: no flicker.
  static bool grey;
  const bool was_grey = grey;
  grey = sh.on ? !sh.peak_ok : !hc_dist_ok();
  if (hc.menu_dirty)
    draw_menu();
  else if (grey != was_grey && !rx.on && !sp.on)
    draw_menu_mask(1 << (sh.on ? SH_PEAK_ITEM : HC_DIST_ITEM));
  hc.shown = true;
  hc.full = hc.dirty = hc.menu_dirty = false;
}

// ---- Harmonic Check callbacks ----------------------------------------------------------------

// Back to the Toolkit home, the only way out of a tool: RF off first, then a normal analyzer
// (LOAD DEFAULTS: no harmonic bands, delta markers, zero span or generator mode) without a hidden
// EXT GAIN correction, so Classic starts clean. Calibration, presets and what the tools remember
// (tk_mem, sh, rx, the backup registers) are not touched.
static void hc_leave(void)
{
  setting.mute = true;                    // Receiver Test: RF off before anything else
  rx.on = false;
  hc_stop();
  hc_defaults();
  set_external_gain(0.0);
}

// Home screen row: start from defaults, clear EXTERNAL GAIN (no hidden correction), then the
// results page with its side menu, at level 2 above the Toolkit home.
static UI_FUNCTION_CALLBACK(menu_toolkit_harm_cb)
{
  (void)item;
  sp.on = data;                           // 0: Harmonic Check, 1: Spectral Purity (same page)
  sh.on = false;
  hc_defaults();
  set_external_gain(0.0);
  hc.msg = NULL;
  hc.shown = false;
  tk_last = data ? TK_T_PUR : TK_T_HARM;
  if (tk_mem[data])                       // remembered: a fresh measurement there, no old results
    hc_measure(tk_mem[data] * (freq_t)100);
  else
    hc_set_state(HC_START);
  tk_bk_save();
  toolkit_goto(2, menu_toolkit_harm);
}

// First button: what it does depends on the state.
static UI_FUNCTION_ADV_CALLBACK(menu_hc_run_acb)
{
  (void)item;
  (void)data;
  if (b) {
    const char *t = "HOLD";
    switch (hc.state) {
    case HC_CONFIRM:   t = "USE\nTHIS"; break;
    case HC_FIND_WIDE:
    case HC_FIND_ZOOM: t = "STOP\nFIND"; break;
    case HC_MEASURE:
      t = dc_running() ? "CANCEL\nCHECK" : dc.phase == DC_DONE ? "LIVE" : is_paused() ? "RUN" : "HOLD";
      break;
    default:           b->fg = LCD_DARK_GREY; break;   // nothing to hold yet
    }
    tk_label(b, t);
    return;
  }
  switch (hc.state) {
  case HC_CONFIRM:
    hc_measure(hc.f0);
    break;
  case HC_FIND_WIDE:
  case HC_FIND_ZOOM:
    hc.msg = "Search stopped.";
    hc_set_state(HC_START);
    break;
  case HC_MEASURE:
    if (dc_running()) {                   // CANCEL CHECK: attenuation back, live results
      dc_stop(NULL);
      hc.sweeps = 0;
      hc.full = hc.menu_dirty = true;
    } else if (dc.phase == DC_DONE) {     // LIVE: leave the check result
      dc.phase = DC_OFF;
      hc.sweeps = 0;
      hc.full = hc.menu_dirty = true;
    } else {
      toggle_sweep();                     // HOLD freezes sweep and results, RUN continues
      hc.dirty = hc.menu_dirty = true;
    }
    break;
  }
}

static UI_FUNCTION_ADV_CALLBACK(menu_hc_title_acb)
{
  (void)item;
  (void)data;
  if (b)
    plot_printf(b->text, sizeof b->text, sp.on ? "PURITY" : "HARMONICS");
}

// Fifth button: DIST CHECK on Harmonic Check, SPAN on Spectral Purity.
static UI_FUNCTION_ADV_CALLBACK(menu_hc_dist_acb)
{
  (void)item;
  (void)data;
  if (sp.on) {
    if (b) {
      plot_printf(b->text, sizeof b->text, "SPAN\n%s", sp_span_text[sp.span]);
      return;
    }
    sp.span = sp.span < 2 ? sp.span + 1 : 0;
    if (hc.state == HC_MEASURE)           // set up again around the carrier (a new search)
      hc_measure(((hc.valid ? hc.f_meas : hc.f0) + 50) / 100 * 100);
    hc.full = hc.menu_dirty = true;
    return;
  }
  if (b) {
    if (!hc_dist_ok())
      b->fg = LCD_DARK_GREY;              // not available now
    tk_label(b, "DIST\nCHECK");
    return;
  }
  if (dc.phase == DC_OFF)
    dc_start();
}

static UI_FUNCTION_CALLBACK(menu_hc_freq_cb)
{
  (void)item;
  (void)data;
  // The keypad is modal: ui_mode_keypad() returns when it is closed. On ENTER it stores the
  // value in uistat and applies it as CENTER (undone by hc_measure()); on cancel it leaves
  // uistat.value alone, so a negative marker tells the two apart.
  uistat.value = -1;
  kp_help_text = sh.on ? "Signal frequency" : "Fundamental, unmodulated";
  ui_mode_keypad(KM_CENTER);
  if (uistat.value >= 0)
    hc_measure(uistat.freq_value);
  ui_mode_menu();                         // the keypad closes the side menu: open it again
  hc.full = true;
}

static UI_FUNCTION_CALLBACK(menu_hc_find_cb)
{
  (void)item;
  (void)data;
  hc_find();
}

static UI_FUNCTION_ADV_CALLBACK(menu_hc_gain_acb)
{
  (void)item;
  (void)data;
  if (b) {
    tk_f(b->text, sizeof b->text, "EXT GAIN\n%+.1fdB", setting.external_gain);
    return;
  }
  if (dc_running()) {
    dc_stop(NULL);
    hc.sweeps = 0;
  }
  if (rx.on)                              // Receiver Test: RF off while the profile changes
    rx_off();
  tkp_load();
  menu_push_submenu(menu_tkp_pick);       // a saved profile, or type a value
}

static UI_FUNCTION_CALLBACK(menu_hc_spectrum_cb)
{
  (void)item;
  (void)data;
  ui_mode_normal();                       // a touch or a jog press shows the results again
}

static UI_FUNCTION_CALLBACK(menu_hc_home_cb)
{
  (void)item;
  (void)data;
  hc_leave();
  toolkit_goto(1, menu_toolkit);
}

static const menuitem_t menu_toolkit_harm[] = {
  { MT_TITLE,        0, MT_CUSTOM_LABEL,    menu_hc_title_acb },
  { MT_ADV_CALLBACK, 0, MT_CUSTOM_LABEL,    menu_hc_run_acb },
  { MT_CALLBACK,     0, "FUND\nFREQ",       menu_hc_freq_cb },
  { MT_CALLBACK,     0, "AUTO\nFIND",       menu_hc_find_cb },
  { MT_ADV_CALLBACK, 0, MT_CUSTOM_LABEL,    menu_hc_dist_acb },
  { MT_ADV_CALLBACK, 0, MT_CUSTOM_LABEL,    menu_hc_gain_acb },
  { MT_CALLBACK,     0, "SPECTRUM",         menu_hc_spectrum_cb },
  { MT_CALLBACK,     0, "TOOLKIT\nHOME",    menu_hc_home_cb },
  { MT_NONE,         0, NULL, NULL }  // sentinel
};

// ---- Signal Hunt callbacks -------------------------------------------------------------------

// Home screen row: defaults, EXTERNAL GAIN cleared (as the other pages), NARROW waits for a
// frequency; BROAD starts on its last range.
static UI_FUNCTION_CALLBACK(menu_toolkit_hunt_cb)
{
  (void)item;
  (void)data;
  sh.on = true;
  sp.on = false;
  hc_defaults();
  set_external_gain(0.0);
  hc.f0 = tk_mem[2] * (freq_t)100;        // NARROW: the remembered frequency (0: none)
  hc.shown = false;
  tk_last = TK_T_HUNT;
  sh_restart();
  tk_bk_save();
  toolkit_goto(2, menu_toolkit_hunt);
}

enum { SH_B_MODE, SH_B_FREQ, SH_B_FIND, SH_B_SPAN, SH_B_PEAK, SH_B_TONE };

static UI_FUNCTION_ADV_CALLBACK(menu_sh_acb)
{
  (void)item;
  static const char * const label[][2] = {      // [button][NARROW, BROAD] (SPAN: [200 kHz, ZERO])
    [SH_B_MODE] = { "MODE\nNARROW", "MODE\nBROAD" },
    [SH_B_FREQ] = { "FREQ", "BAND" },
    [SH_B_FIND] = { "AUTO\nFIND", "CUSTOM\nRANGE" },
    [SH_B_SPAN] = { "SPAN\n200 kHz", "SPAN\nZERO" },
    [SH_B_PEAK] = { "RESET\nPEAK", "RESET\nPEAK" },
    [SH_B_TONE] = { "TONE", "TONE" },
  };
  if (b) {
    if ((data == SH_B_SPAN && sh.broad) || (data == SH_B_PEAK && !sh.peak_ok))
      b->fg = LCD_DARK_GREY;              // not available now
    if (data == SH_B_TONE)
      b->icon = toolkit_tone ? BUTTON_ICON_CHECK : BUTTON_ICON_NOCHECK;
    tk_label(b, label[data][data == SH_B_SPAN ? sh.zero : sh.broad]);
    return;
  }
  switch (data) {
  case SH_B_MODE:
    sh.broad = !sh.broad;
    sh_restart();
    break;
  case SH_B_FREQ:
    if (sh.broad) {
      menu_push_submenu(menu_toolkit_bands);   // a band row calls sh_pick_band()
      return;
    }
    menu_hc_freq_cb(item, data);
    break;
  case SH_B_FIND:
    if (!sh.broad) {
      hc_find();
      break;
    }
    // CUSTOM RANGE: start, then stop. The keypads apply their value to the sweep at once, so the
    // range is set up again either way (a cancel leaves the previous range).
    uistat.value = -1;
    kp_help_text = "Start frequency";
    ui_mode_keypad(KM_START);
    if (uistat.value >= 0) {
      const freq_t start = uistat.freq_value;
      uistat.value = -1;
      kp_help_text = "Stop frequency";
      ui_mode_keypad(KM_STOP);
      if (uistat.value >= 0) {
        sh_broad(start, uistat.freq_value, "Custom");   // kept as the range if it is possible
        ui_mode_menu();
        break;
      }
    }
    sh_restart();
    ui_mode_menu();
    break;
  case SH_B_SPAN:
    if (sh.broad)
      return;
    sh.zero = !sh.zero;
    sh_restart();
    break;
  case SH_B_PEAK:
    sh.peak_ok = false;
    sh.note = NULL;
    break;
  default:
    toolkit_tone = !toolkit_tone;
    break;
  }
  hc.full = hc.menu_dirty = true;
}

static const menuitem_t menu_toolkit_hunt[] = {
  { MT_TITLE,        0,         "HUNT",          NULL },
  { MT_ADV_CALLBACK, 0,         MT_CUSTOM_LABEL, menu_hc_run_acb },
  { MT_ADV_CALLBACK, SH_B_MODE, MT_CUSTOM_LABEL, menu_sh_acb },
  { MT_ADV_CALLBACK, SH_B_FREQ, MT_CUSTOM_LABEL, menu_sh_acb },
  { MT_ADV_CALLBACK, SH_B_FIND, MT_CUSTOM_LABEL, menu_sh_acb },
  { MT_ADV_CALLBACK, SH_B_SPAN, MT_CUSTOM_LABEL, menu_sh_acb },
  { MT_ADV_CALLBACK, SH_B_PEAK, MT_CUSTOM_LABEL, menu_sh_acb },
  { MT_ADV_CALLBACK, SH_B_TONE, MT_CUSTOM_LABEL, menu_sh_acb },
  { MT_ADV_CALLBACK, 0,         MT_CUSTOM_LABEL, menu_hc_gain_acb },
  { MT_CALLBACK,     0,         "SPECTRUM",      menu_hc_spectrum_cb },
  { MT_CALLBACK,     0,         "TOOLKIT\nHOME", menu_hc_home_cb },
  { MT_NONE,         0,         NULL, NULL }  // sentinel
};

// ==============================================================================================
// RF Calculator: power, voltage and attenuator arithmetic, 50 ohm. A mathematical utility only:
// it reads and changes no analyzer setting, no RF output, no calibration. Its keypads use their
// own keypad modes (KM_TK_*, ui.c), for which upstream's set_numeric_value() does nothing.
//
// The attenuation here is a positive loss in dB (a 40 dB attenuator is 40), unlike the signed
// EXTERNAL GAIN of the analyzer (-40 for the same attenuator).

static struct {
  float dbm;                              // power converter: the power, in dBm
  float source;                           // dBm, transmitter output
  float loss;                             // dB, external attenuation (positive)
  float target;                           // dBm, wanted level at the analyzer input
} rc = { 0.0f, 40.0f, 40.0f, -30.0f };

enum { RC_DBM, RC_WATT, RC_VOLT, RC_SOURCE, RC_LOSS, RC_INPUT, RC_TARGET, RC_NEEDED };

// The same formulas as upstream's unit conversions (plot.c value() and to_dBm()), written out
// because those work on the analyzer's display unit setting. P = U^2 / R with R = 50 ohm.
#define RC_LN10_10   (2.302585093f / 10.0f)  // ln(10)/10: 10^(x/10) = exp(x * ln(10)/10)

static float rc_watt(float dbm)  { return expf(dbm * RC_LN10_10) / 1000.0f; }
static float rc_volt(float dbm)  { return sqrtf(rc_watt(dbm) * 50.0f); }
static float rc_dbm_from_watt(float w) { return logf(w * 1000.0f) / RC_LN10_10; }
static float rc_dbm_from_volt(float v) { return rc_dbm_from_watt(v * v / 50.0f); }

static UI_FUNCTION_ADV_CALLBACK(menu_rc_acb)
{
  (void)item;
  if (b) {
    // %F prints with an SI prefix (upstream's chprintf.c): 2.5mW, 900uV (u drawn as micro).
    // One format and one value per row (RC_SOURCE has two values: its own call)
    static const char * const fmt[] = {
      "Power      %.2f dBm", "  = power  %.4FW", "  = 50 ohm %.4FV RMS", "Source     %+.1f dBm (%.3FW)",
      "Atten loss %.1f dB", "= Est. input %+.1f dBm", "Wanted input %+.1f dBm", "= Atten needed %.1f dB" };
    const float v[] = { rc.dbm, rc_watt(rc.dbm), rc_volt(rc.dbm), rc.source,
                        rc.loss, rc.source - rc.loss, rc.target, rc.source - rc.target };
    if (data == RC_SOURCE)
      plot_printf(b->text, sizeof b->text, fmt[data], rc.source, rc_watt(rc.source));
    else
      tk_f(b->text, sizeof b->text, data == RC_NEEDED && v[data] <= 0 ? "= Atten needed none" : fmt[data], v[data]);
    if (data == RC_INPUT || data == RC_NEEDED)
      b->fg = LCD_TRACE_2_COLOR;          // results: calculated, touch shows what they are not
    return;
  }
  if (data == RC_INPUT || data == RC_NEEDED) {
    drawMessageBox("Calculated estimate, not a guarantee",   // box text: 274 px at most
                   "of input safety or attenuator rating", 3000);
    draw_menu();
    return;
  }
  static const uint8_t mode[] = { KM_TK_DBM, KM_TK_WATT, KM_TK_VOLT, KM_TK_DBM, KM_TK_LOSS, 0, KM_TK_DBM };
  static const char * const help[] = { "Power in dBm", "Power: W, m, u", "RMS voltage: V, m, u",
                                       "Source level dBm", "Attenuator loss dB", NULL, "Wanted input dBm" };
  // The keypad is modal. ENTER stores the number in uistat.value; a NaN placed there before
  // tells a cancelled keypad (NaN is the only value not equal to itself).
  uistat.value = NAN;
  kp_help_text = (char *)help[data];
  ui_mode_keypad(mode[data]);
  const float v = uistat.value;
  if (v == v && v > -200.0f && v < 200.0f) {   // entered, and in a range the formulas handle
    switch (data) {
    case RC_DBM:    rc.dbm = v; break;
    case RC_WATT:   if (v > 0) rc.dbm = rc_dbm_from_watt(v); break;
    case RC_VOLT:   if (v > 0) rc.dbm = rc_dbm_from_volt(v); break;
    case RC_SOURCE: rc.source = v; break;
    case RC_LOSS:   if (v >= 0) rc.loss = v; break;
    case RC_TARGET: rc.target = v; break;
    }
  }
  draw_menu();                            // the keypad drew the form before the new values
}

#define RC_ROW(d)  { MT_FORM | MT_ADV_CALLBACK, d, MT_CUSTOM_LABEL, menu_rc_acb }

static const menuitem_t menu_toolkit_calc[] = {
  { MT_FORM | MT_TITLE, 0, "RF CALCULATOR (math only, 50 ohm)", NULL },
  RC_ROW(RC_DBM),
  RC_ROW(RC_WATT),
  RC_ROW(RC_VOLT),
  RC_ROW(RC_SOURCE),
  RC_ROW(RC_LOSS),
  RC_ROW(RC_INPUT),
  RC_ROW(RC_TARGET),
  RC_ROW(RC_NEEDED),
  { MT_FORM | MT_NONE, 0, NULL, menu_back }
};

// ---- Receiver Test functions and menus ---------------------------------------------------------

static const uint8_t rx_step_db[3] = { 1, 3, 10 };
static const char * const rx_step_text[3] = { "1", "3", "10" };

static float rx_radio(void)               // nominal level at the radio: output + EXT GAIN
{
  return get_level() + setting.external_gain;
}

static void rx_mod_apply(void)            // the modulation preset into upstream's settings
{
  const int m = rx.mod;
  set_modulation(rx_mods[m].mo);
  set_modulation_frequency(1000);
  if (rx_mods[m].dev_div100)
    set_deviation(rx_mods[m].dev_div100 * 100);
  if (rx_mods[m].depth)
    set_depth(rx_mods[m].depth);
}

// RF off, now. setting.mute alone is only a request: the hardware follows it in the next sweep(), and
// that waits until the sweep thread is back from the UI. A keypad is modal (it returns when it is
// closed), so the carrier stayed on while a frequency was typed. set_level() ends in upstream's
// set_output_path(), which with mute set stops the transmitter chip and the LO output at once.
// Only in generator mode, and only from the sweep thread (it uses the SPI bus).
static void rx_off(void)
{
  setting.mute = true;
  set_level(setting.level);               // the same level; also sets dirty
}

static void rx_seen(void)                 // the settings as now: changes are found against them
{
  rx.f = get_sweep_frequency(ST_CENTER);
  rx.mo = setting.modulation;
  rx.dev = setting.modulation_deviation_div100;
  rx.depth = setting.modulation_depth_x100;
  rx.gain = setting.external_gain;
  rx.level = setting.level;
  rx.mute = setting.mute;
}

// Every pass of the sweep loop.
static void rx_check(void)
{
  // Left some other way (a USB mode or menu command): RF off, nothing else is touched.
  if (setting.mode != M_GENLOW || menu_current_level < 2 || menu_stack[2] != menu_toolkit_rx) {
    setting.mute = true;
    dirty = true;
    rx.on = false;
    hc.state = HC_OFF;
    return;
  }
  if (ui_mode == UI_NORMAL) {             // a touch beside the menu closed it: open it again
    ui_mode_menu();
    hc.full = true;
  }
  // Frequency, modulation or EXT GAIN changed (here or over USB): RF off, results cleared.
  if (get_sweep_frequency(ST_CENTER) != rx.f || setting.modulation != rx.mo
      || setting.modulation_deviation_div100 != rx.dev || setting.modulation_depth_x100 != rx.depth
      || setting.external_gain != rx.gain) {
    rx_off();                             // and the output path of the new frequency
    if (rx.have)
      rx.note = "Results cleared: setup changed.";
    rx.have = 0;
    rx_seen();
    hc.full = hc.menu_dirty = true;
  }
  if (setting.level != rx.level || setting.mute != rx.mute) {
    rx_seen();
    hc.dirty = hc.menu_dirty = true;
  }
}

// RMS voltage across 50 ohm, as receiver data sheets give it ("0.25 uV").
static void rx_uv(char *buf, int size, float dbm)
{
  const float uv = rc_volt(dbm) * 1e6f;
  if (uv < 1000.0f)
    tk_f(buf, size, "%.2f uV", uv);
  else
    tk_f(buf, size, "%.2f mV", uv / 1000.0f);
}


static void rx_draw(void)
{
  char buf[72], o1[20];
  const float g = setting.external_gain, radio = rx_radio(), out = get_level();
  hc_format_freq(o1, sizeof o1, get_sweep_frequency(ST_CENTER), " MHz");
  plot_printf(buf, sizeof buf, "%s   %s", o1, rx_mods[rx.mod].text);
  hc_line(SH_INFO_Y, LCD_FG_COLOR, buf, 1);
  // The level at the radio, big: grey while RF is off
  tk_f(buf, sizeof buf, "%.1f", radio);
  sh_number(0, SH_NUM_R + 4, SH_BIG_Y, setting.mute ? LCD_DARK_GREY : LCD_FG_COLOR, buf, 2);
  hc_text(SH_NUM_R + 10, SH_BIG_Y + 26, LCD_FG_COLOR, "dBm");
  hc_small(SH_NUM_R + 10, SH_BIG_Y + 6, LCD_DARK_GREY, "nominal, at the radio");
  rx_uv(o1, sizeof o1, radio);
  plot_printf(buf, sizeof buf, "%s across 50 ohm", o1);
  hc_line(RX_UV_Y, LCD_FG_COLOR, buf, 1);
  // The generator output and the attenuator, then the step and the reachable range at the radio
  const char *name = tkp_identity();
  plot_printf(buf, sizeof buf, "Generator output %.1f dBm, %s %+.1f dB", out, name ? name : "EXT GAIN", g);
  hc_line(RX_OUT_Y, LCD_DARK_GREY, buf, 0);
  const bool limit = out <= level_min() + 0.05f || out >= level_max() - 0.05f;
  plot_printf(buf, sizeof buf, "Step %s dB   range %.1f .. %.1f dBm at the radio%s", rx_step_text[rx.step],
              level_min() + g, level_max() + g, limit ? "  LIMIT" : "");
  hc_line(RX_RANGE_Y, limit ? LCD_TRACE_1_COLOR : LCD_DARK_GREY, buf, 0);
  // Recorded results (MARK)
  hc_line(RX_HEAD_Y, rx.note ? LCD_TRACE_1_COLOR : LCD_DARK_GREY,
          rx.note ? rx.note : "Nominal at the radio. meter: measured; ear, seen: judged", 0);
  static const char * const label[RX_RESULTS] = { NULL, "Sq. opens", "Sq. closes", "MDS" };
  for (int k = 0; k < RX_RESULTS; k++) {
    const int y = RX_ROW_Y + k * RX_ROW_H;
    const bool have = rx.have & (1 << k);
    const uint16_t fg = have ? LCD_FG_COLOR : LCD_DARK_GREY;
    hc_put(8, y, fg, k ? label[k] : rx.mod ? "12 dB SINAD" : "10 dB S/N", 1, RX_COL_LEVEL);
    if (!have) {
      hc_put(RX_COL_LEVEL, y, fg, "--", 1, HC_W);
      continue;
    }
    tk_f(buf, sizeof buf, "%.1f dBm", rx.mark[k]);
    hc_put(RX_COL_LEVEL, y, fg, buf, 1, RX_COL_UV);
    rx_uv(buf, sizeof buf, rx.mark[k]);
    hc_put(RX_COL_UV, y, fg, buf, 1, RX_COL_HOW);
    // How it was found: measured on a meter (white), or a threshold judged by ear or seen on the
    // radio (grey): a subjective threshold is never shown as a measurement
    const bool meter = k == 0 && rx.meter;
    hc_put(RX_COL_HOW, y + 2, meter ? LCD_FG_COLOR : LCD_DARK_GREY,
           meter ? "meter" : k == 1 || k == 2 ? "seen" : "by ear", 0, HC_W);
  }
  // Warnings: the output cannot take transmit power; leakage; what the levels are
  hc_foot(0, LCD_TRACE_1_COLOR, "Never key the radio: TX power would hit the tinySA.");
  hc_foot(1, LCD_DARK_GREY, "Leak check: cable off, the radio must not hear it.");
  hc_foot(2, LCD_DARK_GREY, "Calculated levels, not a verified RF level.");
}

// Home screen row: generator mode with RF off, EXTERNAL GAIN cleared (as the other pages),
// the last frequency and modulation, -73 dBm (S9) at the radio to start from.
static UI_FUNCTION_CALLBACK(menu_toolkit_rx_cb)
{
  (void)item;
  (void)data;
  sh.on = sp.on = false;
  dc_stop(NULL);
  dc.phase = DC_OFF;
  reset_settings(M_GENLOW);               // RF off (upstream mutes on every mode change)
  setting.mute = true;
  set_external_gain(0.0);
  set_sweep_frequency(ST_CW, rx.f);
  rx_mod_apply();
  set_level(rx.level);                    // the last generator output level (first: -73 dBm, S9)
  rx.on = true;
  rx.have = 0;
  rx.note = NULL;
  rx_seen();
  hc.shown = false;
  hc_set_state(HC_MEASURE);
  tk_last = TK_T_RX;
  tk_bk_save();
  toolkit_goto(2, menu_toolkit_rx);
}

enum { RX_B_RF, RX_B_DOWN, RX_B_UP, RX_B_STEP, RX_B_LEVEL, RX_B_FREQ, RX_B_MOD, RX_B_MARK };

static UI_FUNCTION_ADV_CALLBACK(menu_rx_acb)
{
  (void)item;
  static const char * const label[] = { "RF ON", "LEVEL\n-%s dB", "LEVEL\n+%s dB", "STEP\n%s dB",
                                        "LEVEL\nTYPE", "FREQ", "MOD\n%s", "MARK\nRESULT" };
  const int step = rx_step_db[rx.step];
  if (b) {
    if (data == RX_B_RF)
      b->icon = setting.mute ? BUTTON_ICON_NOCHECK : BUTTON_ICON_CHECK;
    plot_printf(b->text, sizeof b->text, label[data],
                data == RX_B_MOD ? rx_mods[rx.mod].label : rx_step_text[rx.step]);
    return;
  }
  switch (data) {
  case RX_B_RF:                           // the only way RF goes on
    setting.mute = !setting.mute;
    dirty = true;
    break;
  case RX_B_DOWN:                         // level steps keep RF as it is
  case RX_B_UP:
    set_level(rx_radio() + (data == RX_B_UP ? step : -step) - setting.external_gain);
    break;
  case RX_B_STEP:
    rx.step = (rx.step + 1) % 3;
    break;
  case RX_B_LEVEL:                        // upstream's keypad: level at the radio (minus EXT GAIN)
    kp_help_text = "Level at the radio";
    ui_mode_keypad(KM_LOWOUTLEVEL);
    ui_mode_menu();
    hc.full = true;
    break;
  case RX_B_FREQ:                         // RF off first: no signal on a frequency not chosen
  case RX_B_MOD:
    rx_off();                             // before the keypad opens or the modulation changes
    if (data == RX_B_MOD) {
      rx.mod = (rx.mod + 1) % 4;
      rx_mod_apply();
      break;
    }
    kp_help_text = "Test frequency";
    ui_mode_keypad(KM_CENTER);
    ui_mode_menu();
    hc.full = true;
    break;
  default:
    menu_push_submenu(menu_rx_mark);
    return;
  }
  hc.dirty = hc.menu_dirty = true;
}

// MARK: the level now becomes a result. Only with RF on: a level without a signal means nothing.
static UI_FUNCTION_ADV_CALLBACK(menu_rx_mark_acb)
{
  (void)item;
  static const char * const label[] = { "%s\nMETER", "%s\nBY EAR", "SQUELCH\nOPENS",
                                        "SQUELCH\nCLOSES", "MDS", "CLEAR\nRESULTS" };
  if (b) {
    plot_printf(b->text, sizeof b->text, label[data], rx.mod ? "12dB SINAD" : "10dB S/N");
    return;
  }
  if (data == 5) {
    rx.have = 0;
    rx.note = NULL;
  } else if (setting.mute) {
    drawMessageBox("Not marked", "RF is off", 1500);
  } else {
    const int k = data ? data - 1 : 0;    // METER and BY EAR are both the first result
    rx.mark[k] = rx_radio();
    rx.have |= 1 << k;
    if (k == 0)
      rx.meter = data == 0;
    rx.note = NULL;
  }
  menu_move_back(false);
  hc.full = hc.menu_dirty = true;
}

static const menuitem_t menu_rx_mark[] = {
  { MT_TITLE,        0, "MARK",          NULL },
  { MT_ADV_CALLBACK, 0, MT_CUSTOM_LABEL, menu_rx_mark_acb },
  { MT_ADV_CALLBACK, 1, MT_CUSTOM_LABEL, menu_rx_mark_acb },
  { MT_ADV_CALLBACK, 2, MT_CUSTOM_LABEL, menu_rx_mark_acb },
  { MT_ADV_CALLBACK, 3, MT_CUSTOM_LABEL, menu_rx_mark_acb },
  { MT_ADV_CALLBACK, 4, MT_CUSTOM_LABEL, menu_rx_mark_acb },
  { MT_ADV_CALLBACK, 5, MT_CUSTOM_LABEL, menu_rx_mark_acb },
  { MT_CANCEL,       0, S_LARROW" BACK", NULL },
  { MT_NONE,         0, NULL, NULL }  // sentinel
};

static const menuitem_t menu_toolkit_rx[] = {
  { MT_TITLE,        0,          "RX TEST",       NULL },
  { MT_ADV_CALLBACK, RX_B_RF,    MT_CUSTOM_LABEL, menu_rx_acb },
  { MT_ADV_CALLBACK, RX_B_DOWN,  MT_CUSTOM_LABEL, menu_rx_acb },
  { MT_ADV_CALLBACK, RX_B_UP,    MT_CUSTOM_LABEL, menu_rx_acb },
  { MT_ADV_CALLBACK, RX_B_STEP,  MT_CUSTOM_LABEL, menu_rx_acb },
  { MT_ADV_CALLBACK, RX_B_LEVEL, MT_CUSTOM_LABEL, menu_rx_acb },
  { MT_ADV_CALLBACK, RX_B_FREQ,  MT_CUSTOM_LABEL, menu_rx_acb },
  { MT_ADV_CALLBACK, RX_B_MOD,   MT_CUSTOM_LABEL, menu_rx_acb },
  { MT_ADV_CALLBACK, RX_B_MARK,  MT_CUSTOM_LABEL, menu_rx_acb },
  { MT_ADV_CALLBACK, 0,          MT_CUSTOM_LABEL, menu_hc_gain_acb },
  { MT_CALLBACK,     0,          "TOOLKIT\nHOME", menu_hc_home_cb },
  { MT_NONE,         0,          NULL, NULL }  // sentinel
};

// ==============================================================================================
// Attenuator profiles: screens. Toolkit home > Attenuator Profiles lists the 8 slots; a slot opens
// its edit screen (name, loss, delete, save). EXT GAIN in Harmonic Check / Spectral Purity picks
// one (menu_tkp_pick). The loss is positive here; it is applied as EXT GAIN = -loss.

static uint8_t tkp_edit;                  // slot on the edit screen
static const menuitem_t menu_tkp_edit[];
static const menuitem_t menu_tkp_list[];

static void tkp_row(ui_button_t *b, int k, bool gain)
{
  const tkp_profile_t *p = &tkp.p[k];
  if (p->name[0])
    plot_printf(b->text, sizeof b->text, gain ? "%d  %s  EXT GAIN %+.1f" : "%d  %s   loss %.1f dB",   // 31 characters at most
                k + 1, p->name, gain ? -p->loss : p->loss);
  else {
    plot_printf(b->text, sizeof b->text, "%d  (empty)", k + 1);
    b->fg = LCD_DARK_GREY;
  }
}

static UI_FUNCTION_ADV_CALLBACK(menu_tkp_list_acb)
{
  (void)item;
  if (b) {
    tkp_row(b, data, false);
    return;
  }
  tkp_edit = data;
  menu_push_submenu(menu_tkp_edit);
}

static UI_FUNCTION_ADV_CALLBACK(menu_tkp_title_acb)
{
  (void)item;
  (void)data;
  if (b)
    plot_printf(b->text, sizeof b->text, tkp_dirty ? "ATTENUATOR PROFILES (not saved)" : "ATTENUATOR PROFILES");
}

enum { TKP_E_TITLE, TKP_E_NAME, TKP_E_LOSS, TKP_E_DELETE, TKP_E_SAVE };

static UI_FUNCTION_ADV_CALLBACK(menu_tkp_edit_acb)
{
  (void)item;
  tkp_profile_t *p = &tkp.p[tkp_edit];
  if (b) {
    switch (data) {
    case TKP_E_TITLE:  plot_printf(b->text, sizeof b->text, "PROFILE %d", tkp_edit + 1); break;
    case TKP_E_NAME:   plot_printf(b->text, sizeof b->text, "Name   %s", p->name[0] ? p->name : "(set a name)"); break;
    case TKP_E_LOSS:   plot_printf(b->text, sizeof b->text, "Loss %.1f dB (EXT GAIN %+.1f)", p->loss, -p->loss); break;
    case TKP_E_DELETE: tk_label(b, "Delete this profile"); break;
    default:
      tk_label(b, tkp_dirty ? "SAVE all profiles (not saved)" : "Save all profiles");
      if (tkp_dirty) b->fg = LCD_TRACE_2_COLOR;
      break;
    }
    return;
  }
  switch (data) {
  case TKP_E_NAME:
    // Text keypad, starting from the present name. It returns with kp_buf empty when cancelled
    // (ENTER or backspace on an empty input), so a non-empty kp_buf is the new name.
    ui_preset_keypad_text(p->name, strlen(p->name));
    kp_help_text = "Profile name";
    ui_mode_keypad(KM_TK_NAME);
    if (kp_buf[0]) {
      plot_printf(p->name, TKP_NAME_LEN, "%s", kp_buf);
      tkp_dirty = true;
    }
    break;
  case TKP_E_LOSS:
    uistat.value = NAN;                   // stays NaN when the keypad is cancelled
    kp_help_text = "Attenuator loss, dB (positive)";
    ui_mode_keypad(KM_TK_LOSS);
    if (uistat.value >= 0.0f && uistat.value <= 100.0f) {   // NaN fails both
      p->loss = uistat.value;
      tkp_dirty = true;
    }
    break;
  case TKP_E_DELETE:
    memset(p, 0, sizeof *p);
    tkp_dirty = true;
    break;
  case TKP_E_SAVE:
    if (tkp_save())
      drawMessageBox("Profiles saved", "Written and read back OK", 1500);
    else
      drawMessageBox("SAVE FAILED", "Read back differs: not saved", 4000);
    break;
  }
  if (data != TKP_E_SAVE && tkp_active == tkp_edit)
    tkp_active = -1;                      // the applied profile was changed
  ui_mode_menu();                         // keypads and message boxes draw over the form
}

static UI_FUNCTION_CALLBACK(menu_tkp_open_cb)
{
  (void)item;
  (void)data;
  tkp_load();
  menu_push_submenu(menu_tkp_list);
}

static UI_FUNCTION_ADV_CALLBACK(menu_tkp_pick_acb)
{
  (void)item;
  if (b) {
    tkp_row(b, data, true);
    return;
  }
  if (!tkp.p[data].name[0])
    return;
  set_external_gain(-tkp.p[data].loss);
  tkp_active = data;
  tkp_active_gain = setting.external_gain;
  menu_move_back(false);
  hc.full = true;
}

static UI_FUNCTION_CALLBACK(menu_tkp_type_cb)
{
  (void)item;
  (void)data;
  menu_move_back(false);
  kp_help_text = "40 dB attenuator: -40";
  ui_mode_keypad(KM_EXT_GAIN);            // as LEVEL > EXT GAIN
  ui_mode_menu();
  hc.full = true;
}

#define TKP_LIST(k)  { MT_FORM | MT_ADV_CALLBACK, k, MT_CUSTOM_LABEL, menu_tkp_list_acb }
#define TKP_PICK(k)  { MT_FORM | MT_ADV_CALLBACK, k, MT_CUSTOM_LABEL, menu_tkp_pick_acb }
#define TKP_EDIT(d)  { MT_FORM | MT_ADV_CALLBACK, d, MT_CUSTOM_LABEL, menu_tkp_edit_acb }

static const menuitem_t menu_tkp_edit[] = {
  { MT_FORM | MT_TITLE, TKP_E_TITLE, MT_CUSTOM_LABEL, menu_tkp_edit_acb },
  TKP_EDIT(TKP_E_NAME), TKP_EDIT(TKP_E_LOSS), TKP_EDIT(TKP_E_DELETE), TKP_EDIT(TKP_E_SAVE),
  { MT_FORM | MT_CANCEL, 0, S_LARROW" BACK", NULL },
  { MT_FORM | MT_NONE, 0, NULL, NULL }
};

static const menuitem_t menu_tkp_list[] = {
  { MT_FORM | MT_TITLE, 0, MT_CUSTOM_LABEL, menu_tkp_title_acb },
  TKP_LIST(0), TKP_LIST(1), TKP_LIST(2), TKP_LIST(3),
  TKP_LIST(4), TKP_LIST(5), TKP_LIST(6), TKP_LIST(7),
  { MT_FORM | MT_CANCEL, 0, S_LARROW" BACK", NULL },
  { MT_FORM | MT_NONE, 0, NULL, NULL }
};

// EXT GAIN choice (10 rows: no room for a title)
static const menuitem_t menu_tkp_pick[] = {
  TKP_PICK(0), TKP_PICK(1), TKP_PICK(2), TKP_PICK(3),
  TKP_PICK(4), TKP_PICK(5), TKP_PICK(6), TKP_PICK(7),
  { MT_FORM | MT_CALLBACK, 0, "Type an EXT GAIN value", menu_tkp_type_cb },
  { MT_FORM | MT_CANCEL, 0, S_LARROW" BACK", NULL },
  { MT_FORM | MT_NONE, 0, NULL, NULL }
};

// ---- Startup and the RTC backup registers ------------------------------------------------------
// The STM32 has 16 backup registers in its RTC domain: RAM kept by the battery while the tinySA
// is switched off. Upstream's SAVE SETTINGS uses the first USED_BACKUP_SIZE (6); the Toolkit uses
// the 8 after them. Writing them wears nothing out, so they are rewritten on every pass while a
// Toolkit page runs: there is no "save at switch-off" (the tinySA cannot see it coming). Never
// stored: RF on, results, HOLD, a distortion check, EXT GAIN.
#define TK_BK_MAGIC   0xB1                // changes with the layout: an old layout is ignored

typedef union {
  uint32_t w[8];
  struct {
    uint32_t f[3];                        // tk_mem[] in 100 Hz
    uint32_t rx_f;                        // Receiver Test frequency, 100 Hz
    uint32_t sh_start_khz, sh_stop_khz;   // Signal Hunt BROAD range
    int16_t  rx_level_x10;                // Receiver Test generator output level, 0.1 dB
    uint8_t  magic, start, tool, band;
    uint8_t  bits;                        // sp.span 0-1, sh.broad 2, sh.zero 3, rx.mod 4-5, rx.step 6-7
    uint8_t  checksum;                    // last byte, over the bytes before it
  } d;
} tk_bk_t;
typedef char tk_bk_assert[sizeof(tk_bk_t) == 32 && USED_BACKUP_SIZE + 8 <= MAX_BACKUP_SIZE ? 1 : -1];

#define TK_BK_REG     ((volatile uint32_t *)&backup + USED_BACKUP_SIZE)

static uint8_t tk_bk_sum(const tk_bk_t *b)
{
  uint8_t c = 0xA5;
  for (unsigned i = 0; i < sizeof *b - 1; i++)
    c = (uint8_t)((c << 1 | c >> 7) ^ ((const uint8_t *)b)[i]);   // rotate and xor
  return c;
}

static void tk_bk_save(void)
{
  tk_bk_t b;
  for (int k = 0; k < 3; k++)
    b.d.f[k] = tk_mem[k];
  b.d.rx_f = (uint32_t)(rx.f / 100);
  b.d.sh_start_khz = (uint32_t)(sh.bstart / 1000);
  b.d.sh_stop_khz = (uint32_t)(sh.bstop / 1000);
  b.d.rx_level_x10 = (int16_t)(rx.level * 10.0f);
  b.d.magic = TK_BK_MAGIC;
  b.d.start = tk_start;
  b.d.tool = tk_last;
  b.d.band = toolkit_band;
  b.d.bits = sp.span | sh.broad << 2 | sh.zero << 3 | rx.mod << 4 | rx.step << 6;
  b.d.checksum = tk_bk_sum(&b);
  for (int i = 0; i < 8; i++)
    TK_BK_REG[i] = b.w[i];
}

// Called once by main() before the sweep thread starts, so before anything reaches the hardware:
// setup_sa() left the radio receiving, and only sweep() makes the hardware follow setting.
void toolkit_startup(bool reset)
{
  // RF off first, whatever follows (Classic included): a startup preset saved with the generator
  // on, restored in the same mode by upstream's SAVE SETTINGS, would otherwise transmit.
  setting.mute = true;
  tk_bk_t b;
  for (int i = 0; i < 8; i++)
    b.w[i] = TK_BK_REG[i];
  const bool ok = !reset && b.d.magic == TK_BK_MAGIC && b.d.checksum == tk_bk_sum(&b);
  if (ok)
    tk_start = b.d.start % 3;
  if (tk_start == TK_START_CLASSIC)
    return;                               // the classic screen, as upstream left it
  int tool = TK_T_NONE;
  if (ok && !(config._mode & _MODE_DONT_SAVE_STATE)) {   // upstream's SAVE SETTINGS rules both
    for (int k = 0; k < 3; k++)
      tk_mem[k] = b.d.f[k];
    if (b.d.rx_f)
      rx.f = b.d.rx_f * (freq_t)100;
    rx.level = b.d.rx_level_x10 / 10.0f;
    if (b.d.sh_start_khz < b.d.sh_stop_khz) {
      sh.bstart = b.d.sh_start_khz * (freq_t)1000;
      sh.bstop = b.d.sh_stop_khz * (freq_t)1000;
      sh.name = "Custom";
      for (int k = 0; k <= TB_AIR; k++)   // a band range gets its band's name back
        if (toolkit_bands[k].start_khz == b.d.sh_start_khz && toolkit_bands[k].stop_khz == b.d.sh_stop_khz)
          sh.name = toolkit_bands[k].name;
    }
    if (b.d.band <= TB_AIR)
      toolkit_band = b.d.band;
    sp.span = (b.d.bits & 3) % 3;
    sh.broad = (b.d.bits >> 2) & 1;
    sh.zero = (b.d.bits >> 3) & 1;
    rx.mod = (b.d.bits >> 4) & 3;
    rx.step = (b.d.bits >> 6) % 3;
    tk_last = b.d.tool;
    if (tk_start == TK_START_LAST)
      tool = tk_last;
  }
  if (MODE_OUTPUT(setting.mode))          // as the TOOLKIT button: no generator mode underneath
    set_mode(M_LOW);
  set_external_gain(0.0);                 // the Toolkit never starts with an EXT GAIN correction
  toolkit_goto(1, menu_toolkit);
  switch (tool) {                         // each tool's own entry: RF off, fresh measurement
  case TK_T_BAND: toolkit_band_scan(toolkit_band); break;
  case TK_T_HARM:
  case TK_T_PUR:  menu_toolkit_harm_cb(0, tool == TK_T_PUR); break;
  case TK_T_HUNT: menu_toolkit_hunt_cb(0, 0); break;
  case TK_T_RX:
    menu_toolkit_rx_cb(0, 0);
    // With modulation, sweep() of a generator repeats until the user does something, and only after
    // it does toolkit_process() draw the page: the Toolkit home stayed on the screen. A request
    // that is already waiting ends the first sweep (RF is off by then); ui_process() clears it.
    operation_requested |= OP_LEVER;
    break;
  }
}

// Home screen row: the startup screen, cycled by a touch, kept in the backup registers.
static UI_FUNCTION_ADV_CALLBACK(menu_tk_start_acb)
{
  (void)item;
  (void)data;
  static const char * const label[] = { "Start with: Toolkit Home", "Start with: Classic analyzer",
                                        "Start with: Last tool" };
  if (b) {
    tk_label(b, label[tk_start]);
    return;
  }
  tk_start = (tk_start + 1) % 3;
  tk_bk_save();
  draw_menu();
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
  { MT_FORM | MT_TITLE,   0, "BANDS (receive only)", NULL },
  { MT_FORM | MT_SUBMENU, 0, "HF bands        "S_RARROW, menu_toolkit_hf },
  TOOLKIT_BAND(TB_6M),
  TOOLKIT_BAND(TB_2M),
  TOOLKIT_BAND(TB_125CM),
  TOOLKIT_BAND(TB_70CM),
  TOOLKIT_BAND(TB_23CM),
  { MT_FORM | MT_SUBMENU, 0, "Marine, WX, GMRS, Air "S_RARROW, menu_toolkit_services },
  { MT_FORM | MT_NONE,    0, NULL, menu_back }
};

// Home screen. New tools are added as rows here (at most 7 tools besides the title, the startup
// row and BACK: 10 rows fill the screen; more tools go into group submenus as the bands do).
static const menuitem_t menu_toolkit[] = {
  { MT_FORM | MT_TITLE,   0, "tinySA Toolkit " TOOLKIT_VERSION, NULL },
  { MT_FORM | MT_SUBMENU, 0, "Band Scan       "S_RARROW, menu_toolkit_bands },
  { MT_FORM | MT_CALLBACK, 0, "Harmonic Check  "S_RARROW, menu_toolkit_harm_cb },
  { MT_FORM | MT_CALLBACK, 1, "Spectral Purity "S_RARROW, menu_toolkit_harm_cb },
  { MT_FORM | MT_SUBMENU, 0, "RF Calculator   "S_RARROW, menu_toolkit_calc },
  { MT_FORM | MT_CALLBACK, 0, "Attenuator Profiles "S_RARROW, menu_tkp_open_cb },
  { MT_FORM | MT_CALLBACK, 0, "Signal Hunt     "S_RARROW, menu_toolkit_hunt_cb },
  { MT_FORM | MT_CALLBACK, 0, "Receiver Test   "S_RARROW, menu_toolkit_rx_cb },
  { MT_FORM | MT_ADV_CALLBACK, 0, MT_CUSTOM_LABEL, menu_tk_start_acb },
  { MT_FORM | MT_CANCEL,  0, S_LARROW" Classic analyzer", NULL },
  { MT_FORM | MT_NONE,    0, NULL, NULL }  // sentinel
};

// Side menu while a band is shown (normal menu buttons at the right, the sweep stays visible).
static const menuitem_t menu_toolkit_scan[] = {
  { MT_TITLE,    0, MT_CUSTOM_LABEL,     menu_toolkit_scan_title_acb },
  { MT_CANCEL,   0, S_LARROW" BANDS",     NULL },
  { MT_CALLBACK, 0, "TOOLKIT\nHOME",      menu_toolkit_home_cb },
  { MT_NONE,     0, NULL, NULL }  // sentinel
};
