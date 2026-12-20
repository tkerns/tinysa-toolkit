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
| Analyzer distortion check (in Harmonic Check) | 0.4.0 | Implemented | milestone 5; to bench-test: attenuation restored (auto and manual), USB change cancels and keeps it, CANCEL, a known external harmonic stays stable, an overdriven input shows SUSPECT |
| RF Calculator (dBm, W, V RMS at 50 ohm; attenuator arithmetic) | 0.4.0 | Implemented | math only, changes no setting; to bench-test: conversions against known values (0 dBm = 1 mW = 223.6 mV), unit switching, m/u keys, a cancelled keypad changes nothing, analyzer settings unchanged after use |
| Repeater tools | | Planned | |
| RF power with external attenuation | | Planned | |
| Attenuator profiles | | Planned | named EXT GAIN values; persistent settings format to be discussed first |
| Spectral purity / spurious emissions | | Planned | |
| FM deviation | | Planned | upstream MEASURE > FM |
| CTCSS frequency and deviation | | Planned | |
| Receiver sensitivity | | Planned | uses the signal generator |
| Signal hunt (interference hunting) | | Planned | |
| Occupied bandwidth | | Planned | upstream MEASURE > OCCUPIED BW |
| Adjacent channel power | | Planned | upstream MEASURE > CHANNEL POWER |
| Simplified RF generator | | Planned | |
| Better touch navigation (tile interface) | | Planned | decided after more use of the form rows |
