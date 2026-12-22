# Plan: live FM deviation and CTCSS

Status: **proposal, nothing built.** Steps 1 to 3 are done; the recommended design is below. Based on the bench results in `docs/hardware-experiments.md`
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
- **The level must be followed**: 1 dB of change is 6 to 7 % of the reading (measured curve; 5 % in this model).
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

## Recommended design (2026-12-22, after the traces with known FM)

Based on Result 8 in `docs/hardware-experiments.md`. Where it differs from the sections below, this one counts.
Page **FM DEVIATION**, marked EXPERIMENTAL and **test tones only**: no speech, no CTCSS, no accuracy claim.

**1. Calibrate** on the unmodulated carrier. RBW 30 kHz, attenuation manual and fixed until the page is left.
- One sweep of 100 kHz. The carrier is the middle between the two points 10 dB down, not the marker: the top is
  flat for several kHz. On the three correct curves of 0.8.5 that was right within 0.12 kHz.
- 21 points on **each side**, 20 to 40 kHz, each the average over +/-1.5 kHz, straight lines in between. On the
  traces this gives the same as the fitted curve within 0.07 kHz. 84 bytes of RAM, nothing stored in flash.
- Refuse the calibration if a side does not fall steadily or the slope at 30 kHz is not 0.8 to 1.0 dB/kHz.
- Then two sweeps on the slope: what they read without FM is shown as the floor.

**2. Measure on both sides of the carrier**, in turn. This is the main change. A level change moves both sides the
same way, a frequency change moves them in opposite ways, so two averages give both. No carrier reading is needed,
which was the weak point of trace 07. Tried on two unmodulated 0.8.5 traces: 0.02 kHz and 0.36 dB, where one side alone
would have said 0.42 kHz off frequency. **Not yet tried with FM.** This only holds while the signal is steady: see
"Limitation" below.
- Upstream's fast zero span, unchanged, 4 sweeps a side, **alternating** in the order above, below, below, above, below,
  above, above, below. **Leave out the last reading of every sweep.**
- **Stability check**: the average levels of the four sweeps of one side must be within 0.5 dB.
- The two sides must agree on the deviation.

**3. Show**, all separate:
- **Deviation**: half of highest minus lowest, the middle value of the sweeps, **without a filter**
- **From RMS**, for a sine: steadier, because it uses all readings
- **Carrier offset** and **level change** since the calibration, never silently removed
- Up and down peaks around the average

**Why no filter.** The curve fit over 5 is dropped as first choice. On these traces it only adds 0.07 to 0.12 kHz, and on
the noisy unmodulated trace at -70 dBm it does not help: 0.54 kHz false deviation with and without. An average of 3
cannot overshoot, but costs 7 % at 3 kHz.

**3 kHz audio** reads about 7 % low. Do not correct it: the cause is not proven. State it on the guide page.

**4. No number, but a reason**, when: not calibrated; a reading leaves the 20-40 kHz curve; the level changed by more
than 3 dB; the offset is over 2 kHz; the sides, or peak and RMS, differ by more than 15 %; the floor is over
0.4 kHz; the signal changed during the measurement (stability check). These limits are starting values to test, not results.

**AM** is not covered: it reads as deviation (5 % AM is about 0.5 kHz) and moves both sides alike. A look at the carrier
itself can show it, because FM moves that by one step only. The limit needs a trace with 10 % AM first.

**Order of work**, each step reviewed before the next:
1. The calculation alone, in C with whole numbers, no page. Run the compiled code in the PC emulator on the
   archived traces and compare with `verify.py`: within 0.05 kHz. Nothing to flash.
2. Traces of both sides with FM, and of AM, with 0.8.7. Repeat the first side after the second (above, below, above):
   minutes pass between saved traces, so a level change in between would look like a carrier offset.
3. The stability check in `toolkit_fm.c`, tested on the PC.
4. The page, using that code. Estimated 3.5 to 4.5 KB for the whole tool, of the 5,884 B that can be spent (see Flash).
   Stop and review if the build passes 4.5 KB.
5. Bench, short: both sides with 1 kHz at 1.0, 2.5 and 5 kHz, at -30 and -50 dBm; 3 kHz at 2.5; 10 % AM without FM;
   the IFR moved by 1 kHz on purpose.
6. Only then decide on the validation (step 5 of "Steps" below) and on speech.

### Step 1 done: the calculation (2026-12-22)

`toolkit_fm.c`, compiled with the firmware's compiler and run in the PC emulator: `tools/fm-test/`. **It is not in the
firmware.** All checks pass, with nine sets of random numbers.

| Real traces, kHz | Set | Peak | From RMS | Average | `verify.py` |
|---|---|---|---|---|---|
| 02, 03 | 2.5 | 2.43, 2.43 | 2.42, 2.41 | -0.18, -0.15 | 2.41 / 2.39, 2.38 |
| 04 | 5.0 | 5.09 | 4.88 | -0.11 | 5.08 / 4.88 |
| 06, 3 kHz audio | 2.5 | 2.43 | 2.30 | -0.19 | 2.41 / 2.27 |
| 07, -50 dBm, level from the slope | 2.5 | 2.70 | 2.57 | -0.17 | 2.69 / 2.55 |
| 0.8.5, no FM, both sides | 0 | 0.14 | 0.02 | -0.13 | |

- The C code agrees with a second program of the same method within 0.001 kHz, with `verify.py` within 0.03 kHz.
- **Both sides with FM is only simulated**: no such traces exist. There it follows a level change of 2 dB and a carrier
  1.5 kHz off without an error in the deviation. One result can be 0.2 kHz off, because of the 0.5 dB steps.
- At -70 dBm the simulated peak reads 0.3 kHz high (worst 0.5); from RMS it is right. **Show RMS beside the peak.**
- It uses `float`, not whole numbers as planned: this processor calculates them in hardware, and the code is simpler.

