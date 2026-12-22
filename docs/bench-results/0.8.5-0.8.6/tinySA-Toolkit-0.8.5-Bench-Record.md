# tinySA Toolkit 0.8.5 — regression and FM feasibility bench record

**Session:** 2026-12-21. Bench operator: Tom (NL7WK). Hardware: tinySA Ultra ZS405 and IFR FM/AM-1600. This report is a handoff for Claude Code; no repository or firmware changes were made during this analysis.

## 0.8.5 regression results

All four fixes passed on the device.

| Test | Observed result |
|---|---|
| RF ON, open FREQ keypad | IFR receiver signal fell to baseline before keypad entry. PASS |
| MOD and EXT GAIN | RF mute immediate. PASS |
| Last Tool restoring Receiver Test | FM 3k, AM 30%, CW each restored without screen touch, retained settings, RF OFF. PASS |
| DIST CHECK valid CW | Enabled/white without touching; gray on carrier removal, white on return. PASS |
| RESET PEAK | White automatically; narrow 200 kHz and zero span; no flicker. PASS |
| Self-test | 14/14, coax disconnected. PASS |

New observations:
- FREQ keypad has no cancel option, requiring an entry. Consider preserving frequency and leaving RF off on cancel; shared keypad change needs assessment.
- With IFR FM accidentally enabled, Harmonic Check alternated between actual readings and “Measuring…”, with DIST CHECK going gray. With unmodulated CW it worked perfectly. Video IMG_3343.mp4 documents this. Current toolkit.c hc_analyze() re-centers and calls hc_measure() when abs(f_meas-f0)*8 > 100000/4, i.e. >3125 Hz. Observed peak changes and reset message fit this mechanism. Treat as a separate usability/robustness issue, not proof of the original UI flicker regressing. Document recommended CW test signal; consider persistence/hysteresis or a fixed center for modulated tests, without showing stale/invalid harmonic readings. Root cause is strongly supported, not instrumented on the device.
- Near the end Tom reported the tinySA acting oddly and suspected low battery. No specific failure was characterized. All exported files are structurally complete; repeat timing and late-session status should be noted, not guessed.

## Captured data

Ten original CSV files, 450 rows each, 4500 samples total. First column frequency in MHz, second column measured dBm. Each nonzero-span file has 450 increasing frequency points; each zero-span file has one repeated tuning frequency. Frequencies shown below are nominal; slight rounding of CSV frequency is expected. Original filenames are retained, including keypad truncation/typos. No CSVs were modified.

| Original CSV | Condition |
|---|---|
| 14652_CW_30DBM_BASELINE.csv | 146.520 MHz, 100 kHz span, CW, IFR -30 dBm |
| 15655_NOISE_M30.csv | Zero span 146.550 MHz, CW, IFR -30 dBm (filename typo; frequency column confirms) |
| 14655_NOISE_M50.csv | Same, IFR -50 dBm |
| 14655_NOISE_M70.csv | Same, IFR -70 dBm |
| SLOPE_MINUS30.csv | Zero span 146.490 MHz, CW, IFR -30 dBm |
| SLOPE_PLUS35.csv | Zero span 146.555 MHz, CW, IFR -30 dBm |
| CARRIER_CW.csv | Zero span 146.520 MHz, CW, IFR -30 dBm |
| CARRIER_FM5K.csv | Zero span 146.520 MHz, IFR -30 dBm, requested FM sine 1 kHz / +/-5 kHz deviation |
| 146520_CW_REPEAT.csv | Repeat 146.520 MHz, 100 kHz span, CW, IFR -30 dBm |
| 446000_CW.csv | 446.000 MHz, 100 kHz span, CW, IFR -30 dBm |

Common requested settings: RBW 30 kHz, scan AUTO, 0 dB attenuation observed in photos, direct low-level connection. Zero-span scan around 12.7 ms as shown on device. CSV does not record sweep duration, attenuation, modulation, timestamps or RBW; those come from the bench procedure and photos. Exact time between first and repeat sweeps is unconfirmed; do not label repeat as verified 30-minute thermal test.

## 1. Noise and static cross-checks

Population RMS variation is standard deviation about each trace mean (in dB), not RMS RF power. Peak-to-peak is max minus min over one 450-sample capture; the independent static readings are not simultaneous.

| Trace | Mean dBm | RMS dB | Min dBm | Max dBm | P-P dB | Distinct levels |
|---|---:|---:|---:|---:|---:|---:|
| 15655_NOISE_M30.csv | -41.688 | 0.000 | -41.688 | -41.688 | 0.000 | 1 |
| 14655_NOISE_M50.csv | -62.188 | 0.000 | -62.188 | -62.188 | 0.000 | 1 |
| 14655_NOISE_M70.csv | -82.171 | 0.157 | -82.688 | -81.688 | 1.000 | 3 |
| SLOPE_MINUS30.csv | -41.655 | 0.024 | -41.656 | -41.156 | 0.500 | 2 |
| SLOPE_PLUS35.csv | -46.898 | 0.250 | -47.156 | -46.656 | 0.500 | 2 |
| CARRIER_CW.csv | -30.184 | 0.161 | -30.625 | -30.125 | 0.500 | 2 |
| CARRIER_FM5K.csv | -30.178 | 0.154 | -30.625 | -30.125 | 0.500 | 2 |

