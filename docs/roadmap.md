# Roadmap

A living checklist of the Toolkit features. Update it with every milestone and every bench test.

Status levels, each one includes the ones before it:

- **Planned**: agreed as a goal; feasibility still to be evaluated against the hardware and the
  existing firmware (upstream already has several of these as MEASURE modes: reuse first).
- **Implemented**: in a commit, builds with the pinned toolchain, no new warnings.
- **Bench-tested**: Tom ran it on the tinySA Ultra and it works as intended (functional test).
- **Validated**: its measurements checked against a reference (IFR 1600 or known attenuators) over
  the intended range, with the accuracy and limits written down in `docs/toolkit.md`. For a
  feature that measures nothing (navigation, version text), every check of its test list done.

| Feature | Version | Status | Notes |
|---|---|---|---|
| Reproducible build of the official firmware | (baseline) | Validated | byte-identical to `tinySA4_v1.4-354-gd17726a`, re-checked every milestone |
| Flash optimization (no functional change) | 0.7.1 | Implemented | -764 B: shared float formatting, band table in kHz, table labels, footer helper (`docs/toolkit.md`). To regression-test every page |
| Version identification | 0.1.0 | Bench-tested | VERSION screen, `info`, tinySA-App, 14 self tests |
| Toolkit home screen and navigation | 0.2.0 | Bench-tested | open: generator -> Toolkit output off, `menu` numbers, row usability with gloves |
| Band Scan (amateur bands and services, receive only) | 0.2.0 | Bench-tested | open: EXT GAIN cleared, 23 cm with ULTRA on and off |
| Harmonic Check | 0.3.0 | Bench-tested | IFR 1600 146.520 MHz -30 dBm: read 146.5199 MHz, -30.3 dBm; -10 dB step followed; dBc stable with external attenuator changes. 0.8.7: steady with FM +/-5 kHz. Open: dBc against known harmonics, UHF and ULTRA range, fundamental switched off, `threads` |
| Analyzer distortion check (in Harmonic Check) | 0.4.0 | Bench-tested | IFR 1600 at 146.520 MHz, -30 dBm: fundamental 146.5199 MHz, -30.3 dBm; +10 dB internal step (6 to 16 dB), restore reported; H2 -28.3 dBc (+0.0 dB), H3 -44.4 dBc (+0.7 dB), H5 -55.6 dBc (+1.0 dB) stable; H4 inconclusive. CANCEL returned to live measurements. Open: independent verification of auto/manual restore, USB override, suspected-distortion case using a suitable controlled test |
| RF Calculator (dBm, W, V RMS at 50 ohm; attenuator arithmetic) | 0.4.0 | Bench-tested | Tom confirmed power, voltage and attenuation calculations: 0, +30, +50 and -60 dBm, reverse entry of 5 W, source +36.99 dBm with 40 or 70 dB loss and -30 dBm target. Open: keypad cancel, separate regression check of analyzer settings, unit entry/display edge cases |
| Repeater tools | | Planned | lightweight workflow, no new measurement: repeater output frequency and offset (standard by band, or typed), then rows that open the existing pages already set: output frequency and level (Signal Hunt), harmonics (Harmonic Check), spurious (Spectral Purity), deviation (FM deviation, when it exists), receiver sensitivity on the input frequency (Receiver Test). No results stored. Never with the transmitter keyed into the generator output. About 0.8-1.2 KB |
| RF power with external attenuation | | Planned | |
| Attenuator Profiles (8 named losses, picked with EXT GAIN) | 0.5.0 | Bench-tested | saving, persistence across a power cycle, selection, and clearing of the name on a manual EXT GAIN passed. Profiles survived the update to 0.6.0 (72f57ea). Not tested: `clearconfig` (it would erase the calibration). Deferred: power rating and warnings, SD import/export |
| Spectral Purity (close-in, 200 kHz / 2 MHz / 20 MHz) | 0.5.0 | Bench-tested | all three spans, carrier loss detected and recovered. IFR 1600 146.520 MHz -30 dBm: carrier -30.3 dBm; recurring peaks at -314.0 and -376.4 kHz, other peaks changed frequency between sweeps. Open: a known spur or sideband level against a reference, a second signal next to the carrier, clamped range. Peak persistence ("Seen n/5") 0.6.0: identifies recurring peaks; displayed peaks sometimes showed 0/5: fixed in 388f697 (every peak of a sweep gets an entry; Seen counts this sweep, so a shown peak is 1/5 or more), regression test passed |
| FM deviation, live | | Planned | slope detection beside the carrier. Experiments 1 and 3 (2026-12-21) make it look feasible: 9.2 dB swing at +/-5 kHz, 9.0 expected; same swing at 3 kHz audio and at -50 dBm. Noise on the slope is low (Result 7). Traces with known FM (Result 8): 2.4 for 2.5 kHz, 4.9-5.1 for 5 kHz, about 7 % lower at 3 kHz audio. The calculation is written and tested on the PC with these traces (`toolkit_fm.c`, `tools/fm-test`), not in the firmware; both sides with FM only simulated. **Known limitation:** a level change between the two sides reads as carrier offset, 1.1 kHz for 2 dB, with status OK; planned remedy: alternating sweeps with a stability check. Next: traces of both sides and of AM. Whole tool about 3.5-4.5 KB. Accuracy and speech not established. Design, risks and steps: `docs/fm-deviation-plan.md` |
| FM deviation, Bessel test tone | | Planned | possible precision test, separate from live deviation. Experiment 5: nulls at +/-2.4 and +/-5.5 kHz seen, about -34 dB. Method: line fit with a known test tone: narrow sweep, levels of the carrier and sidebands at n x tone frequency, modulation index fitted to the Bessel functions (computed, no table), deviation = index x tone. Shows carrier null points as a cross-check. Upstream MEASURE > FM (-3 dB width) only as a coarse estimate. Single sine tone only, not voice. About 1.5-2 KB. Can be tried first with no code: IFR FM 1 kHz tone, +/-2.405 kHz: the carrier must vanish |
| CTCSS frequency and deviation | | Planned | no FM demodulator: slope detection (tune 1-2 kHz off the carrier, the RBW filter skirt turns FM into level changes) in zero span, 450 points over 0.5 s = 900 samples/s, tone period from interpolated zero crossings. Frequency possibly good enough to name the tone (adjacent tones 2.4-3.5 Hz apart); deviation would need the filter slope calibrated, likely unreliable. Experiment 4 (2026-12-21): 67.0, 69.3, 100.0 and 250.3 Hz visible at +/-0.6 kHz, about 1 dB swing. Naming the tone, false detections and operation with voice untested; sampling at 900 a second would alias voice onto the tones, see `docs/fm-deviation-plan.md`. After FM deviation. About 1.5-2 KB for frequency only |
| Receiver Test: receiver sensitivity (12 dB SINAD / 10 dB S/N, squelch opens and closes, MDS) | 0.7.0 | Bench-tested | upstream's low output generator; nominal level at the radio with EXT GAIN profiles, in dBm and uV across 50 ohm; results marked as measured (meter) or judged (by ear, seen). Bench test (7b6f164, IFR 1600): RF off on entry, RF ON/OFF, muting on frequency, modulation, profile changes and on leaving passed; level stepping, profile selection, dBm/uV values, recording and clearing results passed. See the 0.7.0 record. Open: absolute output level accuracy, modulation accuracy, leakage, real receiver sensitivity measurements against the IFR generator |
| Signal Hunt NARROW (one signal: big level, bar, peak hold, from peak, tone, optional zero span) | 0.6.0 | Bench-tested | bench test 1 (72f57ea) passed (IFR 1600): narrowband level tracking; zero span steady -39.8 dBm with the IFR at -40 dBm; HOLD/RUN; tone pitch follows the level. Found: screen flicker (zero span worst); noise peaks taken as the signal (false detections, short tones); with the IFR off the tracked frequency wandered 146.520 -> 146.542 MHz and the returning signal was not found again without typing the frequency. Fixed for the retest: no flicker (values drawn over the old ones, no per-sweep full redraw in zero span), a level only after 3 consistent detections in a row, the search reference moves only with a confirmed signal. Bench test 2 (388f697): the regression tests of the fixes passed; one brief false tone was observed with the carrier off (confirmation reduces false detections, it cannot rule them out). Deferred: LISTEN, trend graph |
| Signal Hunt BROAD (median noise density in dBm/Hz over a band or custom range, recurring peaks) | 0.6.0 | Bench-tested | passed: responds to HF noise near computers and power supplies. Open: terminated input (reading near the analyzer's own floor), custom range entry and cancel. An estimate, not total noise power |
| Occupied bandwidth | | Planned | upstream MEASURE > WIDTH (M_WIDTH) as a Toolkit page; about 1-1.5 KB |
| Adjacent channel power | | Planned | upstream MEASURE > CHANNEL POWER (M_CP) as a Toolkit page; about 1.2-1.8 KB |
| Receiver Test: name of the result by ear | | Planned | see "Receiver Test: plans" below. A few text changes, with the next change to that page |
| Receiver Test: wizards | | Planned | see "Receiver Test: plans" below. After FM deviation and CTCSS, only if flash is left |
| Receiver Test: validation against the IFR 1600 | | Planned | `docs/receiver-sensitivity-validation.md`, with recordings of real receivers at 10, 12 and 14 dB SINAD, and listening tests with several operators. The user guide `docs/user-guide/test-a-receiver.md` stays marked "bench validation pending" until then. No firmware change |
| Simplified RF generator | 0.7.0 | Bench-tested | the Receiver Test page without MARK: frequency, level at the radio, CW / FM 3k / FM 1.5k / AM 30%, explicit RF ON. All four presets give recognizable signals; frequency +40-60 Hz at 146.520 MHz; FM deviation unsteady with 9-12 % distortion, CW 270 Hz residual deviation, AM 30 % reads 24-26 % (same behavior with the classic generator). Open: level and modulation accuracy |
| Better touch navigation (tile interface) | | Planned | decided after more use of the form rows |
| Smooth digits | 0.8.3 | Bench-tested | big readings of Signal Hunt, edges calculated from the keypad digits (`docs/toolkit.md`). +320 B. Tom on the device (2026-12-21): the digits look nice; Signal Hunt zero span passed with 0.8.4. Open: stack headroom (`threads`) |
| PULSE CAL and trigger EXTERNAL left out | 0.8.2 | Implemented | frees 4,560 B (`docs/toolkit.md`). To test: 14 self tests, TRIGGER menu (AUTO, NORMAL, SINGLE in zero span), AUTO SAVE and INTERNALS in their new places, Signal Hunt tone and LISTEN |
| Toolkit visual style | 0.8.4 | Bench-tested | Signal Hunt since 0.8.1, all Toolkit screens, their keypads and message boxes since 0.8.4 (+136 B; the spectrum and the classic interface keep their colours): charcoal, teal and off-white, flat buttons, warning colours for warnings only, big readings in the keypad digits (`docs/toolkit.md`). +264 B. Tested on the device by Tom (2026-12-21): number keypads, also the moved keys m, u, n and ENTER; the display transitions tested with 0.8.4 passed. Found: DIST CHECK and RESET PEAK stayed grey while usable, fixed in 0.8.5, passed. Open: readability in sunlight, screenshots |
| Startup & Session Memory | 0.8.0 | Bench-tested | startup screen Toolkit Home (default), Classic or Last Tool ("Start with" row on the home screen); each tool keeps its settings between tools; last tool and its settings kept across power cycles in the RTC backup registers, no flash writes. RF always starts off. Never restored: RF on, results, HOLD, a distortion check, EXT GAIN. +1,096 B flash, +24 B RAM. Bench test with 0.8.4: Signal Hunt came back with its page and frequency; Receiver Test kept its frequency and RF stayed off, but the Toolkit home was shown: fixed in 0.8.5, passed with FM 3k, AM 30 % and CW. RF off at startup seen on the IFR for Receiver Test as Last tool, and with 0.8.7 for the classic generator and a preset saved with RF ON |

## Flash budget (after 0.7.0, audit of 2026-12-20)

238,072 B used, 7,688 B free; the goal of at least 5 KiB (5,120 B) free leaves 2,568 B. The
Toolkit takes 25,580 B: about 17.3 KB code, 6.4 KB text, 1.9 KB menus and tables; RAM 664 B
(heap 4,472 B free), deepest stack path about 550 B of 1,224 B. The planned features need about
8-11 KB together, so they do not all fit.

After the 0.7.1 optimization: 237,308 B used, 8,452 B free, **3,332 B spendable** above the
5 KiB reserve. The savings were 764 B, not the 1.3-2 KB estimated: the labels were already
table-driven and small helpers do not pay at `-Og`. Further savings would mean shorter texts
(excluded for safety warnings) or removing features.

After 0.8.0 (Startup & Session Memory +1,096 B, display fixes +8 B): 238,412 B used, 7,348 B free, **2,228 B
spendable** above the 5 KiB reserve. With the 0.8.1 style prototype (+264 B): 238,676 B used,
7,084 B free, **1,964 B spendable**.
After 0.8.2 (PULSE CAL and trigger EXTERNAL left out, -4,560 B): 234,116 B used, 11,644 B free,
**6,524 B spendable**.
After 0.8.3 (smooth digits, +320 B): 234,436 B used, 11,324 B free, **6,204 B spendable**.
After 0.8.4 (style on all Toolkit screens, +136 B): 234,572 B used, 11,188 B free, **6,068 B spendable**.
After 0.8.5 (four fixes, +120 B): 234,692 B used, 11,068 B free, **5,948 B spendable**.
After 0.8.6 (three display fixes, +24 B): 234,716 B used, 11,044 B free, **5,924 B spendable**.
After 0.8.7 (Harmonic Check with FM, +40 B): 234,756 B used, 11,004 B free, **5,884 B spendable**.
Still planned: FM deviation 3.5-4.5 KB (was 2-2.6), CTCSS 1.5-2, repeater tools 0.8-1.2, occupied bandwidth 1-1.5, adjacent
channel power 1.2-1.8: 8-11 KB together, so FM deviation leaves room for one more tool at most, or none.
Compiler options give nothing safe: `-falign-functions=16` has no effect at `-Og`, `-Os` for the
Toolkit code alone saves 8 B, LTO or other flags would change upstream's RF timing and the
reproducible build.

## Startup & Session Memory (0.8.0, implemented)

Everything that survives a power cycle is in the RTC backup registers, nothing in flash. The
attenuator profile page and its format are unchanged.

1. **Session memory** (RAM, while the tinySA is on): Harmonic Check, Spectral Purity and Signal
   Hunt NARROW each remember their own carrier frequency (typed, confirmed with USE THIS, or
   tracked) and start a fresh measurement there on entry, never with old results. Signal Hunt
   keeps mode, span, band and tone; Receiver Test keeps frequency, modulation, step and now also
   its generator output level (first time -73 dBm); Spectral Purity keeps its span; Band Scan its
   band.
2. **RTC backup registers** (battery-backed, 8 of the 16; upstream's SAVE SETTINGS uses the first
   6): a 32 B block with a magic number and a checksum, and a build check against upstream's
   `USED_BACKUP_SIZE` / `MAX_BACKUP_SIZE`. It holds the startup preference, the last tool, the
   band, the three remembered frequencies and the Receiver Test frequency (100 Hz steps), the
   Signal Hunt BROAD range (kHz), the Receiver Test level (0.1 dB), and spans, modes,
   modulation and step as bits. It is rewritten on every pass while a Toolkit page runs, and when
   a band or the preference is chosen: no flash wear, nothing to do at switch-off.
3. **Startup preference**: the "Start with:" row on the home screen cycles Toolkit Home
   (default), Classic analyzer and Last tool. Lost backup memory (wrong magic or checksum): Toolkit
   Home with defaults.

**RF at startup.** `setup_sa()` puts the radio chips in receive mode; the startup preset
(`caldata_recall(0)`) and upstream's backup restore only change `setting`; `set_level()` and
the other setters do too. The hardware follows `setting` only in `sweep()`, in the sweep thread.
`toolkit_startup()` runs in `main.c` just before that thread is created (a hook inside `#ifdef
TOOLKIT_VERSION`), and its first statement is `setting.mute = true`, for every startup screen,
Classic included. So RF is off before the first sweep in every case, also for a startup preset
saved with the generator on and restored in the same mode (where upstream's `set_mode()` returns
early and skips its own mute). For Toolkit Home and Last tool, generator mode is left
(`set_mode(M_LOW)`, as the TOOLKIT button does) and EXTERNAL GAIN is cleared; the last tool opens
through its normal entry (Receiver Test: RF off, explicit RF ON needed). With Classic the classic
screen comes up as upstream left it, with RF off.

Never restored: RF output on, measurement results, HOLD, a distortion check (its attenuation
state is not stored), EXT GAIN or an attenuator profile, RF Calculator values.

Limitations:
- The backup registers keep their content only while the battery powers the RTC domain: a flat
  or disconnected battery loses preference and last tool (startup: Toolkit Home, defaults), as it
  loses upstream's SAVE SETTINGS.
- ChibiOS resets the backup domain at startup if the configured RTC clock source differs from
  the one running (`hal_lld_backup_domain_init()`): not expected between our builds (same
  `mcuconf.h`), possible after a firmware that selects another source.
- With upstream's SAVE SETTINGS off the tool settings and the last tool are not restored (the
  preference still is): Last tool then starts at Toolkit Home.
