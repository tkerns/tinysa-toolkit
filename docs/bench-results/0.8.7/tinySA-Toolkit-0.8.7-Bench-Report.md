# tinySA Toolkit 0.8.7 — hardware regression and FM feasibility

**Bench session:** 2026-12-22 (Alaska local date of chat). Operator: Tom (NL7WK). Hardware: tinySA Ultra ZS405 (RF and CAL connectors), IFR FM/AM-1600 service monitor. Firmware: 0.8.7, pre-release source 4881358, named binary tinySA4_toolkit-0.8.7-4881358.bin. Hardware observations were reported by Tom; file calculations below were performed offline on the uploaded CSVs. This is not a calibrated accuracy certification. Analyzer RTC date in photos is not the session timestamp.

## 1. Firmware regression results

| Test | Observation | Disposition |
|---|---|---|
| Receiver Test, 146.520 MHz / -50 dBm / FM 3k, RF ON then FREQ | IFR SIG dropped while keypad was open | PASS |
| Empty FREQ keypad left-arrow cancel | Closed keypad, retained frequency, RF stayed off | PASS; cancellation exists but is not obvious |
| Classic generator, saved settings enabled, output on, power cycle | IFR indicated no RF output after boot | PASS as observed |
| Explicit startup preset stored while generator output on, power cycle | IFR indicated no RF output after boot | PASS as observed; startup spectrum preset subsequently restored |
| Harmonic Check, CW, 146.520 MHz / -30 dBm | Stable, DIST CHECK available | PASS |
| DIST CHECK | A few brief screen flickers after pressing; then stable | Functional PASS; minor residual UI observation |
| Harmonic Check with IFR FM 1 kHz, +/-5 kHz | No repeated restart or flicker reported in live display, DIST CHECK usable | PASS for stability; not modulated harmonic accuracy |
| Harmonic Check programmed 146.550 MHz while IFR at 146.520 MHz CW | Reacquired correct carrier | PASS |
| IFR stepped from 146.520 to 146.550 with HC running | Automatically followed and stabilized | PASS |
| Carrier briefly removed, then restored | FUNDAMENTAL NOT FOUND, DIST CHECK gray, automatic recovery and white button | PASS |
| Self-test with cable disconnected | 14/14 passed | PASS |

An accidental entry of 145.550 MHz, outside the intended local frequency search window, correctly displayed FUNDAMENTAL NOT FOUND and suppressed harmonic results (photo). It is not a tracking failure. No RF transient duration or amplitude at startup was measured, so the startup tests establish only the IFR-observed behavior. Do not promote the emulator's results to measured hardware accuracy.

The photograph confirms the physical input connector is labeled **RF**. Classic FREQUENCY → SPAN → 0 retains current center; ZERO SPAN is instead a keypad for the desired CW measurement frequency. Document the distinction in the user guide (0.8.7 ui.c: KM_SPAN vs KM_CW); Tom repeatedly found the latter confusing.

## 2. Capture conditions and integrity

Classic spectrum analyzer, 450 points, RBW 30 kHz, spur removal AUTO, zero-span scan approximately 12.7 ms on displayed photos. IFR connected to RF input by coax, 146.520 MHz generator, sine FM unless CW. Offset +30 kHz on slope captures. All nine CSVs have 450 two-column numeric rows, no header, frequencies in MHz and levels in dBm; zero-span repeats the same frequency in every row (no individual time stamps). Preserve the original bytes; SHA256SUMS.txt covers each CSV.

Attenuation was initially AUTO, so the operator verified photos and made the final calibration and last slope trace with MANUAL 0 dB. First two calibration attempts are preserved and excluded as primary calibration. This is exactly why recording all acquisition settings matters; displayed dBm already accounts for attenuation, but the RF path must match calibration.

