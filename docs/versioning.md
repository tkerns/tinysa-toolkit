# Versioning

Our firmware carries two versions:

| | Example | Identifies | Where it comes from |
|---|---|---|---|
| Upstream version (`VERSION`) | `tinySA4_v1.4-354-gd17726a` | the official firmware our code is based on | `git describe` of the last upstream commit merged into our branch |
| Toolkit version | `tinySA Toolkit 0.1.0 (4d83002)` | our release and the exact commit it was built from | `TOOLKIT_VERSION` in the `Makefile` + `git describe` of HEAD |

## Where you see them

| Place | Shows |
|---|---|
| CONFIG > VERSION screen | both: `Version: tinySA4_v1.4-354-gd17726a`, then `tinySA Toolkit 0.1.0 (4d83002)` |
| console `info` | both, same lines as the screen |
| console `version` | upstream version only, unchanged |
| status panel (left side, e.g. `1.4354`) | upstream version only, unchanged |
| SD card update screen (`Installed:`), firmware header | upstream version only, unchanged |

So the device answers "which official firmware is this based on?" everywhere as before, and
"is this our build, which one?" on the VERSION screen and with `info`.

## Why the upstream version string is kept as it is

Several parts of the system depend on the exact format `tinySA4_vA.B-N-gHASH`:

- `ui.c` builds the status panel text by copying `TINYSA_VERSION` from character 9 on
  (just after `tinySA4_v`) and rearranging the digits, so `1.4-354-g...` becomes `1.4354`.
  A different prefix or format would show garbage there.
- The `version` command prints it. tinySA-App and other PC tools read it to recognise the
  model (`tinySA4` = Ultra) and the firmware version; we cannot see tinySA-App's source, so the
  safe choice is to give it exactly what it gets from official firmware.
- The SD-card update writes it into the image header (`fw_header.version`, max 47 characters).
  The updater checks the header's model number, not this string, but it shows it.

Reporting the upstream version is also true: our firmware is that upstream version plus our
changes.

### Why not just `git describe` of HEAD, as upstream does

Upstream's Makefile describes HEAD. On our branch that would count our commits as if they were
upstream commits (`v1.4-355-g4d83002`, shown as `1.4355` in the status panel), and the hash
would be ours, not one that exists upstream. Instead the Makefile asks git for the
**merge base** of HEAD and `upstream/main`: the newest upstream commit that is part of our
branch. After `git fetch upstream` (but before merging) it stays the same; after
`git merge upstream/main` it moves to the merged commit. So it always names the upstream code
that is actually in the build.

## Toolkit version numbers

`TOOLKIT_VERSION` in the `Makefile` follows semantic versioning, MAJOR.MINOR.PATCH:

- PATCH (0.1.0 -> 0.1.1): bug fixes, no new features.
- MINOR (0.1.x -> 0.2.0): new features or a merge of a newer upstream version.
- MAJOR: stays 0 while the project is in development; 1.0.0 when we consider it complete.

The commit in brackets is `git describe --always --abbrev=7 --dirty --exclude '*'` of HEAD:
the short commit hash, plus `-dirty` when tracked files have uncommitted changes.
**Never flash a `-dirty` build**: it cannot be traced back to a commit. Build releases from a
clean, committed tree.

Bump `TOOLKIT_VERSION` in its own commit when making a release. Tags are optional; if used,
name them `toolkit-vX.Y.Z` (the Makefile excludes `toolkit-*` tags when it describes the
upstream version, so they can never be mistaken for upstream tags).

## How the version gets into the firmware (build walk-through)

1. **Makefile, at the start of every `make`** (the `$(shell ...)` calls run git):
   - `UPSTREAM_BASE` = `git merge-base HEAD upstream/main`. If it cannot be found the build
     stops with "Upstream base not found" (e.g. a fresh clone without the `upstream` remote).
   - `GIT_VERSION` = `git describe --tags --long --always --exclude 'toolkit-*' <base>`,
     e.g. `v1.4-354-gd17726a`: nearest tag `v1.4`, 354 commits after it, commit `d17726a`.
   - `VERSION` = `"tinySA4_" + GIT_VERSION`.
   - `TOOLKIT_COMMIT` = short hash of HEAD, `-dirty` if modified.
2. **Makefile, `version.txt`**: it writes `v1.4-354-gd17726a toolkit-0.1.0 4d83002` to
   `version.txt` when that changed. Every object file depends on `version.txt`, so a new
   version recompiles everything. (`version.txt` is ignored by git.)
3. **Compiler command line**: the Makefile passes the strings as preprocessor macros:
   `-DVERSION=\"tinySA4_v1.4-354-gd17726a\" -DTOOLKIT_VERSION=\"0.1.0\" -DTOOLKIT_COMMIT=\"4d83002\"`.
   `-DNAME=value` works as if the source started with `#define NAME value`.
4. **`main.c`, `info_about[]`**: a constant array of string pointers, stored in flash. C joins
   adjacent string literals at compile time, so
   `"tinySA Toolkit " TOOLKIT_VERSION " (" TOOLKIT_COMMIT ")"` becomes the single string
   `"tinySA Toolkit 0.1.0 (4d83002)"` (no code runs for this). The line is wrapped in
   `#ifdef TOOLKIT_VERSION`, so the original tinySA (F072) build is unchanged.
5. **`ui.c`, `show_version()`**: draws `info_about[]` line by line on the VERSION screen. Its
   `shift` bit pattern adds an extra 5 pixel gap at one line to group the text; with one more
   line the bit moves one place, so the gap stays above `Kernel:`.
   **`main.c`, `cmd_info()`**: prints the same array on the console (`info`).
6. **`main.c`, `TINYSA_VERSION`** and **`fw_update.c`, `fw_header`**: use `VERSION` as before.

## Effect on the image (0.1.0 against the official v1.4-354-gd17726a)

| | Official | Toolkit 0.1.0 | Change |
|---|---|---|---|
| Firmware (`flash0`) | 212,492 B | 212,532 B | +40 B |
| `.text` (code) | 160,980 B | 160,980 B | 0 |
| `.rodata` (constants) | 43,852 B | 43,892 B | +40 B: the new text and one pointer |
| RAM (`.data`, `.bss`, stacks) | | | 0 |
| Compiler warnings | 8 | 8 | 0 |

The only symbol whose size changed is `info_about` (+4 B, one more pointer).