The -30 and -50 dBm slope traces each hold a single quantized level throughout. At -70 dBm, the values are -82.688 (15 samples), -82.188 (405), -81.688 (30). At +35 kHz the two codes are -47.156 (218) and -46.656 (232). This is consistent with 0.5 dB RSSI quantization. Zero observed RMS does not imply zero analog noise. One capture at each condition is insufficient to characterize rare excursions or longer-term drift. Tom described the -70 dBm display as noisy.

| Static point | Baseline at actual CSV tuning frequency, interpolated dBm | Zero-span mean dBm | Static minus baseline dB |
|---|---:|---:|---:|
| -30 kHz | -41.911 | -41.655 | +0.256 |
| +30 kHz | -41.920 | -41.688 | +0.232 |
| +35 kHz | -47.313 | -46.898 | +0.415 |

All three agree within 0.5 dB. Swept-spectrum CSVs can be used as an efficient initial calibration curve, with static cross-checks; equivalence has not yet been validated over all levels, points and frequencies.

## 2. Filter curves and drift

Linear interpolation of the original frequency/dBm samples at nominal offsets. Both sides, 2.5 kHz spacing, as requested in the FM plan. No smoothing applied.

| Offset kHz | 146.520 initial dBm | 146.520 repeat dBm | 446.000 dBm |
|---:|---:|---:|---:|
| -40.0 | -54.313 | -54.156 | -54.500 |
| -37.5 | -50.238 | -50.581 | -50.914 |
| -35.0 | -47.313 | -47.156 | -47.500 |
| -32.5 | -44.535 | -44.656 | -45.000 |
| -30.0 | -41.924 | -41.767 | -42.500 |
| -27.5 | -39.813 | -39.656 | -40.500 |
| -25.0 | -38.194 | -38.037 | -38.500 |
| -22.5 | -36.313 | -36.418 | -37.000 |
| -20.0 | -34.956 | -35.156 | -35.500 |
| +20.0 | -35.313 | -35.156 | -36.000 |
| +22.5 | -36.313 | -36.656 | -37.000 |
| +25.0 | -38.184 | -38.156 | -39.000 |
| +27.5 | -39.813 | -39.656 | -40.500 |
| +30.0 | -41.913 | -42.156 | -43.000 |
| +32.5 | -44.813 | -44.656 | -45.500 |
| +35.0 | -47.313 | -47.156 | -48.000 |
| +37.5 | -50.723 | -50.566 | -51.414 |
| +40.0 | -54.313 | -54.198 | -55.051 |

Mean absolute slope from 25 to 35 kHz offset (dB/kHz):

| Curve | Lower skirt | Upper skirt |
|---|---:|---:|
| 146.520 initial | 0.912 | 0.913 |
| 146.520 repeat | 0.912 | 0.900 |
| 446.000 | 0.900 | 0.900 |

At common offsets spaced 0.1 kHz over both 20–40 kHz skirts, raw curve differences (RMS/max absolute) were 0.185/0.650 dB for repeat vs initial, and 0.662/1.233 dB for UHF vs initial. After subtracting each curve's mean within ±2.5 kHz of its nominal center (respectively -30.313, -30.088, -30.795 dBm), normalized differences were 0.274/0.568 dB and 0.280/0.751 dB. This normalization describes shape rather than absolute input calibration. The curves show very similar shapes and local slopes; do not infer a universal calibration or verified thermal stability from three captures. The changing slope away from the operating point supports using a lookup/interpolation curve rather than assuming a single linear dB/kHz conversion.

## 3. On-carrier FM / unwanted AM check

CW at nominal carrier: mean -30.184 dBm, standard deviation 0.161 dB, 0.5 dB p-p.
Requested FM 1 kHz, ±5 kHz: mean -30.178 dBm, standard deviation 0.154 dB, 0.5 dB p-p.
Both files have only the two levels -30.125 and -30.625 dBm, without increased observable variation during the FM capture. This is encouraging for on-carrier AM screening at the tested settings. However, the flat response alone cannot establish that the IFR actually applied FM; ensure the generator's setup is committed (Ret) and verify a slope FM trace. The files do not characterize sensitivity to actual AM. Consider a known 5% or 10% AM positive control.

## Next session / proposed gate

- Keep 0.8.5 regression results as passed. No need to repeat the entire list unless firmware changes.
- Charge the tinySA. The 446 MHz capture is usable; repeat only if late-session odd behavior or controlled drift needs clarification. Obtain explicit time stamps if a true 30-minute repeat is required.
- Before adding firmware, capture multiple unmodulated and known-FM zero-span traces at +30 kHz (146.550 MHz, RBW 30 kHz, AUTO, record actual sweep time and points). Suggested initial FM cases: 1 kHz audio at ±1, ±2.5, ±5 kHz and 3 kHz audio at ±2.5 kHz; include weaker levels, especially -50 and -70 dBm. A known AM-only positive control on carrier is useful.
- Replay measured samples on a PC against the calibration curve; compare raw peak, SG5 and SG7 smoothed peaks, sine-only RMS. Check error due to quantization, level changes, carrier drift and noise. Where appropriate use actual sample timing, not inferred sample count alone.
- Proceed to experimental test-tone deviation page only after replay demonstrates acceptable error; no accuracy claim yet, especially not for speech or CTCSS. Avoid increasing flash usage prematurely.

Suggested repo organization: docs/bench-results/0.8.5/ with the original ten small CSVs (90,000 bytes total) and this report. Keep original file names and their mapping. Update hardware-experiments.md and roadmap.md with the results and link to the report. No raw video commit needed.