- PRESET > LOAD DEFAULTS clears only upstream's registers; the reset at startup (`reset_state`)
  ignores the Toolkit block.
- A remembered frequency that is out of range at startup (for example ULTRA switched off since)
  gives the usual out-of-range message, and 23 cm with ULTRA off its "Needs ULTRA mode" message;
  the page then waits for a frequency. Each message holds the startup for 3 s.
- The values are saved while a page runs, not at the moment of switch-off: a change made in the
  last instant before switching off may be lost.
- Retention through power-off and a firmware update follows from the hardware and the code, to be
  confirmed on the device: experiment 6 in `docs/hardware-experiments.md` and the checklist below.

**Pending:** seen on the bench with 0.8.4: RF stayed off after a power cycle with Receiver Test as Last
tool. The classic generator and a startup preset saved with RF ON (checklist items 4 and 5) have not
been reported yet; for those, RF startup safety still rests on the code only.

First test of 0.8.0 (6a664e3), by Tom: setup screens of Signal Hunt and Harmonic Check partly
erased with level text over them; the page stayed on screen after switching to Classic; Classic
kept the harmonic markers and the multi band sweep. Causes and fixes: `docs/toolkit.md`, Resources
(0.8.0 display and navigation fixes). Not yet retested on the device.

Limitation: switched off inside a tool, upstream's SAVE SETTINGS restores that tool's sweep range
and RBW at the next start (never its harmonic bands or markers). Opening Classic from the home
screen then shows that range until a tool is opened and left, or LOAD DEFAULTS is used.

