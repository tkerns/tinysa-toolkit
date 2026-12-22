# Hardware experiments: RSSI sampling, FM and CTCSS

What the tinySA Ultra can measure of FM decides which Toolkit features are worth building. This
file records what the code tells us, and the experiments to run on the device (classic interface,
no Toolkit code) before any FM deviation or CTCSS feature is written. Fill in the results tables.

## What the firmware does (from the source)

- **The receiver gives only a signal level.** The Si4468 (Si4463 family) is read through its RSSI
  (`Si446x_readRSSI()` in `si4468.c`: the GET_MODEM_STATUS command). There is no FM demodulator
  output that the firmware uses, so FM can only be measured indirectly: from the spectrum
  (sidebands, Bessel functions) or by **slope detection**, tuning off the carrier so the RBW
  filter's skirt turns frequency changes into level changes.
- **RSSI resolution:** the Si446x reports RSSI in 0.5 dB steps.
- **Zero span, fast path** (`SI446x_Fill()`, used when the sweep time is below 100 ms, trigger
  AUTO, no averaging, no repeat): all 450 points are read in one burst with interrupts disabled,
  a busy-wait delay between reads (`my_microsecond_delay()`, a hardware timer). Shortest sweep
  1.8 ms according to `MINIMUM_SWEEP_TIME`, but the device needs 12.6-13.5 ms (experiments 1 and 3):
  about 28-30 us a reading, 33,000-36,000 readings a second. Each read waits for the chip's CTS (ready) signal, so the spacing can vary
  by a few microseconds; unknown how much.
- **Zero span, 100 ms and longer:** one reading per point in the normal sweep loop, with
  interrupts on; the delay per point is adjusted from the measured sweep time (feedback in
  `sa_core.c`). Spacing about 0.22 ms or more, jitter from interrupts expected to be small.
- **Sweep time measurement:** the firmware measures every sweep with the system tick,
  10 kHz (`CH_CFG_ST_FREQUENCY`): 0.1 ms resolution, 0.1 % of a 100 ms sweep. The clock comes
  from the crystal, so its own error is negligible here.
- **Unknown: the RSSI's own bandwidth.** The chip averages and latches RSSI according to its modem
  settings (`MODEM_RSSI_CONTROL`, set by upstream's configuration tables). Reading faster than the
  chip updates gives repeated values. This decides whether audio-rate FM (1 kHz tone, voice) can
  be followed at all. Experiment 1 measures it.

## Can slope detection give a live FM deviation reading?

The idea: measure the RBW filter's shape with an unmodulated carrier (a normal narrow sweep across
it gives level against offset), tune the zero span to the middle of one skirt, and convert each
RSSI reading back to a frequency offset through that shape. The peak offset over a sweep is the
peak deviation, as a deviation meter shows it, with voice too, not only with one test tone.

Conditions for it to work, each checked by an experiment below:
1. **RSSI fast enough** to follow the modulating audio: at least 3-5 readings per audio cycle
   that really change (experiment 1). For voice up to 3 kHz: an RSSI update rate of 10-15 kHz.
2. **A skirt wide and smooth enough:** the deviation (+/-2.5 or +/-5 kHz) must stay on one side of
   the filter, on a part where the level changes steadily with frequency. That means a wide RBW
   (tens of kHz), where the level changes perhaps 1 dB per kHz: with 0.5 dB steps that is about
   500 Hz resolution, coarse for +/-2.5 kHz. Averaging the peak over many sweeps improves it.
3. **A stable filter shape:** if it shifts with temperature or frequency the conversion is wrong;
   it would be measured again before each reading (the carrier must be unmodulated for that).
4. **No AM on the signal and a known carrier frequency:** AM or a carrier offset reads as
   deviation. The carrier is measured first in a narrow sweep.

