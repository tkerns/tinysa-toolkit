# Plan: validate Receiver Test against the IFR 1600

Status: **plan, nothing measured yet.** It can be done with the current firmware and has no fixed date. FM deviation
and CTCSS go first.

Questions:
1. How far is the sensitivity found with the tinySA from the one found with the IFR 1600, on the same radio?
2. How closely can people judge SINAD by ear: how far off on average, how well do they repeat themselves, and how much do
   they differ from each other?
3. Do the synthetic files in `docs/audio/` sound like real receivers at the same SINAD?
4. Does the distortion of the tinySA's FM really cost up to about 1 dB of SINAD sensitivity? That number is only a
   theoretical estimate, from 9-12 % distortion and noise that simply adds in power.

## Method: replace only the source

The same radio, cable, attenuator, audio load and SINAD meter are used twice: once with the tinySA as the generator, once with
the IFR 1600. Only the source changes, so most errors of the setup are the same in both and drop out. The difference of
the two levels at 12 dB SINAD is the error of the tinySA as a source: level, modulation and leakage together.

**Safety:** no transmission at any time. Microphones off, no DSC or AIS transmission, a 60 dB attenuator chain
for a 25 W radio, as in `docs/user-guide/test-a-receiver.md`. The IFR's generator output also has a limit: check the manual.

## Before the measurements

| Check | How | Why |
|---|---|---|
| Attenuator loss at 146, 157 and 446 MHz | IFR generator into the tinySA, with and without it | Its error goes 1:1 into the result |
| Output level of the tinySA, -40 to -80 dBm | On the IFR if its meter reaches that low, else by replacement on a receiver | Never verified so far |
| Deviation and distortion of FM 3k and FM 1.5k | On the IFR | 9-12 % distortion and unsteady deviation seen in 0.7.0 |
| SINAD meter | IFR generator at a strong level: note the best SINAD of each radio | Shows what the radio itself allows |
| SINAD meter filter and load | From the IFR manual. Write down which audio filter is used | SINAD depends on it |

## Measurements

| # | Radio | Frequency | MOD | IFR |
|---|---|---|---|---|
| A | Marine VHF | 156.625 MHz (ch. 72) | FM 3k | 1 kHz, 3.0 kHz |
| B | Amateur, wide | 146.520 MHz | FM 3k | 1 kHz, 3.0 kHz |
| C | Amateur, narrow | 446.000 MHz | FM 1.5k | 1 kHz, 1.5 kHz |

For each radio, with both sources:
1. The level at 10, 12 and 14 dB SINAD on the meter, reached from above and from below.
2. Squelch opens and closes, with the knob not touched between the two sources.
3. Leak check at the lowest level.
4. Repeatability: five times, taking the connectors apart each time, in the order tinySA, IFR, IFR, tinySA and so on. Once more on
   another day.

**Distortion:** the difference between the sources contains the level error too. To separate them, measure the output level
first, and also compare with an unmodulated carrier (the level for 20 dB of noise quieting), where the
distortion of the tone plays no part. Then compare with the estimate of up to 1 dB.

## By ear: several operators

- **Who:** at least three people, five or more is better, with and without radio experience. Everyone uses the same radio,
  loudspeaker, volume and room. Note them as A, B, C, not by name.
- **Blind:** the listener sees neither the level nor the meter. A second person sets a random start level, sometimes from above
  and sometimes from below, and writes down the SINAD on the meter when the listener says "now".
- **Task 1, usable tone:** ten times each, on two days, first without having heard the examples. Then again after listening
  to the synthetic 12 dB file: does the file help?
- **Task 2, which level:** play the levels 8, 10, 12, 14 and 16 dB in random order, five times each. The listener says a number.
- **Task 3, MDS:** five times each.

| Result | Tells |
|---|---|
| Average minus 12 dB, for each person | How far off someone is |
| Spread of one person's ten tries | Repeatability |
| Spread between the averages of the people | How far two operators can differ |
| Day 1 against day 2 | Whether it stays the same |
| Without against with the example file | Whether the files are useful |

Publish the results in dB of SINAD and in dB of level: close to 12 dB SINAD, one dB of level can change SINAD by more than
one dB. With three to five people this gives a first impression, not a statistic for everyone.

## Recordings of real receivers

For each radio, with the **IFR** as the source, at 10, 12 and 14 dB on the SINAD meter:

- From the audio output (accessory, headphone or loudspeaker with its normal load) into an audio interface. Not with a
  microphone. Protect the input: a loudspeaker output can be too strong for it, and must not be grounded on some radios.
- WAV, mono, 48,000 samples a second, 16 or 24 bits, no MP3. Automatic gain, noise reduction and effects off in the PC.
- 15 s each, same volume and same recording level, nothing clipped. Also 5 s of noise only and 5 s with a strong signal.
- Then the same with the tinySA as the source, to hear what its distortion adds.
- Name: `radio-type_156625_FM3k_12dB_IFR.wav`. Note the radio, volume, level, meter reading and filter beside it.
- No voices, call signs or serial numbers in files for the repository.

On the PC: calculate the SINAD of each file and compare it with the meter. Compare the noise over the frequency with
the synthetic files. Then a blind listening test: do people judge 12 dB the same on synthetic and real sounds?

If they differ clearly, add good recordings to `docs/audio/`, clearly marked as recordings, next to the synthetic ones.

## Reporting

- For each radio: tinySA minus IFR in dB, the average and the spread, not only the best value. All readings go into
  `docs/bench-results/`.
- By ear: the average error, the repeatability of one person and the difference between people, each separately.
- Until then the guide is marked "Bench validation pending". Afterwards it states the worst difference found, for the radios,
  frequencies and levels that were tested, and nothing beyond.
- Proposed goal, to be decided before the first measurement: within 2 dB with a meter. If it is worse, find the cause first
  (level, distortion, leakage) and do not just add a correction.

AM, SSB and CW need their own plan: 10 dB (S+N)/N, a different way of listening, and AM depth that read 24-26 % instead of 30 %.
