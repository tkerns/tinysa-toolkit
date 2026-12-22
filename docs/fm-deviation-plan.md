# Plan: live FM deviation and CTCSS

Status: **proposal, nothing built.** Based on the bench results in `docs/hardware-experiments.md`
(section Results). Nothing here is an accuracy claim. A reading may only be called accurate after the
validation in step 5.

Goal: the deviation of a repeater transmitter with voice, through an RF sampler and attenuators.

## How it would work

The receiver gives only a signal level, no demodulated audio. Tuned about 30 kHz beside the carrier
with RBW 30 kHz, the carrier sits on the slope (skirt) of the filter: when its frequency moves, the
level moves. Measured slope: about 0.9 dB per kHz. Each level reading is converted back to a frequency
offset through the measured shape of that slope. The largest offsets, up and down, are the deviation.

One zero span sweep is 450 readings in about 12.7 ms: about 35,000 a second, or 12 per cycle at 3 kHz.

## Simulation

A PC model with the slope through the three static levels of experiment 3 and 0.5 dB steps, 20 sweeps
per case. It models only what is listed, so it shows which errors matter, not what the tinySA will do.

| Case | Set | Raw peak | From RMS (sine only) |
|---|---|---|---|
| 0.5 dB steps only | 1.0 kHz | 0.96 +/-0.14 | 1.00 +/-0.06 |
| | 2.5 kHz | 2.51 | 2.51 |
| | 5.0 kHz | 5.00 | 5.01 |
| plus 0.5 dB RMS noise | 1.0 kHz | **2.06** | 1.30 |
| | 2.5 kHz | **3.46** | 2.63 |
| | 5.0 kHz | **5.94** | 5.08 |
| level changed by -3 / -1 / +1 / +3 dB | 2.5 kHz | 2.19 / 2.39 / 2.64 / 2.99 | same |
| 5 % / 10 % AM as well | 2.5 kHz | spread +/-0.33 / +/-0.55 | same |
| 5 % / 10 % AM, no FM | 0 | 0.51 / 0.93 | same |

What follows from it:
- The 0.5 dB steps are not the main problem.
- **Noise is**: a raw peak reading comes out about 1 kHz too high. The readings need smoothing first.
- **The level must be followed**: 1 dB of change is about 5 % of the reading.
- **AM reads as deviation**: 5 % AM looks like about 0.5 kHz.

### With the measured noise (2026-12-21)

The bench gave far less noise than the 0.25 and 0.5 dB assumed above: about 0.15 dB at -70 dBm, and too little to
see at -30 and -50 dBm (0.05 dB is assumed below). The same model with the slope measured on the bench, 16
sweeps per case, average reading in kHz:

| Noise | Set | Raw peak | Curve fit 5 | Curve fit 7 | From RMS (sine only) |
|---|---|---|---|---|---|
| 0.05 dB | no FM | 0.13 | 0.11 | 0.09 | 0.06 |
| | 1.0 kHz | 1.13 | 1.14 | 1.12 | 1.02 |
| | 2.5 kHz, 1 / 3 kHz audio | 2.56 / 2.57 | 2.59 / 2.65 | 2.58 / 2.58 | 2.51 / 2.51 |
| | 5.0 kHz | 5.10 | 5.11 | 5.12 | 5.01 |
| 0.15 dB | no FM | 0.53 | 0.43 | 0.35 | 0.28 |
| | 1.0 kHz | 1.40 | 1.33 | 1.25 | 1.05 |
| | 2.5 kHz, 1 / 3 kHz audio | 2.88 / 2.88 | 2.79 / 2.80 | 2.74 / 2.70 | 2.52 / 2.52 |
| | 5.0 kHz | 5.31 | 5.29 | 5.24 | 5.02 |

- Noise is no reason to stop. At -50 dBm and above the peak reads about 0.1 kHz high, at -70 dBm 0.2-0.4 kHz.
- With little noise, smoothing hardly matters: the 0.5 dB steps remain. Decide on real traces.
- This is still a model. It assumes independent readings and no AM; no accuracy follows from it.

## Design choices