| File | IFR setting | Analyzer setting / evidence | Use |
|---|---|---|---|
| 01_CW_CAL.csv | -30 dBm CW; inadvertently still at 146.550 | 146.520 center, 100 kHz span; peak region centered at 146.549845 MHz | Reject: wrong carrier |
| 01_CW_CAL_NEW.csv | -30 dBm CW, 146.520 | Correct center/span; photo shows 8 dB internal atten | Archive; alternate curve only |
| 01_CW_CAL_NEW_2.csv | -30 dBm CW, 146.520 | 146.520 center, 100 kHz span; manual 0 dB, RBW/VBW 30 kHz, ~635 ms scan, 10 dB/div, ref -20; photo | PRIMARY calibration |
| 02_FM25.csv | -30 dBm, 1 kHz, +/-2.5 kHz | 146.550 zero span, 0 dB photo, scale 2 | Primary |
| 03_FM25_REP.csv | Same as 02, independent sweep | No settings changed; no distinct photo | Primary repeat, attenuation inferred |
| 04_FM50.csv | -30 dBm, 1 kHz, +/-5.0 kHz | 146.550 zero span, 0 dB photo, scale 2 | Primary |
| 05_FM50_CTR.csv | Same as 04, IFR untouched | 146.520 zero span, 0 dB photo, scale 1 | On-carrier control |
| 06_FM25_3K.csv | -30 dBm, 3 kHz, +/-2.5 kHz | 146.550 zero span, 0 dB photo, ref -34 (UI rounded), scale 2 | Primary |
| 07_FM25_M50.csv | -50 dBm, 1 kHz, +/-2.5 kHz | 146.550 zero span, manual 0 dB photo, scale 2 | Primary; reacquired later after accidental SAVE CONFIG |

The earlier 07_FM25_M50.cfg was a saved instrument configuration, not a trace; it is not used or included in this analysis. Actual CW carrier level at -50 dBm generator setting was reported as -49.6 dBm on the marker earlier in the session (single readout, not a contemporaneous mean or independently verified trace). At -30, the final correct calibration has -30.125 dBm at nominal carrier and its measured maximum is also -30.125 dBm. Its maximum is a plateau; use the known IFR center 146.520 for this calculation rather than the frequency of the first maximum or instantaneous marker. The mean frequency of all samples within 0.5 dB of the maximum in the primary calibration is 146.520000 MHz. Unknown carrier frequency in real use is a separate challenge.

Reference level and scale change the plotted position, not the raw CSV dBm; the 06 reference-level difference does not invalidate it.

## 3. Raw trace results

| Trace | Min dBm | Max dBm | Mean dBm | Peak-to-peak dB | RMS variation dB |
|---|---:|---:|---:|---:|---:|
| 02 | -44.125 | -39.625 | -41.874 | 4.5 | 1.584 |
| 03 | -44.125 | -39.625 | -41.839 | 4.5 | 1.578 |
| 04 | -47.125 | -37.625 | -42.059 | 9.5 | 3.232 |
| 05 (carrier) | -30.625 | -30.125 | -30.513 | 0.5 | 0.209 |
| 06 | -44.125 | -39.625 | -41.871 | 4.5 | 1.506 |
| 07 | -64.719 | -59.719 | -62.232 | 5.0 | 1.688 |

Identical extrema on 02/03 confirm short-term repeatability to the RSSI step in these two captures. Trace 05 resolves the prior ambiguity: 04 demonstrates modulation, and the operator deliberately did not touch IFR before 05. Despite active +/-5 kHz FM, at carrier center the RSSI occupies only two adjacent 0.5 dB steps. Mean is about 0.39 dB below the CW calibration; this is consistent with little on-carrier amplitude variation, not proof of zero AM or that FM has no effect on a level reference. An AM-only control remains pending; no automatic AM threshold can be justified yet. Previously collected CARRIER_CW.csv and CARRIER_FM5K.csv were nearly identical and still cannot individually establish whether modulation had been enabled.

## 4. Calibration and independent offline calculation

The analysis script is PC-only and requires NumPy/SciPy. Run `python analyze.py` in the package; optional `--prior /path/to/docs/bench-results/0.8.5-0.8.6` enables the previous-session comparisons included in analysis-output.txt. It reads immutable CSVs. No changes to firmware, repo or calibration files.

Let s = analyzer frequency minus nominal IFR carrier, in kHz. Fit a cubic to the **raw -30 dBm CW levels** in 18..42 kHz on the positive slope; the fit is monotone over that interval. Fit residual RMS 0.172 dB. It predicts -37.642/-41.634/-46.970 dBm at +25/+30/+35 kHz, with local slope -0.9253 dB/kHz at +30. Cubic coefficients (ascending power, s in kHz, level in dBm):
```
-29.8855411 -0.131298718 0.000434967019 -0.000303725234
```
Do not extrapolate that cubic outside 18..42 kHz. Invert each corrected RSSI reading by interpolating the monotonic fitted curve, and compute signed instantaneous deviation as 30 minus the inferred offset (positive means RF carrier moved toward tuned frequency). If observed level differs from calibration, subtract that level difference from the raw samples before inversion. For 07 the correction is -49.6 - (-30.125) = -19.475 dB. Trace 02–06 use the same nominal generator level; no measured level change correction assumed.

