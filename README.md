# CrossPoint Reader — M5Stack PaperS3 port

This is a fork of [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader)
**1.6.5**, ported to the official **M5Stack PaperS3** development kit
([shop.m5stack.com](https://shop.m5stack.com/products/m5papers3-esp32s3-development-kit)).
That board is an ESP32-S3R8 with a 4.7" 960×540 16-gray e-paper panel, GT911
touch and a BM8563 RTC. Build with `pio run -e m5papers3`.

**The hardware support is no longer carried here.** It used to live in a fork
of freeink-sdk, written against the vendor's own MIT-licensed
`m5stack/M5Unified`/`m5stack/M5GFX` sources because no physical unit was
available at the time. The SDK has since taken PaperS3 support upstream, as
`FREEINK_DEVICE_PAPERS3` plus the `BoardPaperS3` library, including the EPD
power-rail fix this port needed, so the fork was retired and the `freeink-sdk`
submodule points back at [Free-Ink/freeink-sdk](https://github.com/Free-Ink/freeink-sdk).
What is left here is this repo's own: the `[env:m5papers3]` env, the shared
three-app partition table, and the dual-boot machinery below.

Read [`freeink-sdk/docs/m5stack-papers3-support.md`](https://github.com/Free-Ink/freeink-sdk/blob/main/docs/m5stack-papers3-support.md)
before flashing your own device. One caveat on top of it: that doc lists panel
rotation and the GT911 `flipX`/`flipY` as pending hardware validation, and they
were in fact confirmed on a real unit during this port, by a four-corner tap
test. Upstream simply has not marked them. If touch comes out mirrored on your
board, that is the first thing to suspect rather than your own wiring.

Still genuinely unvalidated: the IMU chip and address. Physical navigation
buttons do not exist on this board at all, so everything is touch-driven.

This is **not** the same hardware as the SDK's `papermono` board (different
touch chip, RTC, and power topology). See the doc above for the comparison if
you're not sure which one matches your device.

## The interface runs upside down

This port draws the whole UI rotated 180 degrees from the panel's native "up".
The board has no navigation buttons, so it is held by the bezel, and its reset
button sits exactly where a hand rests while reading. Turning the interface
over moves it to the far edge.

It is not a user setting, because it is a property of how the device is held,
not a preference. `-DCROSSPOINT_UI_ROTATE_180=1` in `[env:m5papers3]` turns it
on and no other env sets it.

The mechanism is one stored value rather than a transform sprinkled through the
drawing code. `GfxRenderer` already had all four orientations, and
`PortraitInverted` is exactly the half turn of `Portrait` (as
`LandscapeClockwise` is of `LandscapeCounterClockwise`), in both the drawing
transform and the touch transform. So `setOrientation()` stores the rotated
value in the member every geometry path already reads, and drawing, the bezel
insets and `tapToLogical()` all follow together. `getOrientation()` still
reports the unrotated value, which is what callers want: they use it to pick
portrait against landscape metrics, and a half turn does not change those.

Touch follows the screen by construction, not by a second correction. The four
orientations' `tapToLogical()` cases are the exact inverses of the matching
`rotateCoordinates()` cases, verified by round-tripping every case before this
went near hardware.

## Sleep from the Home menu

The power button on this board is wired straight to the power hardware, so the
firmware never sees it: a tap resets, a hold enters download mode, and a double
tap cuts power. Cutting power from a live screen leaves that screen frozen on
the e-ink, still looking usable. MicroBASIC and RetroComputer can make a feature
of that (a game left on display), but on a reader it just looks stuck.

So the Home menu has a **Sleep** entry after Settings, ahead of the dual-boot
siblings. It goes through the same `enterDeepSleep()` the inactivity timeout
uses, with the sleep screen chosen in Settings, so the panel shows the sleep
image before you double tap to cut power. Selecting it only raises a request;
the main loop services it beside the timeout check, because `enterDeepSleep()`
runs the current activity's `onExit()` and must not be called from inside the
Home activity's own loop. `-DCROSSPOINT_HOME_SLEEP=1` turns it on, and no other
env sets it.

## Dual-boot: sharing the device with MicroBASIC

The dev unit this port is developed on carries **two unrelated firmwares at
once**, so more than one project can use the same physical board without
reflashing the layout every time:

```
app0 / ota_0  0x20000   6656K   CrossPoint (this repo)
app1 / ota_1  0x6A0000  6656K   MicroBASIC or MicroWriter
                                (github.com/fperuzzo72/MicroWriter-BASIC-PaperS3)
```

The bootloader picks between them from `otadata`, so switching writes 32 bytes
and never touches an app image. On this build the Home menu lists the sibling
**after Settings**; selecting it reboots straight into it. MicroBASIC has the
same switch on its own status bar, so both directions work from the device.
`scripts/m5papers3-boot-slot.sh 0|1` does it from the host.

Gated behind `CROSSPOINT_DUAL_BOOT`, set only in `[env:m5papers3]`. Every
other target links stubs, detects nothing, and shows no extra menu entries.
Every other slot holding a valid image counts as a sibling, and the same rule
decides what the self-update refuses to overwrite.

**Flashing this board is not the same as flashing an X3/X4.** The web installer
and upstream's "Install firmware" section below do not apply: this device uses
its own partition table (`partitions_m5papers3.csv`, not `partitions.csv`), and
you write the app alone into its slot rather than a merged image. `pio run -t
upload` is wrong here too, since it also writes the bootloader, the partition
table, and a `boot_app0.bin` that resets the boot selection to slot 0.

For the same reason, CrossPoint's own SD/OTA **self-update refuses to run**
while a sibling occupies the other slot: its target is "the next OTA
partition", which here is MicroBASIC. Update over USB instead.

[`docs/m5papers3-dual-boot.md`](docs/m5papers3-dual-boot.md) has all of it:
the layout, the one-time migration, the day-to-day flashing recipe, and
recovery.

---

# CrossPoint Reader

[![Fund contributors](https://img.shields.io/badge/%F0%9F%91%91_Fund_contributors-royalty.dev-BB953A?style=for-the-badge&labelColor=1a1a1a)](https://app.royalty.dev/crosspoint-reader/crosspoint-reader)

CrossPoint is open-source e-reader firmware - community-built, fully hackable, free forever. It's maintained by a growing community of developers and readers who believe your device should do what you want - not what a manufacturer decided for you.

### Now running on:
- **ESP32C3-based** Xteink X4 and X3.
- **ESP32S3-based** Xteink X4Pro and X4Classic, Seeed reTerminal Sticky, M5PaperMono

Check [our Devices page](https://crosspointreader.com/devices) for the full list.

![CrossPoint Reader running on Xteink device](./docs/images/cover.jpg)

> If you're planning to buy an Xteink device, consider purchasing an **X3/X4 Developer Edition** through https://crosspointreader.com. CrossPoint receives a small share of each sale, helping fund development costs.

## What can CrossPoint do?

- **Reader engine**: EPUB 2/3 rendering with embedded-style option, image handling, hyphenation, kerning, adaptive table layouts, native CJK ruby annotations, chapter navigation, footnotes, bookmarks, dictionary lookups ([StarDict](docs/dictionary.md)), go-to-percent, auto page turn, orientation control, focus reading, KOReader progress sync and more.

- **Various formats**: native handling for `.epub`, `.xtc/.xtch`, `.txt`, and `.bmp`.

- **Touch reading**: follow EPUB links and look up words in the dictionary on touch-enabled devices.

- **Screenshots.**

- **Custom fonts**: install your favorite fonts on the SD card.

- **Tilt page turn (X3 and Sticky)**.

- **USB Drive mode (X4Pro)**: access the SD card as USB mass storage.

- **Library workflow**: indexed title/author search, recently-added and alphabetical views, multilingual grouping, folder browser, recent books, and SD-cache management.

- **Wireless workflows**:
  
  - File transfer web UI
  - EPUB Optimizer
  - Web settings UI/API (edit many device settings from browser)
  - WebSocket fast uploads
  - WebDAV handler
  - AP mode (hotspot) and STA mode (join existing Wi-Fi), both with QR helpers
  - Calibre wireless connect flow
  - OPDS browser with saved servers (up to 8), search, pagination, and direct download
  - OTA update checks and installs from GitHub releases

- **Customization**: night mode, multiple themes (Classic, Lyra, Lyra Extended, RoundedRaff), sleep screen modes including transparent overlays, front/side button remapping, status bar controls, power-button behavior, refresh cadence, and more.

- **Localization**: 34 UI languages and counting, including CJK font fallback and RTL support.

### Coming soon:

- More themes.

- Web plugins.

- Bluetooth pageturner.

- Much more! stay tuned.

---

## USB-locked devices (Xteink Unlocker)

Some Xteink units purchased from third-party stores (e.g. AliExpress) ship with USB flashing locked from the factory.
If your device is locked, you will need to use the **Xteink Unlocker** tool available at
https://crosspointreader.com/#unlock-tool before you can flash CrossPoint.

**You do not need this tool if you bought your device directly from xteink.com.** Those units are not locked.

**Not sure if your device is locked?** Power it on, connect the USB-C cable, and try flashing via the web flasher first (see
[Install firmware](#install-firmware) below). If the browser's serial device picker does not show your device, try a different
USB port or browser before assuming the device is locked. Only reach for the unlocker if the device still doesn't appear.

> ### ⚠️ WARNING: READ THIS BEFORE USING THE UNLOCKER ⚠️
> 
> **The only officially supported firmwares in the unlock tool are CrossPoint and CrossInk.**
> 
> Flashing any other firmware on a USB-locked device may **permanently brick the device** or leave it **permanently
> stuck on that firmware with no recovery path**. Once USB flashing is re-locked, your only way back is via OTA, and if
> the firmware you flashed doesn't support OTA, **there is no way out**.

## Install firmware

### Web installer (recommended)

1. Connect your device to your computer via USB-C and wake/unlock the device
2. Go to https://crosspointreader.com/#flash-tools, select your device (X3, X4, Xteink X4Pro, Seeed reTerminal Sticky, or M5PaperMono), and choose an official CrossPoint release.

### Web installer (specific version)

1. Connect your device to your computer via USB-C and wake/unlock the device
2. Download the firmware file for your device from [Releases](https://github.com/crosspoint-reader/crosspoint-reader/releases), or compile yourself.
3. Go to https://crosspointreader.com/#flash-tools, select your device, click "Custom .bin" and upload the firmware file.

### Revert to Official Firmware

To revert to the official firmware, you can also flash the latest official firmware using https://crosspointreader.com/#flash-tools.

### Command line

1. Install [`esptool`](https://github.com/espressif/esptool):

```bash
pip install esptool
```

2. Download the firmware file for your device from the [releases page](https://github.com/crosspoint-reader/crosspoint-reader/releases).
3. Connect your device via USB-C.
4. Find the device port. On Linux, run `dmesg` after connecting. On macOS:

```bash
log stream --predicate 'subsystem == "com.apple.iokit"' --info
```

5. Flash an X3 or X4:

```bash
esptool.py --chip esp32c3 --port /dev/ttyACM0 --baud 921600 write_flash 0x10000 /path/to/firmware.bin
```

   Flash an Xteink X4Pro, Seeed reTerminal Sticky, or M5PaperMono:

```bash
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 921600 write_flash 0x10000 /path/to/firmware.bin
```

### Manual

See [Development quick start](#development-quick-start) below.

---

## Custom SD-card fonts

On devices with external RAM enabled in CrossPoint, copy `.ttf`, `.otf`, or `.ttc` files to the SD card and select them as reader fonts. Put one file in `/fonts/` or `/.fonts/`, or put one family's files in a subfolder. See the [SD card font guide](./docs/sd-card-fonts.md) for the folder layout and styles.

On other devices, convert the font to `.cpfont` first. `.cpfont` files also work on devices with external RAM enabled and have better performance. No firmware reflash is needed to add fonts.

To make `.cpfont` files:

1. Go to https://crosspointreader.com/fonts and open the "SD-card font builder" form.
2. Upload up to four styles (regular, bold, italic, bold-italic), set the family name, point sizes, and Unicode range.
3. Download the generated `.cpfont` files.
4. Copy them to your SD card under `/fonts/YourFont/` (or `/.fonts/YourFont/` to hide the folder).
5. Select the font on the device from the font settings.

Conversion runs the firmware repo's `lib/EpdFont/scripts/fontconvert_sdcard.py` script unmodified, so output matches a local host build.

---

## Documentation

- [User Guide](./USER_GUIDE.md)
- [Web server usage](./docs/webserver.md)
- [Web server endpoints](./docs/webserver-endpoints.md)
- [Project scope](./SCOPE.md)
- [Contributing docs](./docs/contributing/README.md)
- [Touch and UI development](./docs/contributing/touch-and-ui.md) - how to build new screens on the FreeInkUI activity bases (UiListActivity and friends), plus build envs for the non-Xteink touch devices

---

## Development quick start

### Prerequisites

- [pioarduino PlatformIO Core](https://github.com/pioarduino/platformio-core) or [VS Code + pioarduino IDE](https://github.com/pioarduino/pioarduino-vscode-ide)
- Python 3.8+
- `clang-format` 21
- USB-C cable supporting data transfer

### Setup

```bash
git clone --recursive https://github.com/crosspoint-reader/crosspoint-reader
cd crosspoint-reader

# if cloned without --recursive:
git submodule update --init --recursive
```

### Nix/NixOS

Nix/NixOS users can enter the development shell with either `nix develop` (flakes) or `nix-shell`:

```bash
nix develop -f nix
# or
nix-shell nix
```

To flash a connected ESP32-C3 device, enable PlatformIO's udev rules in your NixOS configuration:

```nix
services.udev.packages = with pkgs; [ platformio-core.udev ];
```

After rebuilding the system configuration, reconnect the device or reload udev rules.

### Build / flash / monitor

```bash
pio run --target upload
```

### Contributor pre-PR checks

```bash
./bin/clang-format-fix
pio check -e default
pio run -e default
```

### Debugging

After flashing the new features, it’s recommended to capture detailed logs from the serial port.

First, make sure all required Python packages are installed:

```python
python3 -m pip install pyserial colorama matplotlib
```

After that run the script:

```sh
# For Linux
# This was tested on Debian and should work on most Linux systems.
python3 scripts/debugging_monitor.py

# For macOS
python3 scripts/debugging_monitor.py /dev/cu.usbmodem2101
```

Minor adjustments may be required for Windows.

---

## Internals

CrossPoint Reader is pretty aggressive about caching data down to the SD card to minimise RAM usage. The ESP32-C3 only has ~380KB of usable RAM, so we have to be careful. A lot of the decisions made in the design of the firmware were based on this constraint.

### Data caching

The first time chapters of a book are loaded, they are cached to the SD card. Subsequent loads are served from the
cache. This cache directory exists at `.crosspoint` on the SD card. The structure is as follows:

```text
.crosspoint/
├── epub_<hash>/         # one directory per book, named by content hash
│   ├── progress.bin     # reading position (chapter, page, etc.)
│   ├── cover.bmp        # generated cover image
│   ├── book.bin         # metadata: title, author, spine, TOC
│   ├── css_rules.cache  # parsed CSS rule cache
│   ├── img_*            # rendered image cache files
│   └── sections/        # per-chapter layout cache
│       ├── 0.bin
│       ├── 1.bin
│       └── ...
├── settings.json        # device settings
├── state.json           # resume/runtime state
└── recent.json          # recent books list
```

Removing `/.crosspoint` clears all cached metadata and forces a full regeneration on next open. Book deletes, overwrites, and moves done through the firmware or web UI clear or re-key matching caches; manual SD-card edits may leave stale cache directories behind.

For more details on the internal file structures, see the [file formats document](./docs/file-formats.md).

---

## Contributing

Contributions are welcome. If you're new to the codebase, start with the [contributing docs](./docs/contributing/README.md). For things to work on, check the [ideas discussion board](https://github.com/crosspoint-reader/crosspoint-reader/discussions/categories/ideas) — leave a comment before starting so we don't duplicate effort.

Everyone here is a volunteer, so please be respectful and patient. For governance and community expectations, see [GOVERNANCE.md](./GOVERNANCE.md).

---

## Community forks

One of the best things about open source is that anyone can take the code in a different direction. If you need something outside CrossPoint's [scope](./SCOPE.md), check out the community forks:

- [CrossInk](https://github.com/uxjulia/CrossInk) — UX focused with minimal reading stats and broader customizations for the reading experience.

- [papyrix-reader](https://github.com/bigbag/papyrix-reader) — Adds FB2 and MD format support. Actively maintained with Arabic script support. Custom themes.

- [inx](https://github.com/obijuankenobiii/inx) — Completely reimagines the user interface with tabbed navigation.

- [Witch(hunt) Reader](https://github.com/jpirnay/witchhunt-reader) — More faithful CSS styling and background work for slightly snappier interaction. Weather information panel. Markdown support.

**Note:** Many of these features will make their way into CrossPoint over time. Each project chooses its own priorities and tradeoffs.

Want to build your own device? Be sure to check out the [de-link](https://github.com/iandchasse/de-link) project or [OnePage Reader](https://github.com/MoveCall/onepage-reader).

---

CrossPoint Reader is **not affiliated with Xteink or any device manufacturer**.