| Issue | Proposal |
|---|---|
| Calibration | From an unmodulated carrier: find it, then sweep the slope and keep about 20 points in RAM, not in flash. Convert through this curve, not one dB/kHz figure: the slope went from 0.8 to 1.0 dB/kHz within 10 kHz |
| Calibration on a repeater | It needs a moment without modulation. To test: whether a curve measured once on the IFR still holds at another frequency, level and temperature |
| Carrier frequency | Measured by the tinySA itself in the calibration, so its own reference error cancels. A later drift moves the operating point: watch the average offset |
| Level changes | Compare the level on the carrier with the level at calibration, between measurements. Correct small changes; ask for a new calibration after large ones |
| Unwanted AM | On the carrier, at the flat top of the filter, FM hardly changes the level but AM does. A check there gives an AM figure to warn with |
| RSSI steps | 0.5 dB is about 0.55 kHz here. Smoothing over a few readings also reduces this |
| Sampling | Upstream's fast zero span, unchanged. Between two sweeps nothing is measured, so voice peaks are missed: hold the highest peak over several seconds |
| Peak | A 5-point curve-fit filter, not a plain average (see Smoothing), then the highest and lowest offset. For a test tone also the value from RMS: if the two disagree, noise or distortion is present |
| Confidence | No single percentage. Plain states: NOT CALIBRATED, LEVEL CHANGED, AM PRESENT, OUT OF RANGE (swing leaves the calibrated curve), TOO NOISY. No number is shown when the curve does not cover it |
| Nearby signals | The filter is centred 30 kHz beside the carrier, on or near the next channel. A signal there spoils the reading. Direct sampling at the transmitter avoids most of this; offer the other side too |
| Input level | Receiver input only through the sampler and attenuators; the existing level warnings and EXT GAIN profiles apply |

The page would carry the word EXPERIMENTAL until step 5 is passed.

## Smoothing and real peaks

Smoothing lowers noise, but also lowers fast audio, so real deviation peaks would read too low. How much
is left of a sine at 35,400 readings a second (calculated), and how much noise remains:

| Filter | 1 kHz | 2 kHz | 3 kHz | 5 kHz | Noise left |
|---|---|---|---|---|---|
| none | 100 % | 100 % | 100 % | 100 % | 100 % |
| average of 3 | 99 % | 96 % | 91 % | 76 % | 58 % |
| average of 5 | 97 % | 88 % | **74 %** | 37 % | 45 % |
| **curve fit over 5** | 100 % | 100 % | **99 %** | 95 % | 70 % |
| curve fit over 7 | 100 % | 99 % | 97 % | 81 % | 58 % |
| curve fit over 9 | 100 % | 98 % | 92 % | 54 % | 51 % |

"Curve fit" is a Savitzky-Golay filter: a parabola through the readings instead of their average, so a
rounded peak keeps its height. The cost is the same as an average: fixed whole-number weights
(-3, 12, 17, 12, -3, divided by 35).

Simulated reading for a real +/-2.5 kHz:

| RSSI noise (RMS) | Filter | 1 kHz audio | 3 kHz | 5 kHz | No FM at all |
|---|---|---|---|---|---|
| none | average of 5 | 2.41 | 1.93 | 1.00 | 0 |
| | curve fit over 5 | 2.55 | 2.57 | 2.48 | 0 |
| | curve fit over 7 | 2.56 | 2.51 | 2.10 | 0 |
| 0.25 dB | none | 2.90 | 2.96 | 2.99 | 0.69 |
| | curve fit over 5 | 2.84 | 2.81 | 2.71 | 0.56 |
| | curve fit over 7 | 2.77 | 2.69 | 2.31 | 0.46 |
| 0.5 dB | none | 3.40 | 3.43 | 3.52 | 1.39 |
| | curve fit over 5 | 3.16 | 3.13 | 3.06 | 1.02 |
| | curve fit over 7 | 3.01 | 2.99 | 2.58 | 0.83 |

- **A plain average of 5 is ruled out**: it loses a quarter of a real 3 kHz peak.
- **Start with the curve fit over 5**, and compare 7 on real data.
- **No filter removes the noise error.** With 0.5 dB of noise even the best one still reads about 0.5 kHz
  too high. The unmodulated carrier shows how large this is ("No FM at all"), so it can be measured during
  calibration. Whether subtracting it is reliable must be tested; otherwise show TOO NOISY.
- **Too low can look right:** an average that loses real peaks can hide the noise error. Validation must
  therefore include 3 kHz audio and a noisy level, not only 1 kHz.
- Not in the model: averaging inside the receiver chip itself. The bench gave about the same swing at
  1 and 3 kHz, read by eye to about 10 %.

## CTCSS frequency, after FM deviation

Same operating point, now for the tone. A Goertzel filter per tone (a small calculation that measures
one frequency) for each of the 50 tones. The closest two are 2.3 Hz apart (67.0 and 69.3).

Simulated: tone +/-0.6 kHz, voice-like noise filtered at 300 Hz, 0.3 dB noise, each tone once.
"Margin" is the strongest tone against the median of all.

| Time | Sampling | Voice | Named right | Lowest margin with tone | Highest without tone |
|---|---|---|---|---|---|
| 0.5 s | 889 a second, as upstream's slow zero span | +/-4 kHz | 50 of 50 | 4.5 | 3.9 |
| 1.0 s | 889 a second | +/-4 kHz | 50 of 50 | 6.3 | 3.3 |
| 0.5 s | 8,000 a second, averaged by 8 | +/-4 kHz | 50 of 50 | 29.4 | 4.9 |
| 1.0 s | 8,000 a second, averaged by 8 | +/-4 kHz | 50 of 50 | 42.8 | 3.5 |