Hypothesis, not a specification: a live reading with something like +/-10-20 % accuracy at
+/-2.5-5 kHz, if the RSSI is fast enough. Only experiment 3d below establishes the real accuracy; the Bessel line fit stays the accurate method with a
test tone. Neither method sees CTCSS deviation reliably (too small: 10-15 % of the deviation).

## Experiments (classic interface, IFR 1600 as the source)

Keep the input level around -30 dBm. Nothing here writes to the device's configuration.

### 1. RSSI response speed

IFR: carrier 146.520 MHz, AM 50 %, tone 1 kHz, then 3, 5, 10 and 20 kHz.
tinySA: center 146.520 MHz, span 0 (ZERO SPAN), RBW 100 kHz or more (wider than the AM
sidebands), sweep time 2 ms (fast path), then 5 and 10 ms.
Read: is the tone a clean sine on the trace, and its peak-to-peak height in dB at each tone
frequency. The tone frequency where the height falls by half (in dB) is the RSSI bandwidth.

| Tone | Sweep time | Sine visible? | Peak-peak (dB) | Cycles over the sweep |
|---|---|---|---|---|
| 1 kHz | 2 ms | | | (expect 2) |
| 3 kHz | 2 ms | | | (6) |
| 5 kHz | 2 ms | | | (10) |
| 10 kHz | 2 ms | | | (20) |
| 20 kHz | 2 ms | | | (40) |

### 2. Timing consistency

IFR: AM 50 %, 1 kHz (its tone is accurate). tinySA zero span, RBW 100 kHz, sweep times 10 ms,
50 ms, 99 ms (fast path), 200 ms and 500 ms (normal path).
Read: the number of cycles over the sweep, and with two markers the time between peaks
several cycles apart. Expected cycles = sweep time x 1 kHz. Uneven spacing of the peaks along the
trace shows jitter.

| Sweep time | Expected cycles | Counted | Marker time for 5 cycles (expect 5.00 ms) | Even? |
|---|---|---|---|---|
| 10 ms | 10 | | | |
| 50 ms | 50 | | | |
| 99 ms | 99 | | | |
| 200 ms | 200 (too many to count: use markers) | | | |
| 500 ms | 500 (markers) | | | |

### 3. Slope detection (live FM deviation feasibility)

a. IFR CW (unmodulated) 146.520 MHz. tinySA: center 146.520 MHz, span 100 kHz, RBW 30 kHz (then
   10 kHz). Note the level at -15, -10, -5, 0, +5, +10, +15 kHz from the carrier (markers): the
   filter's skirt. Its steepest smooth part is the operating point.
b. tinySA zero span, center = carrier + the offset of the operating point (e.g. +10 kHz), same
   RBW, sweep time 10 ms. IFR FM, 1 kHz tone, deviation 1, 2.5 and 5 kHz.
c. Read the trace swing (dB, peak to peak) and compare it with the static levels from (a) at
   offset +/- deviation. If they match, the RSSI follows FM and slope detection can work.

| RBW | Deviation | Static levels at offset -/+ dev (dB) | Expected swing | Trace swing | Clean sine? |
|---|---|---|---|---|---|
| 30 kHz | 1 kHz | | | | |
| 30 kHz | 2.5 kHz | | | | |
| 30 kHz | 5 kHz | | | | |
| 10 kHz | 2.5 kHz | | | | |

