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
  1.8 ms (`MINIMUM_SWEEP_TIME`), about 4 us a sample, so up to about 250,000 readings a second
  for 450 readings. Each read waits for the chip's CTS (ready) signal, so the spacing can vary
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
needs no new code. CONFIG: SAVE SETTINGS checked.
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

Order: the 0.7.1 regression test first, then the experiments one at a time, each reviewed
before the next. No feature is implemented before the results are reviewed.
