# tinySA Toolkit

Custom firmware for the **tinySA Ultra** that adds simple, task-based RF tools for radio amateurs and repeater
technicians. The original spectrum analyzer is still there, one touch away.

![The Toolkit home screen](docs/user-guide/images/home.png)

Instead of setting span, bandwidth, markers and attenuation by hand, you pick a job: check a transmitter's
harmonics, look for unwanted signals, follow interference, or test how well a receiver hears.

> **This is an unofficial project**, based on the [tinySA firmware](https://github.com/erikkaashoek/tinySA) by
> Erik Kaashoek. It is not made, supported or endorsed by the makers of the tinySA.

> **Never connect a transmitter directly to the tinySA.** A 5 W radio is more than 1,000 times stronger than
> its input can take. Read [Connect a transmitter safely](docs/user-guide/connect-a-transmitter.md) first.

## The tools

| Tool | What it does |
|---|---|
| **Band Scan** | Shows the signals on an amateur band, or on marine, weather, GMRS and air channels |
| **Harmonic Check** | Measures harmonics 2 to 8 relative to the carrier, and checks whether the tinySA itself causes them |
| **Spectral Purity** | Lists unwanted signals close to a carrier and how often each one came back |
| **Signal Hunt** | Follows the level of one signal, or the noise on a band, with peak hold and an optional tone |
| **Receiver Test** | Sends a weak test signal to a receiver to find its sensitivity and squelch levels |
| **RF Calculator** | Converts dBm, watts and volts, and works out attenuation |
| **Attenuator Profiles** | Stores up to 8 attenuators by name, to correct the readings |

The tools remember their frequency and settings, and you choose which screen appears at power-on. The
generator output is always off after switching on.

## Screenshots

| Harmonic Check | Spectral Purity |
|---|---|
| ![Harmonic levels of a 146.52 MHz carrier](docs/user-guide/images/harmonics-result.png) | ![List of signals beside the carrier](docs/user-guide/images/purity-result.png) |
| **Signal Hunt** | **Receiver Test** |
| ![Large level reading with a bar and the peak](docs/user-guide/images/hunt-signal.png) | ![Test level, and results for SINAD and squelch](docs/user-guide/images/receiver-on.png) |
| **Band Scan** | **RF Calculator** |
| ![Spectrum of the 2 m band](docs/user-guide/images/band-scan.png) | ![Power, voltage and attenuation](docs/user-guide/images/calculator.png) |

*All readings are simulated. The firmware's own code draws these screens on a PC, with invented values.*
[See all screens](docs/user-guide/screens.md)

## Using it

Start with the [user guide](docs/user-guide/README.md):

- [Getting started](docs/user-guide/getting-started.md)
- [Connect a transmitter safely](docs/user-guide/connect-a-transmitter.md)
- [Check harmonics](docs/user-guide/check-harmonics.md)
- [Test a receiver](docs/user-guide/test-a-receiver.md): how well a marine or amateur radio hears, without a service
  monitor (bench validation pending)

**Listening examples** for the receiver test, a 1 kHz tone in noise: [10 dB](docs/audio/SINAD-10dB.wav),
[12 dB](docs/audio/SINAD-12dB.wav) and [14 dB](docs/audio/SINAD-14dB.wav) SINAD, or
[all three in a row](docs/audio/SINAD-10-12-14dB-comparison.wav). They are computer-made, not recordings of a receiver
([about these files](docs/audio/README.md)).

For the original screens, see the [tinySA wiki](https://tinysa.org/wiki/).

## Status

The current version is **0.8.7**, and it is still in development.

- **Tested:** the tools were tried on a tinySA Ultra ZS405 with an IFR 1600 service monitor as the signal
  source. This includes the latest change, a steadier Harmonic Check on modulated signals.
- **Not established:** measurement accuracy. The readings have not been validated against a reference over their
  full range. For decisions that matter, use a calibrated instrument.
- **No verdicts:** the Toolkit shows measurements. It does not say whether a transmitter meets a rule.

Planned: live FM deviation, CTCSS tone identification, repeater tools, occupied bandwidth and adjacent channel
power. FM deviation looks feasible in first experiments. The [roadmap](docs/roadmap.md) has the details, with
the test status of each feature.

## Hardware

- **Works on:** tinySA Ultra (STM32F303, 480 x 320 screen). Tested only on a ZS405, hardware V0.4.5.1.1.
- **Does not work on:** the original tinySA (basic).

Two rarely used functions of the official firmware were left out to make room: PULSE CAL and the external
trigger, which both use the audio jack.

## Building

The firmware must be built with **Arm GNU Toolchain 11.3.Rel1**. Other compiler versions are known to cause noise
or failed self tests. On Windows, in Git Bash:

```
git clone -c core.autocrlf=false https://github.com/tkerns/tinysa-toolkit.git
cd tinysa-toolkit
git remote add upstream https://github.com/erikkaashoek/tinySA.git
git fetch upstream --tags
git submodule update --init
scripts/fw-make.sh
```

The version number comes from the official tags, so the build needs `upstream`. The script checks the
compiler version, builds `build/tinySA4.bin`, and prints its size and checksum. It never touches the tinySA.
[Building the firmware](docs/compiling.md) lists the tools to install and where the script looks for them.

## Installing

Download the `.bin` file from the [releases](https://github.com/tkerns/tinysa-toolkit/releases) and compare its
checksum with the release notes, or build it yourself. Flash it at your own risk.

1. Keep a copy of the official firmware for your model, so you can go back.
2. Charge the battery.
3. Put the tinySA in DFU mode: hold the jog button while switching it on. The screen stays black.
4. Connect USB and write the `.bin` file with your usual tinySA update program. **Never choose "full chip
   erase" or "mass erase"**: that deletes your calibration.
5. Switch off and on, then run **CONFIG > SELF TEST** with nothing connected to the RF port.

If the screen stays black afterwards, see
[If flashing fails halfway](docs/compiling.md#if-flashing-fails-halfway-black-screen).

## For developers

| Document | Contents |
|---|---|
| [toolkit.md](docs/toolkit.md) | How each tool works, and why |
| [roadmap.md](docs/roadmap.md) | Features, test status, bench records and flash budget |
| [compiling.md](docs/compiling.md) | Toolchain, build, reproducibility and memory use |
| [versioning.md](docs/versioning.md) | Version numbers |
| [hardware-experiments.md](docs/hardware-experiments.md) | What the receiver can measure of FM and CTCSS |
| [fm-deviation-plan.md](docs/fm-deviation-plan.md) | Plan for FM deviation and CTCSS |
| [Screenshot generator](tools/screenshots/README.md) | Makes the pictures above from the compiled firmware |

The Toolkit code is in `toolkit.c`, with small hooks in the original files, so that official updates can still be
merged. The original README is in the [tinySA repository](https://github.com/erikkaashoek/tinySA#readme).

## Credits and license

The Toolkit stands on the work of [Erik Kaashoek](https://github.com/erikkaashoek), who made the tinySA firmware,
and its contributors [edy555](https://github.com/edy555), [hugen79](https://github.com/hugen79),
[cho45](https://github.com/cho45) and [DiSlord](https://github.com/DiSlord). Please do not send them questions about
the Toolkit.

Toolkit additions: Copyright (c) 2026 Tom Kerns.

This is free software under the [GNU General Public License](LICENSE), version 3 or later. It comes without any
warranty. The copyright notices are in the source files.

tinySA is a trademark of its respective owner.
