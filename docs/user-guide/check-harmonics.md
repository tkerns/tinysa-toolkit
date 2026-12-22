# Check harmonics

Harmonics are unwanted signals at 2, 3, 4 and more times the transmit frequency. Harmonic Check measures
the 2nd to the 8th and compares them with the main signal, the fundamental.

**You need** an unmodulated carrier: FM with no audio, or CW with the key down. Modulation makes the
harmonics read too low.

## 1. Connect

Follow [Connect a transmitter safely](connect-a-transmitter.md). Keep the input below -25 dBm.

## 2. Select your attenuator

1. Open **Harmonic Check**.

   ![The setup screen of Harmonic Check](images/harmonics-setup.png)

2. Touch **EXT GAIN** and pick your attenuator. It appears as a negative number: 70 dB of loss is -70.

   ![Choosing an attenuator profile](images/ext-gain-list.png)

This makes "At the source" show the transmitter's real level. The harmonic readings themselves do not
depend on it.

## 3. Find the transmitter

Touch **FUND FREQ** and type the transmit frequency, then transmit. The measurement starts at once.

![Typing the transmit frequency](images/frequency-keypad.png)

Finish with **M** for MHz. The left arrow deletes a digit; **on an empty field it cancels** and closes the
keypad without a change. This works on every number keypad.

Or let the tinySA look for it: transmit, and touch **AUTO FIND**. Check the frequency it found, then touch
**USE THIS**.

![AUTO FIND asks you to confirm the signal](images/harmonics-confirm.png)

*Simulated readings.*

## 4. Read the result

![Harmonic Check results](images/harmonics-result.png)

*Simulated readings.*

Levels are in **dBc**: how far the harmonic is below the fundamental. Here the 2nd harmonic is 51.4 dB
weaker. More negative is better, and a shorter bar is weaker.

| You see | It means |
|---|---|
| -51.4 dBc | Measured |
| ~-73.1 dBc | Approximate: only just above the noise |
| N/D (thr. -76 dBc) | Not detected. It would have been seen above about -76 dBc |
| needs ULTRA | Above 800 MHz. Switch on ULTRA mode: classic CONFIG > MORE > ENABLE ULTRA |
| out of range | Above what this tinySA can receive |

Touch **HOLD** to keep the result on the screen, then stop transmitting.

## 5. Is the harmonic real?

A strong signal makes harmonics inside the tinySA itself. To check, keep transmitting and touch
**DIST CHECK**. The tinySA adds 10 dB of its own attenuation and measures again, which takes some seconds.

![Result of the distortion check](images/harmonics-distortion-check.png)

*Simulated readings.*

| Result | It means |
|---|---|
| stable | The harmonic is probably in the signal you connected |
| SUSPECT | It dropped with more attenuation, so it probably comes from the tinySA. Add external attenuation and measure again |
| inconclusive | Too weak or too unsteady to tell |

Neither result is proof. An attenuator or an adapter can also make harmonics. Touch **LIVE** to return to
measuring.

## If it does not work

| Problem | Try |
|---|---|
| FUNDAMENTAL NOT FOUND | Is the transmitter on? Is the typed frequency right? It must be within about 60 kHz |
| No signal above -60 dBm found | Use less attenuation, but stay below -25 dBm at the input |
| DIST CHECK is gray | It needs a measured fundamental. Transmit and wait for the first result |
| It keeps switching between readings and "Measuring..." | The carrier is modulated. Switch the audio, tone and CTCSS off |
| Amber or red warning | Stop transmitting and add attenuation |

The Toolkit does not judge the result. Compare it with the limits that apply to your transmitter and
band.