- **Alias rejection:** at 900 readings a second, voice above 450 Hz folds down onto the tones.
  Upstream's slow zero span is therefore too close to false detections. Reading at about 8,000 a
  second and averaging by 8 keeps a wide margin.
- **It needs a new sampling loop** of about 1 s. That loop is the main risk: it must not disturb USB,
  touch or the watchdog. RSSI reading itself stays upstream's.
- **Fixed point:** 1,000 averaged values and 50 tones is 50,000 small steps, little work for this
  processor. Integers with 14 fraction bits and 64-bit products avoid overflow. The state for 50 tones
  is about 400 B if it runs live, against 4.5 KB of free RAM.
- **Rules for naming a tone:** a clear margin, also against the second best tone, the same answer
  twice, else "no tone". Real voice with content below 300 Hz and DCS signals are not in the model.
- CTCSS deviation stays out: 0.6 kHz was only about 1 dB, two RSSI steps.

## Bessel method

Kept as a possible precision test with a single tone, not for voice. A guided version could simply
show the carrier level and tell when it vanishes (+/-2.405 kHz with a 1 kHz tone). It could also check
the slope method.

## Flash

| | Bytes |
|---|---|
| Used by 0.8.6 | 234,716 |
| Free | 11,044 |
| Spendable above the 5 KiB reserve | **5,924** |
| FM deviation (estimate) | 2,000-2,600 |
| CTCSS frequency (estimate) | 1,500-2,000 |
| Left for Repeater Tools and the rest | about 1,300-2,400 |

The remaining planned features do not all fit in that. RAM: the measured points are already in
upstream's trace buffer; the curve takes under 100 B.

## Steps, each reviewed before the next

1. **Retest 0.8.5** (the four fixes): **done, passed** on 2026-12-21.
2. **Mostly done** (Result 7 in `docs/hardware-experiments.md`): a and c passed, 446 MHz has the same slope; b is not
   conclusive, the 30 minute repeat is open. **Short bench session, no new code**, classic zero span, RBW 30 kHz, 146.520 MHz:
   a. Noise: IFR unmodulated, on the slope at 146.550 MHz, -30, -50 and -70 dBm: height of the trace.
   b. AM check: on 146.520 MHz itself, FM off, then +/-5 kHz: does the level stay flat?
   c. The slope: static level every 2.5 kHz from +20 to +40 kHz, and from -20 to -40 kHz.
   d. The same slope after 30 minutes, and at 446 MHz.
3. **Traces to the PC.** Save zero span traces at known deviations and test the calculation on the PC
   with real data. No flash, and the method can be changed freely. Over USB this needs Tom's go-ahead
   for the exact commands; saving to the SD card is the alternative.
   The smallest useful set, all in **one session**: RBW 30 kHz, IFR -30 dBm unless noted, one CSV each:

   | # | Tuned to | IFR | Why |
   |---|---|---|---|
   | 1 | 146.520, span 100 kHz | unmodulated | the calibration curve |
   | 2 | 146.550, zero span | FM 1 kHz, +/-1.0 kHz | smallest deviation |
   | 3, 4 | 146.550 | FM 1 kHz, +/-2.5 kHz, twice | repeatability |
   | 5 | 146.550 | FM 1 kHz, +/-5.0 kHz | largest deviation; proves that FM is on |
   | 6 | **146.520**, IFR untouched after 5 | the same FM | the open question of test b |
   | 7 | 146.550 | FM 3 kHz, +/-2.5 kHz | do fast peaks survive |
   | 8, 9 | 146.550 | as 3, at -50 and -70 dBm | does the curve of -30 dBm hold |
   | 10 | 146.520 | AM 1 kHz, 10 %, no FM | is AM seen |

   A photo of each screen shows the sweep time; the 1 kHz tone in the trace also gives the real reading rate. Not
   needed now: 446 MHz again, more unmodulated noise traces, the 30 minute drift test (before step 5).
4. **Experimental FM page** with calibration, live deviation, peak hold and the warnings above. Test
   tones only.
5. **Validation against the IFR**: -20 to -60 dBm; +/-1, 2.5, 3.5 and 5 kHz; 300 Hz, 1 kHz and 3 kHz;
   five readings each, on two days. Watch for readings that fall as the audio frequency rises. The worst error found becomes the stated accuracy, or the feature
   is dropped.
6. **Speech**, compared with the IFR's peak deviation meter, then on a repeater through the sampler.
7. **CTCSS frequency**, first on captured data as in step 3.

Stop after step 2 or 3 if the noise or the drift of the slope is too large.
