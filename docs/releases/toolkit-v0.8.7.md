<!--
DRAFT, not released. Before release:
[ ] Bench test of 0.8.7 (five checks at the end of docs/roadmap.md) passed
[ ] RF off at startup checked on the IFR: classic generator, and a preset saved with RF ON
[ ] "Tested" and "Known limits" below updated with the results
[ ] Name "tinySA Toolkit" cleared with Erik Kaashoek, if the release is public
[ ] Tag toolkit-v0.8.7 on commit 4881358, the commit in the firmware file
[ ] LICENSE attached to the release: it was added to the repository after that commit
Title: tinySA Toolkit 0.8.7. Mark it as a pre-release. Everything below this comment is the text.
-->

The first release of tinySA Toolkit: firmware for the **tinySA Ultra** with simple, task-based RF tools for radio
amateurs and repeater technicians. The original spectrum analyzer is still included.

This is a **pre-release**. The tools work, but their measurement accuracy has not been validated.

> **Unofficial firmware**, based on the [tinySA firmware](https://github.com/erikkaashoek/tinySA) by Erik Kaashoek.
> Not made, supported or endorsed by the makers of the tinySA. Use it at your own risk.

> **Never connect a transmitter directly to the tinySA.** Read
> [Connect a transmitter safely](https://github.com/tkerns/tinysa-toolkit/blob/toolkit-v0.8.7/docs/user-guide/connect-a-transmitter.md)
> first.

## What you get

- **Band Scan**: the signals on an amateur band, or on marine, weather, GMRS and air channels
- **Harmonic Check**: harmonics 2 to 8 relative to the carrier, with a check for distortion inside the tinySA
- **Spectral Purity**: unwanted signals close to a carrier, and how often each one came back
- **Signal Hunt**: the level of one signal, or the noise on a band, with peak hold and an optional tone
- **Receiver Test**: a weak test signal for receiver sensitivity and squelch
- **RF Calculator**: dBm, watts, volts and attenuation
- **Attenuator Profiles**: up to 8 attenuators stored by name
- **Start with**: choose the Toolkit, the classic analyzer or the last tool at power-on

New since 0.8.6: Harmonic Check no longer restarts all the time when the carrier is modulated. It still needs an
unmodulated carrier for correct harmonic levels.

[User guide](https://github.com/tkerns/tinysa-toolkit/blob/toolkit-v0.8.7/docs/user-guide/README.md) ·
[All screens](https://github.com/tkerns/tinysa-toolkit/blob/toolkit-v0.8.7/docs/user-guide/screens.md) (simulated readings)

## Supported hardware

- **tinySA Ultra** only. Tested on one unit: ZS405, hardware V0.4.5.1.1.
- **Do not install it on the original tinySA (basic).**

## Install

1. Keep a copy of the official firmware for your model, so you can go back. Charge the battery.
2. Download `tinySA4_toolkit-0.8.7-4881358.bin` and compare its checksum with the one below.
3. Hold the jog button while switching on. The screen stays black: this is DFU mode.
4. Connect USB and write the file with your usual tinySA update program. **Never choose "full chip erase" or
   "mass erase"**: that deletes your calibration.
5. Switch off and on. Run **CONFIG > SELF TEST** with nothing connected to the RF port: all 14 tests should pass.
6. **CONFIG > VERSION** should show `0.8.7` and `4881358`.

Screen still black?
[How to recover](https://github.com/tkerns/tinysa-toolkit/blob/toolkit-v0.8.7/docs/compiling.md#if-flashing-fails-halfway-black-screen).
Updating from the SD card has not been tested with this firmware.

## Tested

With an IFR 1600 service monitor as the signal source:

- 0.8.6: the display fixes, the generator switching off when FREQ is opened, and all 14 self tests passed.
- 0.8.7: **[TO FILL IN after the bench test]**. So far the Harmonic Check change was tested only in a PC emulator.

## Known limits

- **Accuracy is not validated**, neither for measured levels nor for the generator's output level. Use a calibrated
  instrument for decisions that matter.
- The Toolkit gives no pass or fail against any rule.
- Harmonics above 800 MHz need ULTRA mode.
- Signal Hunt can now and then take noise for a signal.
- Receiver Test uses the tinySA's own generator. On the test unit its FM had 9 to 12 % distortion, and AM set to 30 %
  measured 24 to 26 %.
- FM deviation and CTCSS cannot be measured yet.
- Left out of the official firmware to make room: PULSE CAL and the external trigger.
- The generator output is designed to be off after every power-on. **[TO CONFIRM: classic generator and a preset saved with RF ON]**

## File

| | |
|---|---|
| Name | `tinySA4_toolkit-0.8.7-4881358.bin` |
| Size | 234,756 bytes |
| SHA-256 | `b4da114f944a3e1e13f18580e21ff761a08b6d123a086d06c419f58c3749dda4` |
| Based on | official firmware `v1.4-354-gd17726a` |
| Source | tag `toolkit-v0.8.7`, commit `4881358` |

To check the file in Windows PowerShell:

```
Get-FileHash .\tinySA4_toolkit-0.8.7-4881358.bin
```

## Credits and license

Thanks to Erik Kaashoek, edy555, hugen79, cho45 and DiSlord for the original firmware. Please report Toolkit problems
here, not to them.

Free software under the GNU General Public License, version 3 or later, without any warranty.