Regression checklist (0.8.0 display and navigation fixes):
a. Setup screens: with no remembered frequency (or after AUTO FIND without a signal, or STOP FIND),
   Harmonic Check, Spectral Purity and Signal Hunt NARROW show complete instructions, nothing over
   them, also after waiting several sweeps. The search screens too.
b. AUTO FIND with a signal: SEARCHING, CONFIRM, USE THIS, measurement: each screen replaces the one
   before completely. An out of range frequency: message, then a clean setup screen.
c. Live pages: no flicker in Harmonic Check, Spectral Purity, Signal Hunt (200 kHz, zero span,
   BROAD) and Receiver Test.
d. SPECTRUM and back in the first three tools, several times: no leftovers either way. In Harmonic
   Check the harmonic markers and bands are there in SPECTRUM.
e. Keypads and EXT GAIN profile list, entered and cancelled: no leftovers.
f. Every tool has TOOLKIT HOME and no CLASSIC MENU (Band Scan too).
g. From each tool: TOOLKIT HOME, Classic analyzer: normal 0-800 MHz sweep, one marker, no
   harmonic bands, EXT GAIN 0, no page graphics. After Band Scan: the band stays.
h. Classic settings of your own, open the Toolkit home, back to Classic: unchanged.
i. The tools still remember their frequencies and settings after a visit to Classic; calibration,
   presets and attenuator profiles unchanged.