Compare unfiltered half-range (max-min)/2; Savitzky-Golay 5- and 7-point degree-2 smoothing applied **after** inversion, discard their edge samples; a five-point boxcar control; RMS around the sample mean times sqrt(2), sine only; and nonlinear-in-frequency least-squares sine fit with independent DC offset and phase. Fit cycles per sample around the known audio frequency, not ground-truth sample timestamps. All numbers below in kHz peak, not peak-to-peak.

| Trace | IFR set | Raw half-range | SG5 | SG7 | Boxcar5 | RMS x sqrt(2) | Sine fit |
|---|---:|---:|---:|---:|---:|---:|---:|
| 02 (1 kHz) | 2.50 | 2.414 | 2.487 | 2.518 | 2.414 | 2.393 | 2.374 |
| 03 (repeat) | 2.50 | 2.414 | 2.668 | 2.617 | 2.414 | 2.384 | 2.352 |
| 04 (1 kHz) | 5.00 | 5.076 | 5.288 | 5.441 | 4.921 | 4.885 | 4.828 |
| 06 (3 kHz) | 2.50 | 2.414 | 2.482 | 2.428 | 1.828 | 2.271 | 2.188 |
| 07 (-50 dBm) | 2.50 | 2.549 | 2.711 | 2.606 | 2.491 | 2.418 | 2.391 |

For these five captures, raw half-range differs from the nominal IFR set values by at most 0.086 kHz (3.5%). Do NOT publish that as instrument accuracy: one generator, one RF frequency, few levels, single-sweep captures, only two deviations, possible quantized extrema, uncertain IFR calibration, and no voice data. The 3 kHz sine-fit amplitude is 12.5% below nominal and around 7–8% below the 1 kHz fitted values; its residual RMS is 0.43 kHz compared with 0.21/0.29 for the 1 kHz repeats. Receiver filtering, inaccurate sample timing/phase, generator settings or waveform distortion could contribute; CSV has no per-sample timing. Similar raw extrema alone do not establish that the waveform shape or fast speech peaks are preserved.

Smoothing is NOT automatically better: SG5 gives +6.7% on trace 03 and +8.4% on 07; SG7 gives +8.8% at 5 kHz deviation. Negative SG weights can overshoot stair-step quantized input. Boxcar5 loses 27% at the 3 kHz audio tone. Do not pick the best filter on these same captures and claim out-of-sample performance.

Estimated equivalent sample rates from sine fits are 34.80–34.95 kSa/s assuming exact IFR tone frequency and uniform sampling. Rough agreement with 450 readings in ~12.7 ms; fitted rate is not an independent timing verification, and samples are not guaranteed independent.

### 21-point lookup table comparison (firmware-friendly)

Average raw CW samples within +/-0.5 kHz of integer offsets 20..40 kHz (21 nodes). Confirm descending monotonic values; interpolate linearly between adjacent nodes. Invert only within covered range. Same level correction as the cubic. This is independently useful for a RAM-based prototype without storing polynomial coefficients or fitting in firmware.

| Trace | Raw half-range LUT kHz | SG5 LUT kHz |
|---|---:|---:|
| 02 | 2.468 | 2.533 |
| 03 | 2.468 | 2.722 |
| 04 | 5.093 | 5.269 |
| 06 | 2.468 | 2.556 |
| 07 | 2.582 | 2.763 |

Raw LUT half-ranges all within 0.093 kHz of set values on these captures. The quantile half-range (1st to 99th percentile) gives the same numbers in these low-noise tone captures. This is not evidence that percentile peaks work for speech (short real peaks may be rejected).

### The important weakness: signed peaks and baseline

| Trace | Inverted min kHz | Inverted max kHz | Mean offset kHz |
|---|---:|---:|---:|
| 02 | -2.505 | +2.324 | -0.175 |
| 03 | -2.505 | +2.324 | -0.139 |
| 04 | -5.127 | +5.025 | -0.112 |
| 06 | -2.505 | +2.324 | -0.180 |
| 07 | -3.526 | +1.572 | **-1.091** |

07 has a good half-range but a bad absolute peak relative to the known calibration zero (3.526 kHz rather than 2.5). The offset may arise from actual carrier-level uncertainty, filter-path/level-dependent response, tuning or time drift; one readout does not distinguish those. Subtracting the sample mean gives a centered peak of 2.664 kHz, but automatically recentring every sweep of speech can hide actual frequency error or asymmetric modulation. A design needs explicit **separate center offset vs deviation**; for tone verification, half-range is a transparent convention. For general voice, keep signed positive and negative peaks relative to a carefully established baseline; distinguish a centered swing metric from absolute deviation. Reject or warn on baseline drift/AM/level change, rather than silently zeroing the signal.

### Calibration sensitivity

