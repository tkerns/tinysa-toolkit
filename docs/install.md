# Install the Toolkit

From a tinySA Ultra with the official firmware to the Toolkit, on Windows. You can go back at any time.

> **Only for the tinySA Ultra.** Do not install this on the original, smaller tinySA (basic).
> Use it at your own risk: this is unofficial firmware, and it is still in development.

**Short version:** run SELF TEST, get tinySA-App, save a backup with **Save flash**, upload the Toolkit file, run SELF
TEST again.

## Do I need to update old firmware first?

**No. You can go straight from any official version to the Toolkit.** The update runs in *DFU mode*, a small program that is
built into the chip. It does not depend on the firmware that is installed, and an update cannot damage it.

Old firmware does matter in three ways. Look up your version under **CONFIG > VERSION**, for example `tinySA4_v1.4-217`:

| Your version | What to expect |
|---|---|
| Older than v1.4-266 | tinySA-App warns "Old firmware: may stop answering over USB". The backup and the update still work, because they use DFU mode |
| Older official versions | The button that starts DFU mode may just restart the tinySA. Use the jog switch instead ([step 4](#4-start-dfu-mode)) |
| Older than v1.4-345, or newer than v1.4-360 | Run **LEVEL CAL** once after installing ([step 8](#8-calibrate-the-level-if-needed)). Very old saved settings are not loaded at all |

The Toolkit is based on official version v1.4-354.

## What you need

- A tinySA Ultra. The Toolkit was tested on one unit: model **ZS405**, hardware V0.4.5.1.1. The Ultra+ models **ZS406 and
  ZS407** use the same official firmware file, but the Toolkit has **not been tested** on them.
- A PC with 64-bit Windows 10 or 11. For Mac and Linux, see [below](#mac-and-linux).
- A USB-C cable that carries data, not only power. Connect it directly to the PC.
- A charged battery.

## 1. Check the tinySA before you change anything

1. Take everything off the RF connector.
2. Touch the screen, then **CONFIG > SELF TEST**. Note which tests pass. If something fails now, the update did not cause it.
3. **CONFIG > VERSION**: take a photo. It shows the firmware version and the hardware version.

Presets are normally kept. Write down any that you would miss.

## 2. Download tinySA-App

tinySA-App is the free Windows program from the makers of the tinySA. It saves the backup and installs the firmware.

1. Open <http://dfu.tinydevices.org/tinySA/Windows/> and download the newest `tinySA-App-....zip`.
2. Unzip it into its own folder. Do not start it from inside the zip file.
3. Start **tinySA-App.exe**. There is nothing to install. Your virus scanner may warn the first few times.

The [official tinySA-App guide](https://tinysa.org/wiki/pmwiki.php?n=Main.TinySAApp) describes the whole program.

## 3. Download the Toolkit

You need **one file**, and no GitHub account.

1. Open the [releases page](https://github.com/tkerns/tinysa-toolkit/releases). Under the newest release, open **Assets** and
   click the file that ends in **`.bin`**, for example `tinySA4_toolkit-0.8.7-4881358.bin`.

   You do not need "Source code (zip)", "Source code (tar.gz)" or the green **Code** button: those are for programmers.
2. Check that the file arrived complete. Open PowerShell in the download folder:

   ```
   Get-FileHash .\tinySA4_toolkit-0.8.7-4881358.bin
   ```

   The long number must be the same as the SHA-256 in the release notes. Capitals do not matter.

## 4. Start DFU mode

1. Connect the tinySA with the USB cable, switch it on, and connect to it in tinySA-App.
2. Open **Tools > Firmware update**.
3. Click **Restart the connected tinySA in DFU mode**.

Did it just restart, or does the app not connect? Do it by hand:

1. Switch the tinySA off.
2. **Press and hold the jog switch, switch the tinySA on, then let go.**
3. Connect the USB cable.

**The screen stays black. That is correct.** The tinySA now appears under **DFU device** in tinySA-App. If not, see
[No DFU device](#no-dfu-device).

## 5. Save a backup

**Do not skip this.** The backup holds your firmware together with your own calibration and settings.

1. In the same window, click **Save flash**.
2. Give the file a clear name, for example `my-tinySA-backup-v1.4-217.bin`.
3. Check its size in Windows: 256 KB, exactly **262,144 bytes**. If it is smaller, save it again.
4. Copy it to a second place, such as a USB stick or cloud storage.

The backup belongs to this one tinySA. Never put it on another one: the calibration would be wrong.

Also download the official firmware, as a second way back: the newest `tinySA4_....bin` from
<http://dfu.tinydevices.org/tinySA4/DFU/>. Older versions are in the `old` folder there.

## 6. Install

1. Still in **Tools > Firmware update**, click **Browse** and choose the Toolkit file. **Not your backup.**
2. Tick **Verify**.
3. Click **Upload**. Do not touch the cable or the switch until it is done.
4. Click **Leave DFU**, or switch the tinySA off and on.

You now see the Toolkit home screen:

![The Toolkit home screen](user-guide/images/home.png)

tinySA-App replaces only the firmware. Your calibration and settings stay in the tinySA.

> With other programs, **never choose "full chip erase" or "mass erase"**. That deletes your calibration.

## 7. Check that it works

1. Touch **Classic analyzer**, then touch the screen for the menu.
2. **CONFIG > VERSION** must show the Toolkit version, for example 0.8.7.
3. Take everything off the RF connector and run **CONFIG > SELF TEST**. The result must be as good as in step 1. On our
   unit all 14 tests pass.

Does a test fail that passed before? Run it once more with nothing connected. If it still fails, go back to the official
firmware and compare.

The official guide also advises **CONFIG > MORE > CLEAR CONFIG** (code 1234) when the self test fails. It **deletes your
calibration**, so do it only with a backup, and run LEVEL CAL afterwards.

## 8. Calibrate the level if needed

Do this once if your old version was older than v1.4-345 or newer than v1.4-360, after CLEAR CONFIG, or if levels look wrong.

1. Connect the **CAL** and **RF** connectors with one of the short cables that came with the tinySA.
2. **CONFIG > LEVEL CAL**, and wait until it is done.
3. Take the cable off.

"Signal level incorrect" means that the cable is missing, loose or bad.

## Before you use it

**Never connect a transmitter directly to the tinySA.** Read
[Connect a transmitter safely](user-guide/connect-a-transmitter.md), then [Getting started](user-guide/getting-started.md).

## Go back to the official firmware

Start DFU mode as in [step 4](#4-start-dfu-mode), then upload one of these files:

| File | You get |
|---|---|
| The official `tinySA4_....bin` | Official firmware, with your current calibration and settings. Run LEVEL CAL if its version is newer than v1.4-360 |
| Your own 256 KB backup | Everything as it was on the day of the backup, calibration included |

Going back with the official file is the normal way. Restoring a complete backup should work in the same way, but we have not
tested it.

## Problems

### The screen stays black after the update

This is not a broken tinySA. The update was probably interrupted, and you can repeat it:

1. Close tinySA-App, switch the tinySA off, unplug USB.
2. Hold the jog switch, switch on, let go.
3. Connect USB, if possible to another port. Start tinySA-App and upload the file again, with **Verify**.

If it fails again, try another cable, or an old USB 2.0 hub in between. This happened to us once, and uploading again fixed it.

### No DFU device

- Is the screen black? If you see anything on it, the tinySA is not in DFU mode. Repeat step 4 by hand.
- Try another cable. Many USB-C cables only charge.
- Open the Windows **Device Manager** and look for **STM32 BOOTLOADER**. With a yellow exclamation mark, or as an unknown
  device, it needs a driver:
  1. Download **Zadig** from <https://zadig.akeo.ie/> and start it while the tinySA is in DFU mode.
  2. Choose **STM32 BOOTLOADER** in the list. If it is not there: **Options > List All Devices**. **Do not choose any other
     device**, or your mouse or keyboard may stop working.
  3. Choose **WinUSB** and click the install button. Then start tinySA-App again.

### tinySA-App does not connect in normal mode

You do not need a normal connection to install: use the jog switch for DFU mode. Otherwise close other programs that use the
tinySA, and switch it off and on.

### Windows or the browser blocks the download

The official download address has no https, so some browsers warn. Check that the address is exactly the one above, and
download only from there. Search results also offer other programs and copies.

## Mac and Linux

tinySA-App runs only on Windows. The official guide names `dfu-util` for the other systems. **We have not tested this with the
Toolkit.** Put the tinySA in DFU mode with the jog switch, then:

Save the backup first:

```
dfu-util -a 0 -s 0x08000000:262144 -U my-tinySA-backup.bin
```

Then install:

```
dfu-util -a 0 -s 0x08000000:leave -D tinySA4_toolkit-0.8.7-4881358.bin
```

## Other ways

- **STM32CubeProgrammer** also works, but version 2.16 has a fault and cannot update the tinySA. Never use its full chip erase.
- **SD card** (**UPDATE FIRMWARE** in the STORAGE menu, official v1.4-245 or newer): not tested with the Toolkit, and it makes no
  backup.

Official instructions: [Updating the firmware](https://tinysa.org/wiki/pmwiki.php?n=Main.UpdatingTheFirmware).