j. Receiver Test with RF ON, on the IFR: TOOLKIT HOME switches RF off; also on FREQ, MOD, EXT GAIN.
k. DIST CHECK: CANCEL CHECK, TOOLKIT HOME during it, and carrier off during it (result screen with
   LIVE): the attenuation is back to auto or its earlier value.
l. Signal Hunt with TONE on: TOOLKIT HOME silences it.
m. USB `menu 3` while Harmonic Check is shown: the FREQUENCY menu, no page graphics left.
n. 14 self tests, tinySA-App.

Bench checklist (0.8.0):
1. First start after the update (backup block still empty): Toolkit Home.
2. "Start with" cycles Toolkit Home, Classic analyzer, Last tool; each one survives a power off
   and on.
3. Last tool: for each of Band Scan (2 m), Harmonic Check, Spectral Purity (2 MHz span), Signal
   Hunt NARROW (zero span, tone on), Signal Hunt BROAD (custom range), Receiver Test (FM 1.5k,
   step 3 dB, level -100 dBm): switch off and on; the tool opens with those settings, a fresh
   measurement, no old results, no HOLD.
4. RF at startup, checked on the IFR: Receiver Test with RF ON, switch off and on: RF is OFF, the
   level is remembered. Classic generator (MODE > Low output) with RF ON, Start with Classic,
   switch off and on: generator screen with RF OFF.
