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
| Version identification | 0.1.0 | Bench-tested | VERSION screen, `info`, tinySA-App, 14 self tests |
| Toolkit home screen and navigation | 0.2.0 | Bench-tested | open: generator -> Toolkit output off, `menu` numbers, row usability with gloves |
| Band Scan (amateur bands and services, receive only) | 0.2.0 | Bench-tested | open: EXT GAIN cleared, 23 cm with ULTRA on and off |
| Harmonic Check | 0.3.0 | Bench-tested | IFR 1600 146.520 MHz -30 dBm: read 146.5199 MHz, -30.3 dBm; -10 dB step followed; dBc stable with external attenuator changes. Open: dBc against known harmonics, UHF and ULTRA range, fundamental switched off, `threads` |
| Analyzer distortion check (in Harmonic Check) | 0.4.0 | Bench-tested | IFR 1600 at 146.520 MHz, -30 dBm: fundamental 146.5199 MHz, -30.3 dBm; +10 dB internal step (6 to 16 dB), restore reported; H2 -28.3 dBc (+0.0 dB), H3 -44.4 dBc (+0.7 dB), H5 -55.6 dBc (+1.0 dB) stable; H4 inconclusive. CANCEL returned to live measurements. Open: independent verification of auto/manual restore, USB override, suspected-distortion case using a suitable controlled test |
| RF Calculator (dBm, W, V RMS at 50 ohm; attenuator arithmetic) | 0.4.0 | Bench-tested | Tom confirmed power, voltage and attenuation calculations: 0, +30, +50 and -60 dBm, reverse entry of 5 W, source +36.99 dBm with 40 or 70 dB loss and -30 dBm target. Open: keypad cancel, separate regression check of analyzer settings, unit entry/display edge cases |
| Repeater tools | | Planned | |
| RF power with external attenuation | | Planned | |
| Attenuator Profiles (8 named losses, picked with EXT GAIN) | 0.5.0 | Implemented | own flash page 0x0803F800, explicit SAVE with read back; to bench-test: save, power cycle, profiles back; name shown and cleared on another EXT GAIN (keypad, USB `ext_gain`); cancel on name and loss keypads; Harmonic Check / Spectral Purity levels with a profile. Next milestone: profiles survive a firmware update. Not tested: `clearconfig` (it would erase the calibration). Deferred: power rating and warnings, SD import/export |
| Spectral Purity (close-in, 200 kHz / 2 MHz / 20 MHz) | 0.5.0 | Implemented | 6 strongest peaks in dBc with offsets, carrier lock, bounded skirt exclusion; to bench-test: a known sideband or spur (IFR 1600 modulation off, a second generator), carrier off and back, a second signal near the carrier does not take over, clamped range near 1 MHz, the three spans, HOLD/RUN, EXT GAIN |
| FM deviation | | Planned | upstream MEASURE > FM |
| CTCSS frequency and deviation | | Planned | |
| Receiver sensitivity | | Planned | uses the signal generator |
| Signal hunt (interference hunting) | | Planned | reuse `tk_peaks()` (0.5.0) |
| Occupied bandwidth | | Planned | upstream MEASURE > OCCUPIED BW |
| Adjacent channel power | | Planned | upstream MEASURE > CHANNEL POWER |
| Simplified RF generator | | Planned | |
| Better touch navigation (tile interface) | | Planned | decided after more use of the form rows |

## Bench-test record: 0.4.0 (2026-12-20)

Firmware commit: `584f09c677b2d8359ed3ec2fa38261ae4b421b71`. Both milestone 5 features passed functional bench tests. The distortion classifications are conditional evidence, not proof of harmonic origin or a calibration of the analyzer. No RF measurement is promoted to Validated by these tests. Flash budget reported for the clean-equivalent build: 224,224 B used, approximately 21.0 KB available.
