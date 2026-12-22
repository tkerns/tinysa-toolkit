# tinySA Toolkit 0.8.6 — device regression addendum

Bench operator: Tom (NL7WK). Session following the 0.8.5 measurements, evening of 2026-12-21 (Alaska time). Firmware 0.8.6, display-fix commit 7148068; screenshot-generator commit 2158970. These are operator-confirmed manual device tests, not emulator results.

| Test | Result |
|---|---|
| Receiver Test at 146.520 MHz, FM 3k, -50 dBm, EXT GAIN 0; RF ON then FREQ keypad | IFR SIG fell immediately to baseline while keypad open — PASS |
| Receiver Test MARK RESULT and BACK | MARK and RX TEST side-menu titles clean, no old title overlap — PASS |
| Harmonic Check, CW 146.520 MHz, IFR -30 dBm | Gray explanatory footer, no flicker — PASS |
| Harmonic Check, IFR levels -20, -8, back to -30 dBm | Amber warning, red warning, normal gray note respectively — PASS |
| Spectral Purity, Signal Hunt narrow and zero span, IFR -30 dBm CW | Gray notes and no flicker — PASS |
| Attenuator Profiles Loss/EXT GAIN row and Harmonic Check EXT GAIN profile list | No clipped gain values or profile names on existing profiles — PASS |
| Self-tests with coax disconnected | 14/14 — PASS |

No further problems were reported during this short run. All three 0.8.6 display fixes passed on hardware. The earlier 0.8.5 tests remain recorded in the accompanying report; the complete Last Tool / MOD / EXT GAIN / button-state regression suite was not independently repeated on 0.8.6. Real screenshot exports for emulator comparison are still optional/pending; screenshots produced by the emulator are not RF measurements.

## Handoff

Please independently verify the accompanying CSV analysis, archive the ten unmodified traces and both reports, mark the tested 0.8.5/0.8.6 items accurately in the roadmap, and update hardware-experiments.md. The original 0.8.5 report proposes next measurements; assess whether they are the minimum useful set. In particular, the repeat's exact elapsed time is unknown, the carrier FM trace cannot alone prove that FM was enabled, and the 0.0 dB observed RMS captures do not establish zero analog noise. Do not promote the results to RF accuracy validation or implement live FM/CTCSS yet. Review the two usability observations (FREQ cancel and Harmonic Check re-centering on FM) and recommend priorities before editing firmware. The screenshot generator is a valuable PC-only tool; retain simulated-value labels and no firmware flash cost.