5. Startup preset saved in generator mode with RF ON (PRESET > SAVE as startup, if Tom wants to
   try it; it changes no calibration): RF is OFF at startup with every preference.
6. EXT GAIN: set an attenuator profile in Harmonic Check, switch off and on with Last tool: EXT
   GAIN is 0 and no profile is named.
7. Session memory without power cycle: Harmonic Check at 146.52, Spectral Purity at 446.0,
   Signal Hunt at 144.2: going between them, each comes back at its own frequency.
8. SAVE SETTINGS off (PRESET): Last tool starts at Toolkit Home; the preference is kept.
9. Classic analyzer unchanged: the 14 self tests, tinySA-App, the USB `menu` command indices.
10. Experiment 6 (backup retention: power off 1 min, 1 h, USB connected, firmware update).

## Receiver Test: plans (2026-12-22)

Documentation and planning only. The order of work does not change: FM deviation, then CTCSS.

**Name of the result by ear.** The button "12dB SINAD BY EAR" and the row "12 dB SINAD ... by ear" name a measurement that
nobody made. Recommended: rename them.

| Now | Proposed |
|---|---|
| Button "12dB SINAD BY EAR" | "USABLE TONE BY EAR" |
| Row "12 dB SINAD", marked by ear | "Usable tone" when judged by ear, "12 dB SINAD" only when read on a meter |
| "10dB S/N BY EAR" with CW | "USABLE TONE BY EAR" as well |

