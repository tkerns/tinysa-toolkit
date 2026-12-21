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
| Harmonic Check | 0.3.0 | Bench-tested | IFR 1600 146.520 MHz -30 dBm: read 146.5199 MHz, -30.3 dBm; -10 dB step followed; dBc stable with external attenuator changes. Open: dBc against known harmonics, UHF and ULTRA range, fundamental switched off, `threads` |
| Analyzer distortion check (in Harmonic Check) | 0.4.0 | Bench-tested | IFR 1600 at 146.520 MHz, -30 dBm: fundamental 146.5199 MHz, -30.3 dBm; +10 dB internal step (6 to 16 dB), restore reported; H2 -28.3 dBc (+0.0 dB), H3 -44.4 dBc (+0.7 dB), H5 -55.6 dBc (+1.0 dB) stable; H4 inconclusive. CANCEL returned to live measurements. Open: independent verification of auto/manual restore, USB override, suspected-distortion case using a suitable controlled test |
| RF Calculator (dBm, W, V RMS at 50 ohm; attenuator arithmetic) | 0.4.0 | Bench-tested | Tom confirmed power, voltage and attenuation calculations: 0, +30, +50 and -60 dBm, reverse entry of 5 W, source +36.99 dBm with 40 or 70 dB loss and -30 dBm target. Open: keypad cancel, separate regression check of analyzer settings, unit entry/display edge cases |
| Repeater tools | | Planned | lightweight workflow, no new measurement: repeater output frequency and offset (standard by band, or typed), then rows that open the existing pages already set: output frequency and level (Signal Hunt), harmonics (Harmonic Check), spurious (Spectral Purity), deviation (FM deviation, when it exists), receiver sensitivity on the input frequency (Receiver Test). No results stored. Never with the transmitter keyed into the generator output. About 0.8-1.2 KB |
| RF power with external attenuation | | Planned | |
| Attenuator Profiles (8 named losses, picked with EXT GAIN) | 0.5.0 | Bench-tested | saving, persistence across a power cycle, selection, and clearing of the name on a manual EXT GAIN passed. Profiles survived the update to 0.6.0 (72f57ea). Not tested: `clearconfig` (it would erase the calibration). Deferred: power rating and warnings, SD import/export |
| Spectral Purity (close-in, 200 kHz / 2 MHz / 20 MHz) | 0.5.0 | Bench-tested | all three spans, carrier loss detected and recovered. IFR 1600 146.520 MHz -30 dBm: carrier -30.3 dBm; recurring peaks at -314.0 and -376.4 kHz, other peaks changed frequency between sweeps. Open: a known spur or sideband level against a reference, a second signal next to the carrier, clamped range. Peak persistence ("Seen n/5") 0.6.0: identifies recurring peaks; displayed peaks sometimes showed 0/5: fixed in 388f697 (every peak of a sweep gets an entry; Seen counts this sweep, so a shown peak is 1/5 or more), regression test passed |
| FM deviation | | Planned | the receiver has no FM demodulator (RSSI only). Proposed: Bessel line fit with a known test tone: narrow sweep, levels of the carrier and sidebands at n x tone frequency, modulation index fitted to the Bessel functions (computed, no table), deviation = index x tone. Shows carrier null points as a cross-check. Upstream MEASURE > FM (-3 dB width) only as a coarse estimate. Single sine tone only, not voice. About 1.5-2 KB. Can be tried first with no code: IFR FM 1 kHz tone, +/-2.405 kHz: the carrier must vanish |
| CTCSS frequency and deviation | | Planned | no FM demodulator: slope detection (tune 1-2 kHz off the carrier, the RBW filter skirt turns FM into level changes) in zero span, 450 points over 0.5 s = 900 samples/s, tone period from interpolated zero crossings. Frequency possibly good enough to name the tone (adjacent tones 2.4-3.5 Hz apart); deviation would need the filter slope calibrated, likely unreliable. First a no-code experiment on the device (classic zero span with the IFR's CTCSS). About 1.5-2 KB for frequency only |
| Receiver Test: receiver sensitivity (12 dB SINAD / 10 dB S/N, squelch opens and closes, MDS) | 0.7.0 | Bench-tested | upstream's low output generator; nominal level at the radio with EXT GAIN profiles, in dBm and uV across 50 ohm; results marked as measured (meter) or judged (by ear, seen). Bench test (7b6f164, IFR 1600): RF off on entry, RF ON/OFF, muting on frequency, modulation, profile changes and on leaving passed; level stepping, profile selection, dBm/uV values, recording and clearing results passed. See the 0.7.0 record. Open: absolute output level accuracy, modulation accuracy, leakage, real receiver sensitivity measurements against the IFR generator |
| Signal Hunt NARROW (one signal: big level, bar, peak hold, from peak, tone, optional zero span) | 0.6.0 | Bench-tested | bench test 1 (72f57ea) passed (IFR 1600): narrowband level tracking; zero span steady -39.8 dBm with the IFR at -40 dBm; HOLD/RUN; tone pitch follows the level. Found: screen flicker (zero span worst); noise peaks taken as the signal (false detections, short tones); with the IFR off the tracked frequency wandered 146.520 -> 146.542 MHz and the returning signal was not found again without typing the frequency. Fixed for the retest: no flicker (values drawn over the old ones, no per-sweep full redraw in zero span), a level only after 3 consistent detections in a row, the search reference moves only with a confirmed signal. Bench test 2 (388f697): the regression tests of the fixes passed; one brief false tone was observed with the carrier off (confirmation reduces false detections, it cannot rule them out). Deferred: LISTEN, trend graph |
| Signal Hunt BROAD (median noise density in dBm/Hz over a band or custom range, recurring peaks) | 0.6.0 | Bench-tested | passed: responds to HF noise near computers and power supplies. Open: terminated input (reading near the analyzer's own floor), custom range entry and cancel. An estimate, not total noise power |
| Occupied bandwidth | | Planned | upstream MEASURE > WIDTH (M_WIDTH) as a Toolkit page; about 1-1.5 KB |
| Adjacent channel power | | Planned | upstream MEASURE > CHANNEL POWER (M_CP) as a Toolkit page; about 1.2-1.8 KB |
| Simplified RF generator | 0.7.0 | Bench-tested | the Receiver Test page without MARK: frequency, level at the radio, CW / FM 3k / FM 1.5k / AM 30%, explicit RF ON. All four presets give recognizable signals; frequency +40-60 Hz at 146.520 MHz; FM deviation unsteady with 9-12 % distortion, CW 270 Hz residual deviation, AM 30 % reads 24-26 % (same behavior with the classic generator). Open: level and modulation accuracy |
| Better touch navigation (tile interface) | | Planned | decided after more use of the form rows |
| Startup & Session Memory | | Planned | startup screen Toolkit Home (default), Classic or Last Tool; each tool keeps its settings in RAM between tools; last tool and its settings kept across power cycles. Never restored: RF on, results, a distortion check. Design in the section below (RTC backup registers, no flash writes); about 0.8-1.1 KB flash, about 20 B RAM |

## Flash budget (after 0.7.0, audit of 2026-12-20)

238,072 B used, 7,688 B free; the goal of at least 5 KiB (5,120 B) free leaves 2,568 B. The
Toolkit takes 25,580 B: about 17.3 KB code, 6.4 KB text, 1.9 KB menus and tables; RAM 664 B
(heap 4,472 B free), deepest stack path about 550 B of 1,224 B. The planned features need about
8-11 KB together, so they do not all fit.

After the 0.7.1 optimization: 237,308 B used, 8,452 B free, **3,332 B spendable** above the
5 KiB reserve. The savings were 764 B, not the 1.3-2 KB estimated: the labels were already
table-driven and small helpers do not pay at `-Og`. Further savings would mean shorter texts
(excluded for safety warnings) or removing features.
Compiler options give nothing safe: `-falign-functions=16` has no effect at `-Og`, `-Os` for the
Toolkit code alone saves 8 B, LTO or other flags would change upstream's RF timing and the
reproducible build.

## Startup & Session Memory (proposed design, not implemented)

Revised: everything that survives a power cycle goes in the RTC backup registers, nothing in
flash. The attenuator profile page and its format stay as they are.

1. **Session memory** (RAM): each tool keeps its own settings between tools: Harmonic Check and
   Spectral Purity their own carrier frequency, Signal Hunt its NARROW frequency (now forgotten)
   besides mode, span, band and tone (already kept), Receiver Test frequency, modulation and step
   (already kept). A remembered frequency starts a fresh measurement, never shows old results.
2. **RTC backup registers**, battery-backed RAM in the STM32: upstream's SAVE SETTINGS uses 6 of
   the 16 (24 B); the Toolkit would use the next 10 (40 B) with a magic number, a version and a
   checksum, and a build check against upstream's `USED_BACKUP_SIZE` / `MAX_BACKUP_SIZE`. They
   hold the **startup preference** (Toolkit Home, Classic, Last Tool), the last tool, its band,
   the frequencies above (32 bit, 100 Hz steps), Signal Hunt mode bits and range, and Receiver
   Test modulation, step and level. Writing them costs no flash wear, so they are kept up to date
   while a tool runs; no "save at switch-off" is needed (the tinySA cannot detect it anyway).
   Lost backup memory (wrong magic or checksum) means: Toolkit Home, defaults.

**RF at startup.** From `main.c`: `setup_sa()` puts the radio chips in receive mode; the startup
preset (`caldata_recall(0)`) and upstream's backup restore only change `setting`; the hardware
follows `setting` only in `sweep()`, in the sweep thread, which is created after both
(`chThdCreateStatic(waThread1, ...)`). So nothing can transmit before that point. One upstream
case does start with RF on today: a startup preset saved in generator mode with RF on, and the
backup naming the same mode (`set_mode()` returns early, `reset_settings()` with its mute is
skipped, the preset's `mute = false` stays). The Toolkit hook goes in `main.c` just before the
sweep thread is created, inside `#ifdef TOOLKIT_VERSION`: it sets `setting.mute = true` first,
whatever the startup screen (Classic included), then opens Toolkit Home, leaves the classic
screen, or opens the last tool through its normal entry (RF off, EXTERNAL GAIN cleared, a fresh
measurement). RF therefore starts OFF in every case, before the first sweep.

Never restored: RF output on, measurement results, a distortion check, HOLD, EXT GAIN or an
attenuator profile (the pages clear EXT GAIN on entry), RF Calculator values.

Limitations:
- The backup registers keep their content only while the battery powers the RTC domain: a flat
  or disconnected battery loses preference and last tool (startup: Toolkit Home, defaults), as it
  loses upstream's SAVE SETTINGS.
- ChibiOS resets the backup domain at startup if the configured RTC clock source differs from
  the one running (`hal_lld_backup_domain_init()`): not expected between our builds (same
  `mcuconf.h`), possible with a firmware that selects another source.
- With upstream's SAVE SETTINGS off the last tool is not restored (the preference still is).
- PRESET > LOAD DEFAULTS (clear) clears only upstream's registers.
- Retention through power-off and a firmware update follows from the hardware and the code
  (a reset or a flash write does not touch the backup domain), to be confirmed on the device:
  experiment 6 in `docs/hardware-experiments.md`.

Cost estimate (revised): about 0.8-1.1 KB flash (backup pack/unpack/checksum 0.35-0.45 KB,
startup hook and last-tool restore 0.2-0.3 KB, preference row 0.1 KB, session memory
0.15-0.2 KB) and about 20 B RAM, out of the 3,332 B spendable. It still competes with FM
deviation and CTCSS for that space.

## Hardware limits for FM and CTCSS

Before any FM deviation or CTCSS feature: the experiments in `docs/hardware-experiments.md`
(RSSI response speed, timing, slope detection, CTCSS, Bessel null), run on the device after the
0.7.1 regression test. Measurement capabilities come before Repeater Tools navigation.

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
