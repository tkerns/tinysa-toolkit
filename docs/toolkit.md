# Toolkit screens

The Toolkit is a set of task oriented screens on top of the unchanged tinySA firmware: you pick
what you want to measure, the firmware sets up the spectrum analyzer for it. The classic
interface stays complete and unchanged.

## Navigation

```
Classic main menu (level 0)          MODE screen
  ... MODE, TOOLKIT  ───────┐          ... Calibration Output, tinySA Toolkit ──┐
                            v                                                   v
                 Toolkit home (level 1, full screen)
                   tinySA Toolkit 0.2.0
                   Band Scan  >
                   < Classic analyzer            -> classic main menu
                            |
                 Band Scan (receive only)
                   HF bands  >   ->  HF bands: All HF, 160m .. 30m, 20m - 10m >
                   6m, 2m, 1.25m, 70cm, 23cm
                   Marine, WX, GMRS, Air  >
                   < BACK
                            |  select a band
                 Sweep, full screen. Touch or jog press opens the side menu:
                   <band name>
                   < BANDS        -> the band list it came from
                   TOOLKIT HOME   -> Toolkit home
                   CLASSIC MENU   -> classic main menu, everything as upstream from there
```

- Touch and the jog switch work everywhere (the upstream menu code handles both).
- **TOOLKIT** is the last button of the classic main menu, **tinySA Toolkit** the last row of the
  MODE screen. Both are added at the end, so the numbers of the existing buttons, which the USB
  `menu` command uses (`menu 3` = FREQUENCY), do not change.
- From the signal generator (via MODE), entering the Toolkit switches to spectrum analyzer mode
  first, as MODE > Spectrum Analyzer does: the generator output and the calibration output go off.
- Startup is unchanged: the tinySA starts in the classic interface.

## Band Scan

Selecting a band:

1. Refuses a band above 800 MHz (23cm) when ULTRA mode is off, with the message
   "CONFIG > MORE > ENABLE ULTRA". Nothing is changed in that case.
2. Loads the defaults, as PRESET > LOAD DEFAULTS (`reset_settings(M_LOW)`): spectrum analyzer
   low input mode (generator muted), auto RBW, auto attenuation, auto reference level, traces,
   markers, averaging and limits reset, LO output off. Saved presets, the startup preset, the
   configuration and the calibration are not changed.
3. Switches the calibration output off (as LOAD DEFAULTS).
4. Sets EXTERNAL GAIN to 0 dB. Upstream's `reset_settings()` keeps the external gain (the reset is
   commented out in `sa_core.c`), so without this an attenuator correction entered for an earlier
   measurement would silently shift every level. Enter it again (LEVEL > EXTERNAL GAIN) when an
   attenuator is used.
5. Sets START and STOP to the band.

With ULTRA mode on, `reset_settings()` computes the frequency limit (`update_min_max_freq()`) for
ULTRA mode before the band is set, so the 23cm stop frequency of 1300 MHz is accepted. It sets
STOP to 800 MHz itself, which the band then replaces.

The ranges are receive scan ranges for the spectrum analyzer only. They are not a statement of
authorised transmit frequencies (privileges depend on licence class and segment), and the
Toolkit never uses them for the signal generator.

| Preset | Scan range | Basis (US) |
|---|---|---|
| All HF | 1.8 - 30 MHz | |
| 160m | 1.8 - 2.0 MHz | 47 CFR 97.301 |
| 80m | 3.5 - 4.0 MHz | 97.301 (80m and 75m) |
| 60m | 5.33 - 5.41 MHz | 97.301 lists 5.3515 - 5.3665 MHz (amended Jan 2026); the range also covers the older five channels 5.3305 - 5.4065 |
| 40m | 7.0 - 7.3 MHz | 97.301 |
| 30m | 10.1 - 10.15 MHz | 97.301 |
| 20m | 14.0 - 14.35 MHz | 97.301 |
| 17m | 18.068 - 18.168 MHz | 97.301 |
| 15m | 21.0 - 21.45 MHz | 97.301 |
| 12m | 24.89 - 24.99 MHz | 97.301 |
| 10m | 28.0 - 29.7 MHz | 97.301 |
| 6m | 50 - 54 MHz | 97.301(a) |
| 2m | 144 - 148 MHz | 97.301(a) |
| 1.25m | 222 - 225 MHz | 97.301(a); 219 - 220 MHz (point to point digital only) left out |
| 70cm | 420 - 450 MHz | 97.301(a) |
| 23cm | 1240 - 1300 MHz | 97.301(a); needs ULTRA mode |
| Marine VHF | 156.0 - 162.05 MHz | USCG NAVCEN channel table: 156.050 (ch 1A) to 162.025 (AIS 2) |
| NOAA Weather | 162.375 - 162.575 MHz | NWS: 7 channels 162.400 - 162.550, half a channel margin |
| GMRS | 462.5 - 467.75 MHz | 47 CFR 95.1763: 462.550 - 462.725 and 467.550 - 467.725 (repeater outputs and inputs) |
| Aviation (AM) | 118 - 137 MHz | FAA AC 90-50D: 118.000 - 136.975 MHz voice band |

Sources: https://www.law.cornell.edu/cfr/text/47/97.301 ,
https://www.ecfr.gov/current/title-47/chapter-I/subchapter-D/part-95/subpart-E/section-95.1763 ,
https://www.navcen.uscg.gov/us-vhf-channel-information , https://www.weather.gov/nwr ,
https://www.faa.gov/documentlibrary/media/advisory_circular/ac90-50d.pdf (checked 2026-12-19).

## How it is built

All Toolkit code is in `toolkit.c`, which `ui.c` `#include`s (as upstream does with
`vna_browser.c`), so it can use the menu system's static functions and variables. The changes to
upstream files are small:

| File | Change |
|---|---|
| `ui.c` | forward declarations of `menu_toolkit` and `menu_toolkit_acb`; a last row in `menu_mode` and `menu_top`; `#include "toolkit.c"` after `ui_mode_normal()`. All inside `#ifdef TOOLKIT_VERSION`, so the original tinySA (F072) build is unchanged |
| `Makefile` | `TOOLKIT_VERSION = 0.2.0` |

The screens are ordinary upstream menus (`menuitem_t` tables in flash). `MT_FORM` rows are drawn
as full width buttons, 32 pixels high, at most 10 rows on a screen including the title and BACK;
that is why the HF bands are split over two screens and the services have their own screen.

A new tool is added as a row in `menu_toolkit[]` with its own menu table or callback in
`toolkit.c`. The home screen holds 8 tools besides the title and the BACK row; beyond that, tools
go into group screens as the bands do.

## Resources (0.2.0, against 0.1.0)

Clean builds (a `-dirty` build is 8 B larger: the longer version text).

| | 0.1.0 | 0.2.0 | Change |
|---|---|---|---|
| Firmware (`flash0`) | 212,532 B | 214,716 B | +2,184 B (30.3 KB still free) |
| `.text` (code) | 160,980 B | 161,428 B | +448 B |
| `.rodata` (menus, band table, text) | 43,892 B | 45,628 B | +1,736 B |
| `.data` + `.bss` (RAM) | 34,148 B | 34,148 B | 0 (the 1 byte `toolkit_band` fits in alignment padding) |
| Compiler warnings | 8 | 8 | 0 |

Stack: the largest new frame is `menu_toolkit_band_acb`, 24 bytes. A band selection runs
`menu_invoke` (24) -> `menu_toolkit_band_acb` (24) -> `reset_settings` (40) or `drawMessageBox` (80),
the same depth as upstream's own LOAD DEFAULTS button, in the same (sweep) thread.
