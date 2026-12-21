# Building the firmware

How to build the tinySA Ultra firmware on Windows, and the verified baseline of the unmodified
official firmware.

## Toolchain

Native Windows build, run from Git Bash. Nothing is installed system-wide: both tools are plain
zip files extracted into `C:\Tools`, and `scripts/fw-make.sh` uses them by full path.

| Tool | Version | Location |
|---|---|---|
| Arm GNU Toolchain | 11.3.Rel1 (`arm-none-eabi-gcc 11.3.1 20220712`) | `C:\Tools\arm-gnu-toolchain-11.3.rel1-mingw-w64-i686-arm-none-eabi` |
| GNU Make | 4.4.1 (xPack Windows Build Tools 4.4.1-3, only `make.exe` is used) | `C:\Tools\xpack-windows-build-tools-4.4.1-3` |
| Git for Windows / Git Bash | 2.48.1 | provides `sh`, `git`, `sed`, `printf`, ... used by the Makefile |

**Use exactly GCC 11.3.Rel1.** Upstream's README says the released firmware is built with it and
that firmware built with other GCC versions is known to show noise or fail the self test
(upstream issues #70 and #152): parts of the firmware depend on how fast the compiled code runs.
The official v1.4-354 ELF confirms it: its `.comment` section reads
`GCC: (Arm GNU Toolchain 11.3.Rel1) 11.3.1 20220712`. `fw-make.sh` refuses to build with any
other compiler version.

Downloads (2026-12-14):

| File | Source | SHA-256 |
|---|---|---|
| `arm-gnu-toolchain-11.3.rel1-mingw-w64-i686-arm-none-eabi.zip` (1,068,618,462 B) | https://developer.arm.com/-/media/Files/downloads/gnu/11.3.rel1/binrel/ | `23f24595aa575fba4fdb0cb086df4b053862af60837502cb7e52bd4fb3d76c36` |
| `xpack-windows-build-tools-4.4.1-3-win32-x64.zip` | https://github.com/xpack-dev-tools/windows-build-tools-xpack/releases/tag/v4.4.1-3 | `113d4dfdbbc56dc9b865c9f75d38cd0da82f0d7094187e6f7a803fe6eef1d218` (matches the published `.sha`) |

Arm no longer publishes checksums for 11.3.Rel1 (its download page moved and the `.sha256asc`
file is gone), so the Arm zip was verified by: HTTPS download from Arm's CDN, `unzip -t`, and
above all by building firmware byte-identical to the official release (below).

Extraction note: the Arm zip contains two gdb help files whose names differ only in case
(`QMemTags.html` / `qMemTags.html`). Windows cannot hold both, so one is skipped (7350 of 7351
files). This only affects gdb documentation.

## Repository setup (once)

```bash
git clone https://github.com/tkerns/tinysa-toolkit.git
cd tinysa-toolkit
git config core.autocrlf false        # keep files byte-identical (LF) to upstream
git remote add upstream https://github.com/erikkaashoek/tinySA.git
git remote set-url --push upstream DISABLED
git fetch upstream --tags             # the tags are needed for the version string
git submodule update --init           # ChibiOS
```

Baseline worktree, the unmodified upstream firmware we are based on:

```bash
git worktree add --detach ../tinysa-baseline d17726a
cd ../tinysa-baseline && git submodule update --init
```

## Build

From Git Bash in the repository:

```bash
scripts/fw-make.sh                      # build this checkout
scripts/fw-make.sh ../tinysa-baseline   # build the baseline worktree
```

The script checks the compiler version, does a clean `make TARGET=F303`, and prints the version
string, memory use, compiler warnings and SHA-256 of the outputs. A full build takes about 15 s.
The log is in `build/fw-make.log`.

`make` without `TARGET=F303` builds the original tinySA (STM32F072), not the Ultra.

### Outputs (`build/`)

| File | Use |
|---|---|
| `tinySA4.bin` | raw flash image from 0x08000000: for DFU, tinySA-App, or the SD card update |
| `tinySA4.hex` | the same image in Intel HEX |
| `tinySA4.elf` | image with symbols and debug info, for debugging and analysis (not for flashing) |
| `tinySA4.map`, `.list`, `.dmp` | linker map, disassembly listing, section dump |
| `obj/*.su` | stack frame size of every function (`-fstack-usage`) |

Build outputs are never committed (upstream's `.gitignore` ignores `build*`).

### Version string

Upstream's Makefile sets `VERSION` to `tinySA4_` + `git describe --tags --long --always --dirty`
of HEAD, e.g. `tinySA4_v1.4-354-gd17726a` (the upstream tags must be present). On our branch the
Makefile describes the upstream base commit instead and adds a separate toolkit version, e.g.
`tinySA Toolkit 0.1.0 (4d83002)`: see `docs/versioning.md`. Never flash a build whose toolkit
commit ends in `-dirty`.

### Build Time string and reproducibility

`main.c` puts `"Build Time: " __DATE__ " - " __TIME__` in the firmware (CONFIG > VERSION). It is
the only part of the image that changes from one build to the next. GCC takes `__DATE__` and
`__TIME__` from the `SOURCE_DATE_EPOCH` environment variable when it is set (shown in UTC), and
`fw-make.sh --build-time "YYYY-MM-DD HH:MM:SS"` sets it. Without the option the real build time is
used, as upstream does.

## Baseline: unmodified official firmware v1.4-354-gd17726a

- Upstream commit `d17726acb0c7862a4e7accc6c1baf4d97c07e1c8` ("Merge branch 'ext-trigger'",
  2026-12-13), 354 commits after tag `v1.4`; tip of upstream `main` on 2026-12-14.
- ChibiOS submodule `0cfe7f528599d634c7e77b27984b24b9ad0c4d4c` (github.com/edy555/ChibiOS).
- Official release files: http://athome.kaashoek.com/tinySA4/DFU/ , kept locally (outside the
  repository) in `C:\Projects\tinysa-reference\tinySA4_v1.4-354-gd17726a\`.

### Reproducibility result

```bash
scripts/fw-make.sh ../tinysa-baseline --build-time "2026-12-13 15:55:57" \
  --compare /c/Projects/tinysa-reference/tinySA4_v1.4-354-gd17726a/tinySA4_v1.4-354-gd17726a.bin
```

**`tinySA4.bin` and `tinySA4.hex` are byte-identical to the official release.**

| File | Size | SHA-256 |
|---|---|---|
| `tinySA4_v1.4-354-gd17726a.bin` | 212,492 B | `1505172ee3f4f773a3182f7d02284f63ba32e22d29706c7c2ab8267f7e4c1801` |
| `tinySA4_v1.4-354-gd17726a.hex` | 597,762 B | `a46c7cdaae07785427d29ebb4825303350330accec62c39a4fd9c62c0b9ffb13` |

Without `--build-time` exactly 7 bytes differ: the time in the Build Time string. The official
build time is `Dec 13 2026 - 15:55:57`. The ELF files differ (debug info contains build paths),
which does not affect the flashed image.

The image ends with the SD-card update trailer `FEND`, size `0x33e0c`, CRC `0xFFFFFFFF`. The
official release leaves the CRC unset as well; `fw_update.c` skips the CRC check when it is unset.

### Memory use (STM32F303xC)

Flash (256 KB = 240 KB firmware region `flash0` + 16 KB `flash7` at 0x0803C000 for config,
calibration and presets, which the firmware build does not touch):

| | Used | Size | Free |
|---|---|---|---|
| `flash0` firmware | 212,492 B | 245,760 B | **33,268 B (32.5 KB)** = 86.5 % used |

Main RAM (`ram0`, 40 KB). The linker reports 100 % because the ChibiOS heap is given everything
that is left over; the static use is:

| Section | Size | What |
|---|---|---|
| `.mstack` | 512 B | main/exception stack (interrupts) |
| `.pstack` | 1,152 B | process stack of the main() thread |
| `.data` | 3,772 B | initialised global variables |
| `.bss` | 30,376 B | zero-initialised global variables, including the thread stacks below |
| `.heap` | 5,144 B | what is left: ChibiOS heap/core allocator. The application does not allocate from it, so this is the practical free RAM |

CCM RAM (`ram4`, 8 KB at 0x10000000, fast core-coupled memory): 4,544 B used (55 %):
`.ram4_init` 3,368 B (code and data copied here at startup) + `.ram4` 1,088 B.
**3,648 B free.**

### Stacks

Thread stacks (fixed size, in `.bss`):

| Thread | Size | Where |
|---|---|---|
| sweep / UI (`waThread1`) | 1,224 B | `main.c` |
| shell (`waThread2`) | 450 B | `main.c` |
| USB mass storage (`waMSC`) | 384 B | `usb_msc.c` |
| main() process stack | 1,152 B (0x480) | `Makefile` |
| interrupts (main stack) | 512 B (0x200) | `Makefile` |

Largest single stack frames (`build/obj/*.su`): `perform` (sa_core.c) 448 B,
`browser_open_file` 280 B, `f_rename` 280 B, `f_unlink` 256 B, `fw_update_ui` 232 B,
`draw_all_cells` 208 B. Note `.su` files give one function's frame, not the depth of a whole call
chain. ChibiOS is built with `CH_DBG_FILL_THREADS` and `CH_DBG_ENABLE_STACK_CHECK`, and the
console command `threads` shows each thread's unused stack on the running device: that is the
real measure, to be taken by Tom before and after changes.

### Compiler warnings (8, all present upstream)

| Count | Where | Warning |
|---|---|---|
| 3 | `ChibiOS/.../CMSIS/include/core_cm4.h:85` | `sp` in an asm clobber list is deprecated |
| 4 | `ChibiOS/.../TIMv1/hal_pwm_lld.c:521-545` | switch case may fall through (intended) |
| 1 | `sa_core.c:3399` | variable `spur_factor` set but not used |

Plus two `make` warnings on every run: upstream's Makefile overrides the `clean` recipe of
ChibiOS's `rules.mk`. Harmless. None of these will be fixed by us (upstream code); new warnings
in our own code are not accepted.

## If flashing fails halfway (black screen)

Happened on 2026-12-21: tinySA-App lost the USB connection ("no status from the bootloader") and the
tinySA stayed black and silent on USB. It was recovered by flashing again. The bootloader (DFU) is in
the ROM of the chip, so a failed update cannot damage it. tinySA-App erases only the pages the
firmware needs, below the calibration and settings at 0x0803C000.

1. Close tinySA-App, switch the tinySA off, unplug USB.
2. Press and hold the jog button, switch on, let go. The screen stays black: it is in DFU mode.
3. Connect USB directly, if possible to another port. Windows shows "STM32 BOOTLOADER", no COM port.
4. Start tinySA-App, flash the file with verify on, then Leave DFU or switch off and on.

If it fails again: another cable, or an old USB 2.0 hub in between (advice of the tinySA wiki).
Never use "full chip erase" / "mass erase": it deletes the calibration and the attenuator profiles.
