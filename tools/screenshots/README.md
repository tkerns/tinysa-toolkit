# Screenshot generator

Makes the screen pictures of the user guide on a PC. It loads the compiled firmware
(`build/tinySA4.elf`) into the CPU emulator [Unicorn](https://www.unicorn-engine.org/), runs the
firmware's own menu and page code, and writes what that code sends to the display to PNG files of
480 x 320 pixels. Fonts, colors, layout, labels and number formats are therefore the real ones.

**The readings are invented.** They are in `screens.py`. The pictures prove how a screen is drawn, never
that a measurement works or is accurate. Every PNG says so in its description, and the guide says so too.

It is not part of the firmware build, adds nothing to the firmware, and never talks to a tinySA.

## Use

Once, in Git Bash, from the root of the repository:

```
python -m venv build/venv
build/venv/Scripts/python -m pip install -r tools/screenshots/requirements.txt
```

After a change to a screen:

```
scripts/fw-make.sh
build/venv/Scripts/python tools/screenshots/render.py
git diff --stat docs/user-guide/images
```

The same firmware always gives the same pictures, so `git diff` shows which screens changed. To make only
some screens somewhere else: `render.py --out some/folder home purity`.

`fw-make.sh` cleans the build files, but leaves `build/venv` alone. If the toolchain is not in `C:\Tools`,
set `TINYSA_TOOLCHAIN` as for `fw-make.sh`.

## How it works

| File | Contents |
|---|---|
| `screens.py` | The list of screens and all example values |
| `emulator.py` | Loads the firmware, replaces the hardware, calls functions, reads and writes variables |
| `render.py` | The command: makes the PNG files |

- **Startup** is not run. The emulator sets what `main()` sets for a ZS405, then calls the firmware's
  `load_LCD_properties()` for the default settings.
- **Hardware:** functions that talk to a radio chip or an analog input return at once. The three functions
  that send pixels to the display write to a picture instead.
- **Buttons** are pressed through the firmware's `menu_invoke()`, so a screen appears as it would for a user.
- **Readings** are written into the firmware's variables by name. `gdb` finds them in the debug information, so
  nothing breaks when a variable moves. A renamed variable stops the script with its name.
- **Keypads and message boxes** wait for a touch; there the emulator stops and takes the picture.

## Not covered

- Real analysis: the sweep results are not measured or analyzed, only shown.
- Flicker, speed, touch and the look of the real display.
- Anything automatic during a sweep, such as the reference level: `screens.py` sets it.
