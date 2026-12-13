# M5PaperS3 dual boot: Tactility and CrossPoint

Since 2026-12-13 the PaperS3 unit carries two firmwares at once, on
Tactility's own partition table, bootloader and otadata:

| slot  | offset     | size  | app                     |
|-------|------------|-------|-------------------------|
| ota_0 | `0x020000` | 7936K | Tactility               |
| ota_1 | `0x7E0000` | 7936K | CrossPoint (this repo)  |

```
nvs       data  nvs       0x9000     24K
otadata   data  ota       0xF000      8K
phy_init  data  phy       0x11000     4K
ota_0     app   ota_0     0x20000   7936K   <- Tactility
ota_1     app   ota_1     0x7E0000  7936K   <- CrossPoint
```

That table comes from Tactility's official `m5stack-papers3` release
(Tactility `partitions-16mb-with-sd.csv`, which leaves the offsets blank for
its build to place). [`partitions_m5papers3.csv`](../partitions_m5papers3.csv)
mirrors it with the offsets written out, so that "Checking size" in
`[env:m5papers3]` measures the real ota_1 ceiling. It is never written to the
device, and its entries are byte-identical to the table Tactility's own build
produces.

## Flashing

Write the app alone, into ota_1:

```bash
pio run -e m5papers3
python3 -m esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX --baud 921600 \
    write_flash 0x7E0000 .pio/build/m5papers3/firmware.bin
```

The port name changes with the USB socket, so look it up with
`ls /dev/cu.usbmodem*`. Before writing, read the live table and check that
ota_1 is at `0x7e0000`:

```bash
python3 -m esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX read_flash 0x8000 0xC00 pt.bin
python3 ~/.platformio/packages/framework-espidf/components/partition_table/gen_esp32part.py pt.bin
```

Never write the bootloader, the partition table or otadata. Tactility depends
on all three. That rules out `pio run -t upload` and any merged image.

Never use Tactility's online update while CrossPoint is installed: it writes
into ota_1 and erases this reader.

## Switching which app boots

From the device: the CrossPoint Home menu lists every other slot holding a
valid image after Settings (and after the Sleep entry), by the name that
firmware registered in NVS (`ota_names`, key `ota_<slot>`). Tactility registers
itself as "Tactility". Tactility has a matching built-in "CrossPoint" app that
switches the other way.

From the host, prefer reading over writing:

```bash
scripts/m5papers3-boot-slot.sh        # what is selected now
```

Avoid `scripts/m5papers3-boot-slot.sh 0|1` on this unit. It wraps ESP-IDF's
`otatool.py switch_ota_partition`, which copies the old otadata and rewrites
only the sequence number and CRC, never the state field. Tactility's bootloader
has app rollback enabled (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`), so what it
boots then depends on whatever state was left in that sector. Both apps write
a full entry with state VALID; switch from the device instead.

## How the switch works

`src/util/OtaApps.h` holds the whole mechanism. Around it, only the Home
menu's item count, its `default:` case, and one
`registerOtaAppName("CrossPoint")` in `main.cpp` change. It is gated behind
`CROSSPOINT_DUAL_BOOT`, set only in `[env:m5papers3]`, so every other target
compiles stubs: nothing is detected and the menu grows no entries.

* The switch goes through `ota_boot::switchTo()` rather than
  `esp_ota_set_boot_partition()`, which fails on this silicon with a bogus
  efuse-blk-rev verification error.
* The bootloader boots slot `(seq - 1) % <number of OTA slots>`, so
  `switchTo()` counts the OTA app partitions instead of assuming two.
* `switchTo()` leaves the new slot's otadata state as "new" (pending verify).
  That is right for a real firmware update and wrong here: neither app calls
  `esp_ota_mark_app_valid_cancel_rollback()`, so the next reset would roll back
  to the other slot. `confirmLastOtaSwitch()` flips just that entry to valid.
* A slot is a sibling if it holds a readable image, not if its
  `esp_app_desc_t.project_name` differs. Every image built against the prebuilt
  Arduino libs is stamped `arduino-lib-builder`, so names cannot tell apps
  apart on this board.
* The **Cover Grid** theme builds its own home items and never draws appended
  rows, so detection is skipped under it. If Tactility is missing from Home,
  check the UI theme in Settings first.
* Since 2.0.0 the fifth built-in Home item is shown for plugins as well as OPDS
  servers (`hasLibrarySlot()`). The `default:` case must count it with the same
  condition the menu switch uses, or the Sleep entry and the sibling shift by
  one.

## The sibling-slot guard

`esp_ota_get_next_update_partition()` returns "the other OTA slot", which here
is Tactility, not a spare copy of this firmware. Without a guard, CrossPoint's
own SD/OTA self-update would erase it.

`firmware_flash::destHoldsForeignApp()` refuses with
`Result::SIBLING_APP_PROTECTED` before erasing a single byte whenever the
target holds a valid image. It is the same function the Home menu uses, so
"shown on Home" and "protected from self-update" cannot disagree. Builds
without `CROSSPOINT_DUAL_BOOT` keep the project_name comparison, because on a
plain A/B device the other slot really is a spare copy of this firmware.

So **self-update is disabled on this unit**, by design. Update over USB.

## Earlier layouts

* 2026-08-25 to 2026-09-30: two 6656K slots, CrossPoint and MicroBASIC.
* 2026-09-30 to 2026-12-13: three apps, CrossPoint (app0), MicroBASIC (app1,
  `0x620000`) and RetroComputer (app2, `0x8A0000`).

The three-app state is saved whole, with a restore recipe, in
`~/github/_backups/papers3-2026-12-13-pre-tactility/` on the owner's machine.
Writing its `full-16MB.bin` at `0x0` brings it back, and removes Tactility.
