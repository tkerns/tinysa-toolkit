# tinySA Toolkit

Custom firmware for the tinySA Ultra, based on the official tinySA firmware by Erik Kaashoek
(https://github.com/erikkaashoek/tinySA). Goal: a simplified, task-oriented RF measurement
interface for amateur radio operators and repeater technicians, while keeping the complete
original spectrum analyzer functionality accessible.

## Status

- Milestone 1 (done 2026-12-14): reproducible build of the unmodified official firmware.
- Milestone 2 (done 2026-12-19): custom version identification, toolkit 0.1.0
  (`docs/versioning.md`), hardware tested by Tom: 14 self tests pass, tinySA-App works.
- Milestone 3 (done 2026-12-19): Toolkit home screen and Band Scan, toolkit 0.2.0
  (`docs/toolkit.md`), hardware tested by Tom: 14 self tests pass, Band Scan works. Form menu
  rows for now; a custom tile interface is decided after more testing on the device.
- Milestone 4 (done 2026-12-19): Harmonic Check, toolkit 0.3.0, bench tested by Tom against the
  IFR 1600.
- Milestone 5 (done 2026-12-20): analyzer distortion check in Harmonic Check and RF Calculator,
  toolkit 0.4.0 (tag `toolkit-v0.4.0`), bench tested by Tom against the IFR 1600.
- Milestone 6 (done 2026-12-20): Spectral Purity and Attenuator Profiles, toolkit 0.5.0 (tag
  `toolkit-v0.5.0`), bench tested by Tom against the IFR 1600.
- Milestone 7 (done 2026-12-20): Signal Hunt with peak persistence, toolkit 0.6.0 (tag
  `toolkit-v0.6.0`), bench tested by Tom against the IFR 1600.
- Milestone 8 (done 2026-12-20): Receiver Test (receiver sensitivity and RF generator), toolkit 0.7.0
  (tag `toolkit-v0.7.0`), bench tested by Tom against the IFR 1600; level and modulation accuracy open.
- 0.7.1 (f8e8dff): flash optimization, kept as the regression reference; its RF regression tests
  are deferred.
- Milestone 9 (in progress): Startup & Session Memory, toolkit 0.8.0 (RTC backup registers).
- Hardware experiments 1-5 done (2026-12-21, `docs/hardware-experiments.md`).
- 0.8.5 and 0.8.6 bench tested by Tom (2026-12-21): all fixes passed (`docs/roadmap.md`).
- 0.8.7 bench tested by Tom (2026-12-22): all passed. FM traces: Result 8 in `docs/hardware-experiments.md`.
- FM deviation: the calculation (`toolkit_fm.c`) is tested on the PC (`tools/fm-test/test.py`, run it after every change)
  but NOT in the firmware. Next: Tom decides on the page (`docs/fm-deviation-plan.md`), then CTCSS frequency.
- Fast zero span: the last of the 450 readings is measured later than the rest (upstream); leave it out of calculations.
- Flash goal: at least 5 KB free at project completion.
- `docs/roadmap.md` is the canonical feature checklist (Planned / Implemented / Bench-tested /
  Validated): update it with every milestone and every test Tom reports.
- Feature work (later, each evaluated for feasibility first): repeater testing, harmonics,
  spectral purity / spurious emissions, FM deviation, CTCSS frequency and deviation, RF power
  with external attenuation, interference hunting, occupied bandwidth, adjacent channel power,
  amateur band presets, simplified signal generator, better touch navigation.
  Note: upstream already has several of these as MEASURE modes (harmonic, fm, occupied_width,
  channel_power, ...). Reuse them before writing anything new.

## Target hardware

- tinySA Ultra ZS405, hardware V0.4.5.1.1 (186)
- STM32F303xC (ARM Cortex-M4F, 256 KB flash, 40 KB RAM), 480x320 touchscreen (ST7796S)
- Firmware installed: `tinySA4_v1.4-354-gd17726a` (all 14 self tests pass)
- USB serial: COM7
- Build target: `make TARGET=F303` (the default target `F072` is the original tinySA, not ours)

## Working with Tom

- Tom is an experienced web developer (PHP, Laravel, JavaScript, Python, Git) and radio amateur;
  his C experience is mostly Arduino. He wants to LEARN embedded C through this project:
  explain what code does and why, especially anything embedded-specific (volatile, ISRs, DMA,
  linker sections, stack/RAM limits, fixed vs float math, ChibiOS threads). Don't just dump code.
- He has an Aeroflex IFR 1600 service monitor to validate RF measurements.
- Challenge his suggestions when there is a sound technical reason.
- Work in small, incremental, testable steps, one milestone at a time.

## Development principles

- Keep the architecture as simple as reasonably possible; no unnecessary abstractions,
  dependencies or architectural changes.
- Reuse existing measurement algorithms (sa_core.c, ui.c, sa_cmd.c) instead of reinventing them.
- Preserve measurement accuracy, calibration and hardware compatibility.
- Stay as close to upstream as practical so upstream updates keep merging cleanly: prefer adding
  code in new files and small hooks over rewriting upstream code.
- Watch flash, RAM and stack use on every change (see "Resource budgets").
- Explain significant technical decisions and tradeoffs.

## Safety rules (hard)

- NEVER flash hardware. Claude never runs dfu-util, `make flash`, `fwupdate`, tinySA-App or
  anything that writes to the device. Tom flashes, every time, by hand.
- Do not send commands to the device on COM7 unless Tom asks for that specific command; never
  send commands that change config, calibration or flash (e.g. `saveconfig`, `clearconfig`,
  `reset dfu`, `fwupdate`, calibration commands).
- NEVER read, modify, move or overwrite Tom's original firmware/flash backups.
- Never commit firmware binaries (.bin/.hex/.dfu/.elf) to git. They are published only as GitHub release files, by Tom.
- Never push. Tom does all pushing. Tom decided on 2026-12-23 to make the GitHub repo public: write every file and
  commit message for public readers, with no private data.
- Keep the GPL v3 license headers and copyright notices in all upstream files.

## Repository layout

- Remotes: `origin` = github.com/tkerns/tinysa-toolkit; `upstream` =
  erikkaashoek/tinySA (fetch only, push URL set to DISABLED).
- `upstream-main`: exact mirror of upstream/main. Only fast-forward it; never commit to it.
- `main`: our work = upstream history + our commits. Take upstream updates with
  `git fetch upstream --tags` then `git merge upstream/main` (merge, never rebase).
- `README.md` is our own since 2026-12-21, not upstream's: on a merge conflict keep ours. Update its version,
  status and tool list with every milestone.
- Keep all upstream tags: the firmware version string comes from `git describe --tags`.
- `C:\Projects\tinysa-baseline`: a git worktree detached at the upstream commit we are based on,
  used to build the unmodified official firmware for comparison.
- Submodule `ChibiOS` comes from github.com/edy555/ChibiOS (pinned commit, public).
- `core.autocrlf=false` in this repo, so files stay byte-identical (LF) to upstream.
- Upstream `.gitignore` ignores `build*`, `python`, `*.py`, `*.xml`, `ChibiOS`: do not name our
  own files like that (e.g. no `build.sh`), or add explicit `!` exceptions.

## Build

Toolchain: Arm GNU Toolchain 11.3.Rel1 (`arm-none-eabi-gcc 11.3.1 20220712`) EXACTLY.
Upstream states that other GCC versions produce firmware with noise or self-test failures
(the RF timing depends on how fast the compiled code runs; upstream issues #70 and #152).
Never use another compiler version, and never change optimisation flags without measuring.

Build (Git Bash): `scripts/fw-make.sh` (this checkout) or `scripts/fw-make.sh ../tinysa-baseline`.
It refuses any other compiler version, always builds clean with `TARGET=F303`, and prints
version, memory use, warnings and SHA-256. Tools live in `C:\Tools` (Arm GNU Toolchain 11.3.Rel1
zip, xPack make 4.4.1). Details, baseline numbers and verification: `docs/compiling.md`.

Verified 2026-12-14: building upstream `d17726a` with `--build-time "2026-12-13 15:55:57"` gives
a `.bin`/`.hex` byte-identical to the official `tinySA4_v1.4-354-gd17726a` release
(SHA-256 `1505172e...1801`). Official release files are kept outside the repo in
`C:\Projects\tinysa-reference\`.

User guide pictures: `tools/screenshots/render.py` runs the built ELF in a CPU emulator (Unicorn) and saves what
the firmware draws; the readings are invented (`screens.py`). Run it after every change to a Toolkit screen
and look at the pictures: it also finds display faults. See `tools/screenshots/README.md`.

## Resource budgets (STM32F303xC), baseline v1.4-354-gd17726a

- Flash: 212,492 of 245,760 B used, 33,268 B (32.5 KB) free. The last 16 KB (0x0803C000) hold
  config/calibration/presets and are not part of the firmware image. Its last 2 KB page
  (0x0803F800) is unused by upstream and holds the Toolkit attenuator profiles (toolkit.c, own
  format; check it against nanovna.h and the linker script on every upstream merge).
- RAM (40 KB): .data 3,772 + .bss 30,376 + stacks 1,664 B static; the 5,144 B left is the
  ChibiOS heap, unused by the application = the practical free RAM. Large buffers will not fit.
- CCM RAM (8 KB): 4,544 B used, 3,648 B free.
- Thread stacks: sweep/UI 1,224 B, shell 450 B, USB MSC 384 B. Tom can check stack headroom on
  the device with the console command `threads`.
- 8 compiler warnings, all in upstream/ChibiOS code. Our own code must add none.
- Toolkit 0.1.0 adds 40 B of flash (version text, clean build of 391ae93), no RAM.
- Toolkit 0.2.0 (Toolkit screens, Band Scan): 214,716 B flash (+2,184 B), 30.3 KB free, RAM unchanged.
- Toolkit 0.3.0 (Harmonic Check): 220,132 B flash (+5,416 B), 25.0 KB free, .bss +120 B (heap 5,024 B).
- Toolkit 0.4.0 (distortion check): 222,860 B flash (+2,728 B), 22.4 KB free, .bss +104 B (heap 4,920 B).
  With RF Calculator: 224,224 B flash (+1,364 B), 21.0 KB free, .data +16 B (heap 4,904 B).
- Toolkit 0.5.0 (Spectral Purity): 227,032 B flash (+2,808 B), 18.3 KB free, .data +64 B (heap 4,840 B).
  With Attenuator Profiles: 228,824 B flash (+1,792 B), 16.5 KB free, .bss +144 B (heap 4,696 B).
- Toolkit 0.6.0 (Signal Hunt, peak persistence): 233,920 B flash (+5,096 B), 11.6 KB free, .data +80 B,
  .bss +80 B (heap 4,536 B). Retest fixes (flicker, confirmed detection, persistence): 234,656 B
  (+736 B), 10.8 KB free, .data +8 B (heap 4,528 B).
- Toolkit 0.7.0 (Receiver Test): 238,072 B flash (+3,416 B), 7.5 KB free, .data +56 B (heap 4,472 B).
- Toolkit 0.7.1 (flash optimization, no functional change): 237,308 B flash (-764 B), 8.3 KB free, RAM unchanged.
- Toolkit 0.8.0 (Startup & Session Memory): 238,404 B flash (+1,096 B), 7.2 KB free, +24 B RAM (heap 4,448 B).
  Display and navigation fixes: 238,412 B (+8 B).
- Toolkit 0.8.1 (visual style prototype, Signal Hunt only): 238,676 B flash (+264 B), 6.9 KB free, RAM unchanged.
- Toolkit 0.8.2 (PULSE CAL and trigger EXTERNAL left out, `nanovna.h`): 234,116 B flash (-4,560 B), 11.4 KB free,
  RAM -96 B (heap 4,544 B).
- Toolkit 0.8.3 (smooth digits in Signal Hunt): 234,436 B flash (+320 B), 11.1 KB free, RAM unchanged.
- Toolkit 0.8.4 (style on all Toolkit screens): 234,572 B flash (+136 B), 10.9 KB free, RAM unchanged.
- Toolkit 0.8.5 (fixes: Receiver Test restore, RF off before keypads, grey buttons): 234,692 B flash (+120 B), 10.8 KB free, heap 4,536 B.
- Toolkit 0.8.6 (display fixes: note colour, cut-off EXT GAIN texts, MARK title): 234,716 B flash (+24 B), 10.8 KB free, RAM unchanged.
- Toolkit 0.8.7 (Harmonic Check with FM: average before a restart): 234,756 B flash (+40 B), 10.7 KB free, RAM unchanged.
Report the flash/RAM/stack delta of every change against this baseline.

## Upstream code facts worth knowing

- Toolkit code lives in `toolkit.c`, `#include`d by `ui.c` (like `vna_browser.c`); hooks in
  upstream files stay minimal and inside `#ifdef TOOLKIT_VERSION`. Full-screen Toolkit pages use
  `isFullScreenMode()` (ui.c) and the `toolkit_process()` call in the sweep loop (main.c).
  The Signal Hunt tone uses a hook in `sweep()` (sa_core.c): audio stays in PWM mode while
  `toolkit_tone` is set. `toolkit_startup()` (main.c, before the sweep thread is created) switches
  RF off and opens the startup screen; `toolkit_color()` (hook in ili9341.c, a CRLF file: keep its
  line endings) gives a Toolkit page its own colours without touching `config.lcd_palette`; the Toolkit uses RTC backup registers 6-13 after upstream's.
  Text on such pages: the 10x14 font is proportional (7-14 px), check widths against 400 px. New buttons in existing menus
  go LAST: the USB `menu` command addresses buttons by position.
- `reset_settings()` (LOAD DEFAULTS) does not reset EXTERNAL GAIN; Toolkit code that loads
  defaults clears it explicitly. Above 800 MHz the low input mode needs `config.ultra`.
- Toolkit presets are receive scan ranges only, never used for the signal generator.

- Versions: `VERSION` must keep the official format `tinySA4_vA.B-N-gHASH` (status panel,
  `version` command, tinySA-App, SD update header depend on it). It names the upstream base
  (merge-base with `upstream/main`); our identity is `TOOLKIT_VERSION`/`TOOLKIT_COMMIT` in the
  Makefile, shown by `info` and the VERSION screen. Details: `docs/versioning.md`.

- `main.c` `info_about[]` (CONFIG > VERSION screen and `info` command) contains the copyright
  and GPL notices: keep them. Its "Build Time" line is the only build-to-build difference.
- The Ultra image carries a header (`.fwinfo`) and trailer (`.fwtrailer`) for the SD-card
  firmware update (`fw_update.c`); the trailer CRC is left unset (0xFFFFFFFF), as upstream does.
