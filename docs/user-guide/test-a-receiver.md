# Test a receiver

How weak a signal can your radio still hear? Receiver Test sends it a weak, adjustable FM tone through a cable. You
turn the level down until the tone almost disappears in the noise.

The main example is a **marine VHF radio on board, channel 72 (156.625 MHz)**, without a service monitor. Settings
for amateur radios are [further down](#amateur-radios).

> **Bench validation pending.** This guide was written from the firmware and has not yet been checked with a radio beside
> a service monitor. Treat the results as estimates. [What is planned](../receiver-sensitivity-validation.md)

> **Never transmit while the radio is connected.** Even 1 W is about 250 times more than the tinySA can take. Do
> [step 1](#1-make-the-radio-safe) first, every time.

## What this test tells you

| You can | You cannot |
|---|---|
| See if a radio is roughly as sensitive as it should be | Prove that it meets its specification |
| Compare two radios, or the same radio before and after a repair | Compare your result exactly with a service monitor |
| Find a deaf receiver or a bad squelch setting | Judge the antenna or its cable: they are not in the test |

**By ear is an estimate.** 12 dB SINAD is a measurement that needs an audio meter. The tinySA does not measure your
radio's audio. When you listen and touch **12dB SINAD BY EAR**, you store the level at which *you* found the tone
usable. The page marks it "by ear".

## What you need

- A tinySA Ultra with the Toolkit, charged.
- **60 dB of attenuation, 50 ohm**, for a 25 W marine radio: a **40 dB power attenuator rated for 50 W or more** at the
  radio, and a 20 dB attenuator between it and the tinySA.
- A short, good coax cable and the right adapters. Marine radios usually have an SO-239 socket (for a PL-259 plug).
- A second radio to keep watch while the ship's radio is off its antenna.
- Something to write on. Results are not kept.

The attenuators have two jobs: they make the signal weak enough, and they limit the damage if the radio does transmit.
They are a safety net, not permission: **never transmit into the tinySA on purpose.**

![tinySA, cable, 20 dB attenuator, 40 dB power attenuator on the radio, and the radio](images/receiver-connection.svg)

| Attenuation | If a 25 W radio transmits, the tinySA gets | |
|---|---|---|
| none | +44 dBm | Can destroy the input |
| 30 dB | +14 dBm | Above the +6 dBm limit |
| 40 dB | +4 dBm | Only 2 dB below the limit |
| **60 dB (40 + 20)** | -16 dBm | Recommended for 25 W |

Check the chain before you use it:

- **Power:** the attenuator at the radio takes nearly all the power, so it needs the 50 W rating. The 20 dB one behind it
  gets only a few milliwatts. A small attenuator directly on the radio burns out, and then protects nothing.
- **Direction:** some power attenuators have an input and an output side. The input side goes to the **radio**, because that
  is where the power would come from. The weak test signal may go through it backwards.
- **Cooling:** the rating holds with free air around it, and sometimes only for a short time. Do not cover it. If the radio
  transmitted by accident, let the attenuator cool down and check its loss before you trust it again.
- **Total:** add up all the values and enter the total in EXT GAIN: 40 + 20 is **-60**. If you can, measure it.

The screen pictures in this guide show a single 40 dB attenuator. With 60 dB you see -60.0dB and a different range.

## 1. Make the radio safe

Do this on a moored boat, and tell the others on board.

**Low power is not enough.** It makes an accident smaller, but the radio still transmits: 1 W is far too much for the
tinySA, and some radios use full power for a DSC call. What counts is that nothing can start a transmission.

1. **Every microphone:** unplug it, or hang it up and leave it there. Also at the second steering position: a remote
   microphone, a wireless handset or an intercom station can key the same radio.
2. **DSC:** switch off automatic answers, position replies and test call replies. A DSC call from another boat can make the
   radio transmit. Keep your hands off the red DISTRESS button.
3. **AIS:** if the radio can *transmit* AIS, or shares its antenna with an AIS transponder, switch AIS transmission off. It
   transmits by itself again and again. A radio that only receives AIS is no problem.
4. **Other automatic transmissions:** a connected plotter or network that can start calls; on amateur radios VOX, APRS beacons, and remote control or a computer interface.
5. Then set the transmit power to **low (1 W)** as well.
6. Not sure that you found everything? Look in the manual, or do not connect the radio.
7. Switch the radio **off** before you take off the antenna cable.
8. Put a note on the radio: "Do not transmit. Antenna is off."

## 2. Prepare the tinySA

1. On the home screen, touch **Receiver Test**. RF is off.
2. Touch **EXT GAIN** and pick your attenuator. The button shows it as a negative number: -40.0dB.

   ![Choosing an attenuator profile](images/ext-gain-list.png)

   Not in the list? Touch **Type an EXT GAIN value** and enter the total with the minus: **-60** for 40 + 20 dB.
3. Touch **FREQ**, type **156.625** and finish with **M**.
4. Look at **MOD**. It must say **FM 3k**. If not, touch it until it does.
5. Touch **LEVEL TYPE**, type **-93** (the minus key is on the right) and finish with **×1**.

![Typing the level at the radio](images/receiver-level-keypad.png)

Check the screen before you connect: frequency, FM +/-3 kHz, your attenuator, and **RF OFF**.

![Receiver Test ready for channel 72, RF off](images/receiver-marine-ready.png)

The big number is the level **at the radio**, already with the attenuator. If you forget EXT GAIN, it is 40 dB wrong.

## 3. Connect

1. Radio off, RF off.
2. Take off the antenna cable. Screw the power attenuator directly onto the radio's antenna socket, or use a very short
   cable. Input side to the radio.
3. Connect the 20 dB attenuator behind it, then the cable to the tinySA's **RF** connector.
4. Switch the radio on and check again: microphones off, DSC and AIS cannot transmit, low power.

## 4. Set the radio

- Channel **72**. On other channels the frequency differs: look it up. Do not use 16 or 70.
- Squelch **fully open**, so you hear noise.
- Dual watch, tri watch and scan **off**. They interrupt the tone.
- Local/distant switch (LO/DX) on **distant**. Noise reduction off.
- Volume at a comfortable level. Do not change it during the test.

## 5. Find the weakest usable tone

1. Touch **RF ON**. At -93 dBm you should hear a clean tone. If not, see [Field problems](#field-problems).
2. Touch **STEP** until it says 10 dB, then **LEVEL -10 dB** until you hear some noise behind the tone.
3. Set **STEP** to 1 dB and touch **LEVEL -1 dB**. Wait a few seconds after each step.
4. Compare with the examples: [10 dB](../audio/SINAD-10dB.wav), [12 dB](../audio/SINAD-12dB.wav),
   [14 dB](../audio/SINAD-14dB.wav), or [all three in a row](../audio/SINAD-10-12-14dB-comparison.wav). Stop when the
   radio sounds about like the 12 dB example: clearly noisy, but the tone is easy to follow.
5. Touch **MARK RESULT**, then **12dB SINAD BY EAR**.

![The MARK RESULT menu](images/receiver-mark.png)

*Simulated readings.*

Go up 5 dB, come down again, and mark once more. Do it three times and write all three down. If they differ by 2 dB,
your result is no better than that.

The files are [computer-made](../audio/README.md). A real radio sounds different: use them as a guide, not as a match.

**Have a SINAD meter?** Connect it to the radio's audio output, set 12 dB on the meter, and touch **12dB SINAD METER**
instead. Only that is a SINAD measurement.

## 6. Find the weakest tone you can hear at all (MDS)

MDS is the minimum discernible signal: the tone is almost gone, but you can still tell that it is there.

1. Keep the squelch open and go down in steps of 1 dB.
2. To be sure, touch **RF ON** to switch the tone off and on. If you cannot hear a difference, go up 1 dB.
3. Touch **MARK RESULT**, then **MDS**.

This depends even more on your ears, the room and the engine noise. Use it to compare radios tested by the same person
on the same day.

## 7. Check the squelch

1. Go **10 dB below** your MDS. Close the squelch until the noise just stops, and leave the knob there.
2. Go up in steps of 1 dB, waiting a few seconds each time. When the radio opens, touch **MARK RESULT**, then
   **SQUELCH OPENS**.
3. Go down in steps of 1 dB. When it goes quiet, touch **MARK RESULT**, then **SQUELCH CLOSES**.

**Hysteresis** is the difference between the two. The tinySA does not calculate it: opens at -119 and closes at -122 is
3 dB. Some difference is normal and wanted: without it, the sound would chop on a weak signal.

| You see | It means |
|---|---|
| Opens near the usable level | Good setting: you miss little |
| Opens far above it, for example at -105 dBm | Weak calls stay silent. Turn the squelch down |
| Opens and closes at the same level | The squelch may chatter on weak signals |

![Four results for channel 72](images/receiver-marine-results.png)

*Simulated readings.*

**Write the results down now.** They disappear when you change the frequency, MOD or EXT GAIN, and when you leave the
page.

## 8. Check for leaks

A weak signal can reach the radio past the cable, through the air or a poor connector. Then the radio seems better than it
is.

1. Set the level to your best result and open the squelch. Leave **RF ON**.
2. Take the attenuators off the radio. Leave them on the cable.

![Leak check: the attenuator is taken off the radio](images/receiver-leak-check.svg)

3. **You must hear only noise.** If the tone is still there, the result is not valid.
4. Go up 10 dB and listen again. Still only noise? Then there is a good margin.

A second check, if you have another attenuator of 10 or 20 dB: add it, enter the new total in **EXT GAIN**, and measure
again. The level at the radio should come out the same, within 1 or 2 dB.

**Against leaks:** move the tinySA further away, use a better or shorter cable, tighten the connectors, run the tinySA on
its battery without USB, and use more attenuation close to the radio.

**Done testing?** Go to [step 9](#9-last-step-reconnect-the-antenna-and-restore-the-radio) before you do anything else with
the radio.

## What is a good result?

Look up the sensitivity in the radio's manual. Two marine examples:

| Radio | Specified sensitivity |
|---|---|
| Standard Horizon GX1400 / GX1400GPS | 0.25 uV at 12 dB SINAD |
| Icom IC-M85 (not the IC-M85E, which is specified in another way) | 0.25 uV typical at 12 dB SINAD |

That is **representative, not a pass or fail limit** for every radio. "Typical" is not a guaranteed value either. Some
manuals use 20 dB SINAD or another unit: such a number cannot be compared directly.

| Level | Voltage | |
|---|---|---|
| -107 dBm | 1.00 uV | |
| -113 dBm | 0.50 uV | |
| -117 dBm | 0.32 uV | |
| -119 dBm | 0.25 uV | the two examples above |
| -121 dBm | 0.20 uV | |
| -123 dBm | 0.16 uV | |

A few dB from the manual's value says nothing: that is within what listening, the attenuator and the tinySA can be off.
**10 dB or more worse is worth a closer look.** First repeat the test with another cable, and with another radio that you
know is good.

## Amateur radios

The steps are the same. Set these values:

| | Marine VHF | Amateur, wideband FM | Amateur, narrowband FM |
|---|---|---|---|
| Example | channel 72 | 146.520 MHz | 446.000 MHz |
| **FREQ** | 156.625 M | 146.52 M | 446 M |
| **MOD** | FM 3k | FM 3k | FM 1.5k |
| Radio set to | 25 kHz channel | FM or WIDE | NFM or NARROW |
| Largest normal deviation | 5 kHz | 5 kHz | 2.5 kHz |
| Also switch off | dual watch, DSC answers | tone squelch, battery saver, VOX | tone squelch, battery saver, VOX |

![Receiver Test set for narrowband FM, RF off](images/receiver-narrow-ready.png)

- **The radio and MOD must match.** A narrow signal in a wide receiver sounds quiet, and a wide one in a narrow receiver
  sounds distorted. Both spoil the result.
- **Receive tone (CTCSS or DCS) must be off.** The tinySA does not send one, so the radio would stay silent.
- **Handhelds:** the antenna comes off, and you need an adapter to its small socket. The case of a handheld lets
  signals in easily, so the leak check matters most here.
- **A 5 W handheld:** 40 dB is enough (-3 dBm at the tinySA), with an attenuator rated for 10 W or more.
- **More than 25 W:** the first attenuator must be rated for the full power. 50 W is +47 dBm: with 60 dB, -13 dBm is left.
- To test the input of a repeater's receiver, its transmitter must be off: it can key up by itself when it hears the tone.

## Field problems

| What happens | Check first | Then |
|---|---|---|
| No tone at -93 dBm | Title says RF ON? Channel and FREQ the same? Squelch open? | Tone squelch off? Cable on the RF connector? Raise the level to -80 |
| Tone stops every second or so | Dual watch, scan or battery saver is on | |
| The tone went away after a change | FREQ, MOD and EXT GAIN switch RF off. Touch RF ON again | |
| "Not marked: RF is off" | Touch RF ON, then mark again | |
| LIMIT behind the range | The generator cannot go lower or higher | Use more, or less, attenuation, and enter it in EXT GAIN |
| Result is off by 20, 40 or 60 dB | EXT GAIN is missing or wrong. It goes back to 0 every time you open the page | |
| Too good, for example -135 dBm | Leak check | EXT GAIN entered too large |
| 10 to 20 dB worse than the manual | LO/DX on distant? Connector and adapter | Test a second radio with the same cable. If that one is good, the first radio needs service |
| Both radios are equally poor | The test setup: cable, adapter, attenuator, EXT GAIN | |
| Level jumps when you touch the cable | A bad plug or adapter. Replace it before you go on | |
| Tone is distorted, even when strong | MOD does not match the radio | Some distortion comes from the tinySA itself, see below |

**Example 1: "I hear other boats late."** The radio measures -118 dBm by ear, which is fine. The receiver is not the
problem: check the antenna, its cable and its plugs, which this test leaves out.

**Example 2: "The radio is quiet all day."** Usable tone at -118 dBm, but the squelch opens only at -100 dBm. The radio
is fine, the squelch is set too high.

**Example 3: "It got worse after the storm."** The usable level is -95 dBm, and a handheld on the same cable gives -118 dBm.
The radio's input is probably damaged. Send it in for service.

**Example 4: "It is good at the dock, poor under way."** Repeat the test with the engine, the chargers and the LED lights on.
If the result stays the same, the noise probably comes in through the antenna: [Signal Hunt](screens.md#signal-hunt) can
help you find it. If it gets worse, the noise enters through the power supply or the case.

*The values in the examples are invented.*

## How far to trust it

- **The level is calculated, not measured.** It is the tinySA's setting minus the attenuator you entered. It has not yet
  been compared with a reference: see the [validation plan](../receiver-sensitivity-validation.md).
- **An error in the attenuator is an error in the result.** Cable loss counts too: 1 dB of loss makes the radio look
  1 dB worse.
- **The test tone is not clean.** On the one unit we tested, its FM had 9 to 12 % distortion and an unsteady deviation.
  **In theory** that makes the radio look up to about 1 dB worse on a SINAD meter, and keeps the meter below about 18 to
  21 dB even with a strong signal. This is a calculation, not yet checked on a receiver.
- **The frequency** was 40 to 60 Hz off on that unit. That does not matter for FM.
- **By ear** differs from person to person, and with the volume, the loudspeaker and the noise around you.
- **No verdict:** this test does not show whether a radio meets a rule or an approval.

## 9. Last step: reconnect the antenna and restore the radio

A radio left on low power, without an antenna or with DSC off may not get help in an emergency. Do not leave the boat before
every line is done.

1. Write down your results. Touch **RF ON** once more so that the title says **RF OFF**.
2. Switch the radio **off**. Take off the attenuators.
3. **Connect the boat's antenna** and tighten the plug.
4. Switch the radio on and restore what you changed:
   - transmit power
   - DSC settings and position replies
   - AIS, if you switched it off
   - dual watch, scan, LO/DX and noise reduction
   - squelch
   - every microphone, handset and remote station
5. Go back to the channel you must keep watch on, normally 16.
6. Do a radio check the way it is done in your area. Then remove the note.

For an amateur radio: the antenna, transmit power, tone squelch, battery saver, VOX and APRS.

More: [All screens](screens.md)