Found on the way, changes to the design above:
- **Calibrating with FM on** can go unnoticed: about 1 in 5 at 2.5 kHz, half at 1 kHz. So the sweeps after the calibration
  are a check, not only a floor to show: more than 0.4 kHz from RMS refuses the calibration. That found every simulated
  case from 1 kHz up, and nearly all at 0.5 kHz.
- 0.4 kHz instead of 0.3 is the smallest difference that counts: a steady carrier between two level steps already gives 0.38.
- The sides are compared by RMS only. Their peaks can differ by a whole step.
- **AM is not recognised at all**: 5 % reads as 0.5 kHz and 10 % as 1.0 kHz, with status OK. The page needs the look
  at the carrier, and the trace with 10 % AM, before anyone relies on it.

Cost: 2,028 bytes of flash plus a little alignment, 368 bytes of RAM, under 200 bytes of stack, about 40,000 instructions
a result (about 1 ms). **The estimate for the whole tool was too low:** with a page of 1.5 to 2.5 KB it becomes 3.5 to 4.5 KB
of the 5,884 B, not 2.0 to 2.8. What that leaves: see Flash.

### Limitation: a level change between the two sides (2026-12-22)

Found in Tom's independent test of `toolkit_fm.c`, reproduced here. The calculation assumes that both sides see the same
level. If the level changes by 2 dB after the sweeps above and before those below, half of the change is taken for a
level change and half for a frequency change: **1.1 kHz of false carrier offset, status OK**, 50 times out of 50. In general:
false offset = half the level change / 0.9 dB per kHz. The deviation itself stays right within 0.1 kHz. From the averages of two
sides alone this cannot be told from a real offset, so no change of the calculation can repair it.

The remedy is in how the sweeps are taken. Simulated with the unchanged C code (2 x 25 results a case, 2.5 kHz, 1 kHz tone),
largest false offset in kHz:

| Order (A above, B below) | 2 dB step in the middle | 2 dB step at any moment | 2 dB steady drift | 0.5 dB step at any moment |
|---|---|---|---|---|
| AAAA BBBB | **1.11** | 1.09 | 0.64 | 0.29 |
| AB AB AB AB | 0.03 | 0.28 | 0.17 | 0.08 |
| **ABBA BAAB** | 0.03 | 0.32 | **0.02** | 0.09 |

- **Alternating alone is not enough**: 0.3 kHz can remain, still often with status OK. It does bring a change into the sweeps of
  one side, where it can be seen: with AAAA BBBB a step in the middle is invisible.
- **The check**: highest minus lowest average level of the sweeps of one side. Steady signals gave 0.10 dB at most with 1 and
  3 kHz tones, 0.32 dB with 300 Hz. A 1 dB step always gave 0.98 dB or more. With 0.5 dB as the limit all steps of 1 dB and
  the 2 dB drift are refused. Smaller changes can pass and then leave up to about 0.1 kHz.
- ABBA BAAB is the choice: it cancels a steady drift, and needs 5 changes of side instead of 7.
- A carrier that jumps by 1 kHz gives the same picture (0.87 dB or more). The page should say SIGNAL CHANGED, not name a cause.
- **Not caught**: a level that changes in step with the changes of side, and one that changes within a sweep (not simulated).
- Not measured: the time for a change of side on the tinySA. The longer it takes, the more a signal can change.
- Cost: 16 bytes of RAM for the averages, an estimated 100 to 150 bytes of flash, within the estimate for the tool.

It also weakens an earlier result: the two 0.8.5 traces of both sides were saved one after the other, so their 0.02 kHz
does not prove that the level was the same for both.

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
| Peak | Changed: no filter, see the recommended design. The highest and lowest offset. For a test tone also the value from RMS: if the two disagree, noise or distortion is present |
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
- Curve fit over 5 was the first choice here. **On real traces it did not help**: see the recommended design.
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
| Used by 0.8.7 | 234,756 |
| Free | 11,004 |
| Spendable above the 5 KiB reserve | **5,884** |
| FM deviation, whole tool (estimate) | 3,500-4,500 |
| of which the calculation (measured, not in the firmware yet) | 2,028 |
| Left after FM deviation | about 1,400-2,400 |
| CTCSS frequency (estimate) | 1,500-2,000 |
| Left after both | about -600 to +900 |

CTCSS only fits if FM deviation stays at the low end. Repeater tools, occupied bandwidth and adjacent channel power need
another 3 to 4.5 KB and do not fit beside them without removing something. The older estimate of 2,000-2,600 B for FM
deviation was made before the calculation was written. RAM: the measured points are already in upstream's trace
buffer; the calculation keeps 368 B, 384 B with the stability check.

## Steps, each reviewed before the next

1. **Retest 0.8.5** (the four fixes): **done, passed** on 2026-12-21.
2. **Mostly done** (Result 7 in `docs/hardware-experiments.md`): a and c passed, 446 MHz has the same slope; b is not
   conclusive (settled by Result 8), the 30 minute repeat is open. **Short bench session, no new code**, classic zero span, RBW 30 kHz, 146.520 MHz:
   a. Noise: IFR unmodulated, on the slope at 146.550 MHz, -30, -50 and -70 dBm: height of the trace.
   b. AM check: on 146.520 MHz itself, FM off, then +/-5 kHz: does the level stay flat?
   c. The slope: static level every 2.5 kHz from +20 to +40 kHz, and from -20 to -40 kHz.
   d. The same slope after 30 minutes, and at 446 MHz.
3. **Done** (Result 8), with seven of the ten traces; +/-1.0 kHz, -70 dBm and AM are open. **Traces to the PC.** Save zero span traces at known deviations and test the calculation on the PC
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