Reprocessing 02 with an assumed +1 dB level difference gives half-range 2.273 kHz vs 2.414; -1 dB gives 2.579. At 5 kHz the corresponding figures are 4.771 and 5.435 vs 5.076. These are roughly 6–7% changes per dB, consistent with Claude's earlier concern. Reusing the previous 146 MHz repeat curve (normalized to its actual nominal-center level) gives fitted sine amplitudes 2.478, 2.455, 5.023, 2.284, 2.490 kHz for 02/03/04/06/07, vs 2.374, 2.352, 4.828, 2.188, 2.391 in the primary calibration. Differences ~4–4.5%. The 8 dB alternate curve gives similar fit changes; cannot separate attenuation effects from time or level variation. It is useful evidence of sensitivity, not the primary calibration or proof of general interchangeability.

## 5. Recommendation to Claude

**GO for a tightly scoped, experimental test-tone FM deviation prototype after review and independent replay of these captures. NO-GO for claiming service-monitor accuracy, voice deviation measurement, or implementing CTCSS now.** There is no reason to repeat the whole bench session before the PC replay.

1. Archive the seven valid captures plus two rejected/alternate calibration attempts untouched (the attached `traces/`), this report, SHA256SUMS and PC script in `docs/bench-results/0.8.7/`; use the existing 0.8.5/0.8.6 data already in repo, do not copy older datasets into this new folder unnecessarily. Mark the hardware regression tests in roadmap/release notes, including brief post-DIST CHECK flicker and actual observed startup scope. Update the zero-span instructions and RF connector label if needed.
2. Reproduce the calculations independently. Run the intended firmware calculation on real CSVs in the native or ARM emulator before touching RF acquisition code, with the local LUT normalized to an explicit reference. Compare raw, SG5/7 and RMS; measure positive and negative peaks and the offset separately. Document any differences in smoothing order, interpolation, sample timing, level normalization, and handling of invalid/out-of-curve input. Keep original CSVs byte-for-byte.
3. Start with raw half-range as a test-tone reference (not a final voice peak algorithm). Preserve optional 5-point smoothing and evaluate on held-out data, especially smaller deviations and weaker/noisier signals. The 3 kHz sine-fit shortfall and 07 offset are blockers for accuracy claims, not for PC/experimental implementation. Test no FM using earlier noise captures. Fit and evaluation must be separate for any tuned parameters.
4. For the first on-device prototype: manual/fixed controlled gain state, explicit CW calibration, independent carrier level check, calibration range and baseline validity checks; never infer precise peak from an out-of-range trace. Freeze/unfreeze and RF input warnings should remain consistent with existing toolkit. Label EXPERIMENTAL / test tones only. No new CTCSS code, major refactor, or speculative features. Stay above the 5 KiB flash reserve (0.8.7 leaves 5,884 bytes above reserve). Request approval before building/flashing a new firmware.
5. Next hardware validation, **only after PC review**, prioritizes -50 dBm contemporaneous CW calibration/level & repeat, real 1 kHz deviation (small-deviation test), AM-only 10% on carrier and on slope for false FM, and more 3 kHz traces/actual sample timing. Then validate several RF frequencies, levels, deviations and audio tones across sessions plus warm-up/drift and controlled voice against IFR's receiver deviation indication. Separate controlled calibrated test-tone estimates from speech and CTCSS. No need for Tom to run these now.

## 6. Photo evidence index (in conversation; raw CSVs in archive)

- 0.8.7 incorrect programmed frequency / RF connector: IMG_7350129A-03C2-414A-A93B-CF0F37B03022.jpeg
- 02 confirmed 1 kHz, 2.5 kHz deviation: IMG_4930D573-FF62-417E-9271-019A064CE742.jpeg
- 04 confirmed 1 kHz, 5 kHz deviation: IMG_A1883CE3-1B1E-4CD8-B719-EAB906112657.jpeg
- 05 carrier-level control: IMG_067E5E43-5FAE-411E-B6F0-B51906336131.jpeg
- 06 3 kHz audio: IMG_C83E6F26-71EC-4F25-994E-347CA8596EE9.jpeg
- Alternate calibration 8 dB: IMG_99F489E3-B917-484D-82B9-A65A88B24A94.jpeg
- Final calibration manual 0 dB: IMG_4E5AC103-56DE-4E3A-9A6F-1E8EFDA0041D.jpeg
- 07 manual 0 dB at -50 dBm: IMG_6378375C-9788-44A9-B66F-F1BA79AE5D81.jpeg

Photo files are not bundled; they remain evidence in the conversation. Repository not edited by ChatGPT. Claude should own any source changes/commits.