The row label must change with the kind of result, not only the button: the row is what ends up in a photo or a notebook.
The METER button keeps its name. Only texts and one condition, a few dozen bytes (estimate). To check: the button and
row widths, in the emulator. Then update the guide, `docs/toolkit.md` and the pictures. Not a reason for a release of its own.

**Wizards.** A short list "What do you want to test?" on the Receiver Test page. Each choice fills in frequency, MOD, start
level and step, and leaves RF **off**. The page, the results and the safety rules stay as they are.

| Wizard | Frequency | MOD | Exists already | Still missing |
|---|---|---|---|---|
| Marine VHF | 156.625 MHz, ch. 72 | FM 3k | everything | only the preset |
| Amateur wideband FM | 146.520 MHz | FM 3k | everything | only the preset |
| Amateur narrowband FM | 446.000 MHz | FM 1.5k | everything | only the preset |
| AM receiver | typed | AM 30% | the signal | result is 10 dB (S+N)/N, not 12 dB SINAD: the page now says SINAD for AM. AM depth reads 24-26 % |
| SSB / CW receiver | typed | CW | the signal, 10 dB S/N and MDS | a hint to tune the radio for a 1 kHz tone. Frequency error matters here |

- One table of presets, no new pages and no step-by-step dialogs: the explanation belongs in the user guide.
- The wizard must not set EXT GAIN: it cannot know which attenuator is connected.
- Start with the three FM presets. AM only after the result label is right.
- Flash: not estimated yet. FM deviation and CTCSS may use up everything above the reserve, so decide after them.
- Until then the guide does the same job with four settings to type.

## Hardware limits for FM and CTCSS

Experiments 1-5 in `docs/hardware-experiments.md` are done (2026-12-21), results recorded there. The
proposal that follows from them, with the steps before and after any code, is
`docs/fm-deviation-plan.md`. Measurement capabilities come before Repeater Tools navigation.

## Bench-test record: 0.4.0 (2026-12-20)