d. **Repeatability and accuracy against the IFR.** Only if b and c show that the RSSI follows FM.
   For each combination: measure the skirt again (a) at that level and RBW, convert the trace's
   peak swing to deviation through the skirt (by hand: the offsets where the static levels equal
   the trace's highest and lowest readings), repeat five times, and compare with the IFR's set
   deviation (cross-check on the IFR's own deviation meter).
   - Input levels: -20, -30, -40 and -50 dBm (the skirt in dB should not depend on the level,
     but RSSI steps, noise and the chip's AGC might).
   - RBW: 10, 30 and 100 kHz (if offered in zero span), with the operating point chosen for each.
   - Deviation: 1, 2.5 and 5 kHz, 1 kHz tone; once 3 kHz tone at 2.5 kHz.
   Record the mean and the spread of the five readings. Accuracy is the worst mean error plus the
   spread over the combinations a feature would use. A live deviation feature is considered only
   if that accuracy is useful (to be decided together after the results).

| Level | RBW | Set dev. | 5 readings (kHz) | Mean | Spread | Error vs IFR |
|---|---|---|---|---|---|---|
| -30 dBm | 30 kHz | 2.5 kHz | | | | |
| -30 dBm | 30 kHz | 5 kHz | | | | |
| -30 dBm | 10 kHz | 2.5 kHz | | | | |
| -20 dBm | 30 kHz | 2.5 kHz | | | | |
| -40 dBm | 30 kHz | 2.5 kHz | | | | |
| -50 dBm | 30 kHz | 2.5 kHz | | | | |
| -30 dBm | 100 kHz | 5 kHz | | | | |
| -30 dBm | 30 kHz | 1 kHz | | | | |

### 4. CTCSS by slope detection

Operating point as in 3 (RBW 10 kHz is likely better: steeper skirt, the CTCSS deviation is only
about 0.5-0.75 kHz). IFR FM with only the CTCSS tone, 100.0 Hz, deviation 0.6 kHz; then 67.0,
71.9 and 250.3 Hz. tinySA zero span, sweep time 99 ms (fast path, about 10 cycles of 100 Hz),
then 500 ms.
Read: a clean slow sine? Cycles over the sweep; with markers, the time over as many whole cycles
as possible, giving the tone frequency.

| Tone | Sweep time | Sine visible? | Swing (dB) | Measured frequency | Error |
|---|---|---|---|---|---|
| 100.0 Hz | 99 ms | | | | |
| 100.0 Hz | 500 ms | | | | |
| 67.0 Hz | 500 ms | | | | |
| 71.9 Hz | 500 ms | | | | |
| 250.3 Hz | 99 ms | | | | |

Naming the tone needs about +/-0.5 Hz (67.0 and 69.3 are the closest at the low end: 2.3 Hz).

### 5. Bessel carrier null (FM deviation with a test tone)

IFR FM, tone 1.000 kHz, deviation 2.405 kHz (modulation index 2.405, first carrier null), then
5.520 kHz (second null) and 3.00 kHz (no null). tinySA: center 146.520 MHz, span 10 kHz, RBW
300 Hz (or the narrowest that separates the 1 kHz lines).
Read: the carrier line level relative to the unmodulated carrier, and the first sideband levels.

| Deviation | Index | Carrier (dB rel. unmodulated) | Expected | 1st sidebands (dB) | Expected |
|---|---|---|---|---|---|
| 2.405 kHz | 2.405 | | null (below -30) | | -5.7 |
| 3.00 kHz | 3.0 | | -11.7 | | -9.4 |
| 5.520 kHz | 5.520 | | null (below -30) | | -9.4 |

Expected levels are 20 log10 |Jn(index)| of the Bessel functions: J0(2.405) = 0, J1(2.405) =
0.519; J0(3.0) = -0.260, J1(3.0) = 0.339; J0(5.520) = 0, J1(5.520) = -0.340. If the measured
lines match within about 1 dB, a Bessel line fit can give deviation to a few percent.

### 6. RTC backup register retention (for Startup & Session Memory)

Uses upstream's own SAVE SETTINGS, which keeps its state in the same backup registers, so it
needs no new code. PRESET: SAVE SETTINGS checked.
a. Classic analyzer: set START 100 MHz, STOP 110 MHz. Switch off with the power switch (USB
   unplugged), wait 1 minute, switch on: are 100-110 MHz back?
b. The same with a longer wait (an hour or overnight).
c. The same with USB connected while switched off.
d. Set 100-110 MHz, then flash the next firmware with tinySA-App (DFU): after the update, are
   100-110 MHz back? (And with the SD card update, if used.)

| Test | Settings restored? |
|---|---|
| a. power off 1 min, USB unplugged | |
| b. power off 1 h or overnight | |
| c. power off, USB connected | |
| d. firmware update with tinySA-App | |

## Results

Reported by Tom on 2026-12-21. IFR 1600 generator directly into the tinySA Ultra at low level, carrier
146.520 MHz, classic interface of Toolkit 0.8.4, no new measurement code. All values are read from the
screen or from photographs. They show feasibility; **no measurement is validated by them.**
Source: Tom's bench record with photographs,
`docs/bench-results/tinySA-Toolkit-0.8.4-Bench-Record.pdf`. The plan that follows from the results:
`docs/fm-deviation-plan.md`.

### Result 1: RSSI response

RF level **-50 dBm** (not the -30 dBm planned above), AM 50 %, sine, RBW 100 kHz. The shortest sweep
was about 13.4-13.5 ms, not 2 ms.

| Tone | Seen | Cycles | Swing | Readings per cycle (calculated) |
|---|---|---|---|---|
| 1 kHz | clean | 13-14 | 9-10 dB | 33 |
| 3 kHz | clean | about 40 | similar | 11 |
| 5 kHz | recognizable, less regular | about 67 | | 6.7 |
| 10 kHz | poorly resolved | | | 3.3 |
| 20 kHz | apparent aliasing | | | 1.7 |

- AM 50 % should swing 9.5 dB (20 log 3): 1 and 3 kHz agree.
- 450 readings in 13.45 ms is about 33,500 a second, so everything above about 16.7 kHz must alias:
  this explains 20 kHz.
- **The RSSI's own bandwidth is not established.** Above 5 kHz the sampling may be the limit.

### Result 2: timing

AM 50 %. Counted by eye, not a precision check.

| Tone | Sweep | Expected | Counted |
|---|---|---|---|
| 1 kHz | 50 ms | 50 | about 50, evenly spaced |
| 100 Hz | 99 ms requested, 98.4 ms actual | 9.8 | about 10 |
| 100 Hz | 500 ms | 50 | about 50 |

Not done: 10, 99 and 200 ms with 1 kHz, marker times.

### Result 3: slope detection

RBW 30 kHz, IFR at -30 dBm (read as about -30.2 dBm on the carrier). Static levels in zero span,
unmodulated:

| Tuned to | Beside the carrier | Level |
|---|---|---|
| 146.545 MHz | 25 kHz | -37.7 dBm |
| 146.550 MHz (operating point) | 30 kHz | -41.7 dBm |
| 146.555 MHz | 35 kHz | -46.7 dBm |

Average slope about 0.9 dB/kHz; 0.8 on the near side and 1.0 on the far side, so it is curved.

| Audio | Deviation | RF level | Swing measured | Expected |
|---|---|---|---|---|
| 1 kHz | +/-5.0 kHz | -30 dBm | about 9.2 dB | 9.0 dB (static levels) |
| 1 kHz | +/-2.5 kHz | -30 dBm | about 4.5-5 dB | 4.5 dB (average slope) |
| 1 kHz | +/-1.0 kHz | -30 dBm | about 2 dB | 1.8 dB (average slope) |
| 3 kHz | +/-2.5 kHz | -30 dBm | about 4.5-5 dB | 4.5 dB |
| 3 kHz | +/-2.5 kHz | -50 dBm | about the same | 4.5 dB |

Actual sweep about 12.6-12.8 ms. Live FM deviation by a calibrated slope looks **feasible**. Not
established: accuracy, repeatability (part d was not done), other RBW, other frequencies, drift, speech.
The slope was measured at -30 dBm only; at -50 dBm the same slope is assumed.

### Result 4: CTCSS

Same operating point and RBW 30 kHz, IFR at -50 dBm, tone only, deviation +/-0.6 kHz.

| Tone | Sweep | Expected cycles | Counted |
|---|---|---|---|
| 100.0 Hz | 99 ms | 9.9 | about 10, swing about 1 dB |
| 67.0 Hz | 500 ms | 33.5 | about 33-34 |
| 69.3 Hz | 500 ms | 34.7 | about 35 |
| 250.3 Hz | about 99 ms | 24.8 | about 25 |

All four are visible, with clear 0.5 dB steps (1 dB is only two of them). In 500 ms, 67.0 and 69.3 Hz
differ by about one cycle, so counting by eye cannot name the tone. Untested: automatic
identification, false detections, a tone together with voice.

### Result 5: Bessel carrier null

IFR at -50 dBm, 1 kHz sine, span 20 kHz, RBW 200 Hz, automatic sweep.

| Deviation | Carrier measured | Relative | Expected |
|---|---|---|---|
| none | -50.6 dBm | 0 | 0 |
| +/-2.4 kHz | about -85 dBm | about -34 dB | null |
| +/-3.0 kHz | about -62 dBm | about -11.4 dB | -11.7 dB |
| +/-5.5 kHz | about -85 dBm | about -34 dB | null |

First sideband at +/-2.4 kHz: about -55.6 dBm, -5.0 dB relative; expected -5.7 dB. Second sideband at
+/-3.0 kHz: -56.7 dBm, -6.1 dB relative; expected -6.3 dB. Encouraging, but read from photographs and
not a calibrated fit of all sidebands.

### Result 7: noise, slope shape and level on the carrier (0.8.5)

Reported by Tom on 2026-12-21, IFR 1600 direct at low level, classic zero span, RBW 30 kHz, 0 dB attenuation,
sweep about 12.7 ms on the screen. Ten traces of 450 readings, unchanged, and Tom's report with the full tables:
`docs/bench-results/0.8.5-0.8.6/`. All numbers in the report were recomputed from the traces and agree.

**Noise**, unmodulated carrier, 30 kHz beside it:

| Input | Mean | Seen in 450 readings |
|---|---|---|
| -30 dBm | -41.7 dBm | one value only |
| -50 dBm | -62.2 dBm | one value only |
| -70 dBm | -82.2 dBm | three values, 90 % in the middle one: about 0.15 dB RMS of noise before rounding (calculated) |

One value only does not mean no noise: it means the noise stayed inside one 0.5 dB step in that sweep.

**Slope**, three sweeps of 100 kHz: 0.90-0.91 dB/kHz between 25 and 35 kHz, on both sides, at 146.52 and at
446 MHz. After removing the level difference the curves agree within 0.3 dB RMS, 0.75 dB at most. Three
static readings were 0.23 to 0.42 dB above the swept curve. The time between the first and the repeated sweep is
not known, so this is **not** a drift test.

**On the carrier**, unmodulated and with FM +/-5 kHz requested: both traces look the same, -30.2 dBm with two
values. **Not conclusive:** nothing in the FM trace shows that FM was on. FM would touch the edges of the filter
top twice per audio cycle, about 25 times in the sweep; no such pattern is there. Either the top is flat enough,
or the IFR was not modulating. Settled in Result 8: the top is flat enough.

Two further things in the traces, causes unknown:
- Both carrier traces dip by one step for about 13 readings, four times a sweep, about every 113 readings
  (3.2 ms, about 310 Hz). It is there without FM too, so it comes from the tinySA or the IFR, not from the test.
- At +35 kHz neighbouring readings are related (correlation 0.48; 0.19 at -70 dBm). The chip may not deliver a
  fully new value for every reading, so the useful rate may be below 35,400 a second.

### Result 8: known FM on the slope (0.8.7)

Reported by Tom on 2026-12-22. IFR 1600 at 146.520 MHz, -30 dBm unless noted, RBW 30 kHz, zero span at 146.550 MHz,
sweep about 12.7 ms. Traces, Tom's report and two independent calculations: `docs/bench-results/0.8.7/`. Every
figure in the report was reproduced by `verify.py` there. **Feasibility, not accuracy:** one generator, one
frequency, two deviations, single sweeps.

Deviation in kHz, calculated from the traces without the first and last reading (see 1 below):

| Trace | Set on the IFR | Half of highest minus lowest | From RMS x 1.41 | Fitted sine |
|---|---|---|---|---|
| 02, 03 | 2.5, 1 kHz audio | 2.41, 2.41 | 2.39, 2.38 | 2.37, 2.37 |
| 04 | 5.0, 1 kHz | 5.08 | 4.88 | 4.86 |
| 06 | 2.5, **3 kHz** | 2.41 | 2.27 | 2.20 |
| 07 | 2.5, 1 kHz, **-50 dBm** | 2.55 | 2.42 | 2.41 |

The first column looks better than it is. Its ends are two level steps of 0.5 dB, about 0.5 kHz each, so 02, 03 and 06
give exactly the same number. In a simulation one sweep of a perfect 2.5 kHz reads up to 2.7.

**FM on the carrier (05): settles Result 7.** With FM proven on by trace 04, the level on the carrier still moves
by one 0.5 dB step only, 0.39 dB below the unmodulated level on average. AM was not tested.

**1. Smoothing overshoot: mostly one stray reading.** In traces 03, 04, 06 and 07 the last reading does not
continue the curve: it is 2.2 to 8.7 kHz off. The cause is in upstream's code: the fast series fills all 450 readings,
but `Si446x_RSSI()` stops using it one reading early (`buf_end = sweep_points - 1`), so the last point is measured
afterwards, at another moment. It does no harm in normal use. A curve-fit filter turns the jump into a false peak:

| Trace | Set | Curve fit 5, all readings | without the stray one | Curve fit 7, all | without |
|---|---|---|---|---|---|
| 03 | 2.5 | 2.67 | 2.49 | 2.62 | 2.52 |
| 04 | 5.0 | 5.29 | 5.20 | 5.44 | 5.15 |
| 07 | 2.5 | 2.71 | 2.62 | 2.61 | 2.61 |

About 0.1 kHz of overshoot remains: the filter has negative weights and rounds the corners of the 0.5 dB steps upward.

**2. The offset at -50 dBm: a level error, not a frequency error.** The report assumes the carrier went down by
19.48 dB, from one marker reading earlier in the session, when the attenuation was probably still automatic. On the
slope itself the level went down by 20.35 dB. In the 0.8.5 traces the same 20 dB on the IFR gave 20.50 dB. The
missing 0.9 dB explains the whole offset of -1.09 kHz: with 20.35 dB it is -0.17 kHz, as in trace 02. The
deviation then reads 2.69 (peak) and 2.55 (RMS) instead of 2.55 and 2.42, so the good peak figure in the first table
was partly luck. The -50 dBm carrier level was not recorded together with the trace, so this is very likely, not proven.

**3. 3 kHz audio reads 7 to 8 % lower than 1 kHz** (fitted sine; RMS 5 %). The misfit also grows with the speed
of the signal: 0.21, 0.28 and 0.42 kHz for 02, 04 and 06. Both fit a radio chip that renews its level about every 30 us
and averages over the last 60 to 80 us: in a simulation that costs 6 to 10 % at 3 kHz and about 1 % at 1 kHz. Not
proven: the IFR's own deviation may also be lower at 3 kHz. The sine also drifts by about +/-13 us within a
sweep, too little to lower the reading.

Also seen: the calibration curve is worth about 6 to 7 % per dB of level error, and curves from other sessions change
the reading by 4 to 5 %.

### Result 6: backup registers

Not run as described. From the 0.8.4 bench test: Signal Hunt with its frequency, and the Receiver Test
frequency, survived a power cycle. Longer waits, USB connected and a firmware update are open.