Firmware commit: `584f09c677b2d8359ed3ec2fa38261ae4b421b71`. Both milestone 5 features passed functional bench tests. The distortion classifications are conditional evidence, not proof of harmonic origin or a calibration of the analyzer. No RF measurement is promoted to Validated by these tests. Flash budget reported for the clean-equivalent build: 224,224 B used, approximately 21.0 KB available.

## Bench-test record: 0.5.0 (2026-12-20)

Firmware commit `18eb99d` (tag `toolkit-v0.5.0`), 228,824 B, SHA-256 `9894fdeb...522b`.
Spectral Purity: the three spans, carrier-loss detection and recovery passed. With the IFR 1600 at
146.520 MHz and -30 dBm the carrier read -30.3 dBm; two peaks recurred at -314.0 and -376.4 kHz
offset, other peaks changed frequency from sweep to sweep (noise peaks just over the detection
level, or intermittent signals): the reason for peak persistence as a future improvement. Their
origin (transmitter or analyzer) is not established. Attenuator Profiles: saving, persistence
across a power cycle, selection and manual EXT GAIN override passed. No RF measurement is
promoted to Validated by these tests.

## Bench-test record: 0.6.0, first test (2026-12-20)

Firmware `72f57ea`, 233,920 B, SHA-256 `13a1cdbf...c394`, IFR 1600 as the source. Passed: Signal
Hunt NARROW level tracking; zero span read a steady -39.8 dBm with the IFR at -40 dBm; HOLD/RUN;
the tone pitch follows the level; BROAD responds to HF noise near computers and power supplies;
attenuator profiles survived the firmware update; Spectral Purity persistence identifies
recurring peaks. To fix before the tag: (1) screen flicker, worst in zero span, also on the other
measurement pages; (2) noise peaks accepted as the signal, giving false detections and short
tones; (3) with the IFR switched off the tracked frequency wandered from 146.520 to 146.542 MHz,
and when the signal came back it was not found again until the frequency was typed; (4) peaks on
screen sometimes showed "0/5" in the Seen column. `toolkit-v0.6.0` is not tagged until the retest.

## Bench-test record: 0.6.0, second test (2026-12-20)

Firmware `388f697`, 234,656 B, SHA-256 `31020e6f...3eaa`, IFR 1600 as the source. The regression
tests of the four fixes from the first test passed: flicker, false detections, reacquisition of
the returning carrier, and the persistence count. One brief false tone was observed with the
carrier off: confirming 3 detections in a row makes noise detections rare, it does not rule them
out. Tagged `toolkit-v0.6.0` at `388f697`. No RF measurement is promoted to Validated by these
tests.

## Bench-test record: 0.7.0 (2026-12-20)

Firmware `7b6f164`, 238,072 B, SHA-256 `476c0873...4a25`, IFR 1600 (FM/AM-1600) as the receiver
and meter.
- Passed: RF OFF on entry; explicit RF ON/OFF; RF muted on frequency, modulation and attenuator
  profile changes and on leaving to Toolkit Home; level stepping; attenuator profile selection;
  the nominal dBm and uV values; recording and clearing results.
- Signals: CW, FM +/-3 kHz, FM +/-1.5 kHz and AM 30 % all generate recognizable signals.
- Measured on the IFR at 146.520 MHz:
  - frequency error about +40 to +60 Hz;
  - FM deviation fluctuates, distortion about 9-12 %;
  - CW shows about 270 Hz residual deviation;
  - AM at a nominal 30 % reads about 24-26 %.
  The classic tinySA generator behaves the same, so no Toolkit-specific defect is shown: these
  are properties of the tinySA generator.
- Receiver Test is Bench-tested, not Validated. Open: absolute RF output accuracy, modulation
  accuracy, leakage, and real receiver sensitivity measurements.

## Bench-test record: 0.8.4 (reported 2026-12-21)

Toolkit 0.8.4 (`925961d`), IFR 1600.
- Record with photographs: `docs/bench-results/tinySA-Toolkit-0.8.4-Bench-Record.pdf`.
- Passed: the other display transitions tested, without leftovers or flicker; Signal Hunt zero span,
  carrier loss and return, -50 and -60 dBm read as -49.8 and -59.8 dBm; Spectral Purity; harmonic
  measurement; the distortion check (+10 dB, 6 to 16 dB, restored; H2, H3 and H5 stable, H4
  inconclusive); level stepping; RF muting on MOD, on EXT GAIN and on leaving Receiver Test; Signal Hunt
  restored with page and frequency after a power cycle. The 14 self tests passed in the earlier
  regression.
- Found, all four fixed in 0.8.5 (causes: `docs/toolkit.md`):
  1. Start with Last tool, SAVE SETTINGS on: Receiver Test did not come back after a power cycle, the
     Toolkit home was shown. Frequency kept, RF off.
  2. Receiver Test, FREQ with RF ON: the IFR kept showing SIG 96 while the keypad was open, AF went to
     0 Hz; the signal dropped only after the keypad closed.
  3. Harmonic Check: DIST CHECK grey although it worked; white after returning to LIVE.
  4. Signal Hunt: RESET PEAK grey although it worked.
- No RF measurement is promoted to Validated by these tests.

## Bench-test record: 0.8.5 and 0.8.6 (reported 2026-12-21)

IFR 1600. Tom's two reports and ten traces: `docs/bench-results/0.8.5-0.8.6/`.

0.8.5 (`7fadf5a`), all four fixes passed:
- RF mute: with RF ON, FREQ drops the IFR signal to its baseline before anything is typed; MOD and EXT GAIN mute at once.
- Last tool: Receiver Test comes back without a touch with FM 3k, AM 30 % and CW, settings kept, RF off.
- DIST CHECK turns white with a carrier, grey without, white again. RESET PEAK turns white by itself in 200 kHz
  and zero span. No flicker.
- 14 self tests.

0.8.6 (`2158970`), all three display fixes passed:
- Notes grey without a warning in Harmonic Check, Spectral Purity and Signal Hunt; amber at -20 dBm, red at -8 dBm.
- EXT GAIN list and Loss row complete with the profiles stored on the device; MARK RESULT and BACK with clean titles.
- RF mute on FREQ again, no flicker, 14 self tests. The rest of the 0.8.5 list was not repeated on 0.8.6.

Observations:
1. **Harmonic Check on a modulated carrier** alternates between readings and "Measuring...", DIST CHECK goes grey.
   Matches the code: `hc_analyze()` sets all bands up again as soon as one sweep finds the peak more than
   3,125 Hz off, and FM +/-5 kHz does that all the time. No wrong readings, but unusable. Fixed in 0.8.7 with
   an average over the sweeps (`docs/toolkit.md`), passed on the device.
2. **FREQ keypad seemed to have no cancel.** It has one, from upstream: the left arrow key on an empty field. Then
   the frequency stays and RF stays off (passed with 0.8.7). Proposal: no change to the shared keypad; the
   guide explains it. A visible CANCEL can be looked at if this is not enough.
3. The tinySA acted oddly late in the 0.8.5 session, battery suspected, no fault described. Watch for it.

Open: real screenshots to compare with `docs/user-guide/images/`.
No RF measurement is promoted to Validated by these tests.

Pre-release `toolkit-v0.8.7` is on GitHub since 2026-12-21 (`docs/releases/toolkit-v0.8.7.md`), published before
these tests, as its text says.

## Bench-test record: 0.8.7 (reported 2026-12-22)

IFR 1600, firmware `4881358`. Tom's report and nine traces: `docs/bench-results/0.8.7/`. All tests passed:
- Harmonic Check, 146.520 MHz, -30 dBm: steady unmodulated and **with FM 1 kHz +/-5 kHz**, DIST CHECK usable. Finds the
  carrier with 146.550 typed, follows the IFR from 146.520 to 146.550, recovers after carrier off and on. With
  145.550 typed by mistake it correctly showed FUNDAMENTAL NOT FOUND.
- Receiver Test, RF ON: FREQ drops the signal while the keypad is open; the left arrow on the empty field closes it, the
  frequency stays, RF stays off.
- **RF off after power-on**: classic generator with saved settings, and a startup preset stored with the output on.
  Seen on the IFR; a very short or weak burst during startup was not measured.
- 14 self tests with nothing connected.

Observations:
1. DIST CHECK: a few short flickers right after pressing it, then steady. Minor, open.
2. Classic ZERO SPAN asks for a frequency, which was confusing. Explained in the user guide.
3. The input connector is labelled RF.

FM traces: Result 8 in `docs/hardware-experiments.md`; recommended design in `docs/fm-deviation-plan.md`.
No RF measurement is promoted to Validated by these tests.
