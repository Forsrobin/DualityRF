# DualityRF on a Raspberry Pi 5

The SD image boots into **480 × 800 portrait** on a Raspberry Pi 5 with the
[Waveshare 4.3″ DSI LCD](https://www.electrokit.com/4.3lcd-800x480px-dsi-med-touch).
The same image also supports the [3.5″ SPI LCD (B) V2](https://www.electrokit.com/3.5ips-480x320px-hat-med-touch)
in 320 × 480 portrait. Select the panel before first boot. The HackRF One and
RTL-SDR Blog V3 can be disconnected during setup.

## Download and flash

1. Open [GitHub Releases](https://github.com/Forsrobin/DualityRF/releases) and choose a release
   with a Pi image. Under **Assets**, download `dualityrf-<version>-pi5-arm64.img.xz` and
   the matching `.img.xz.sha256`. Keep both files together. From that directory, run
   `sha256sum --check dualityrf-*-pi5-arm64.img.xz.sha256` on Linux.
2. **Back up your sessions and settings. Writing a new image erases the entire card.**
   Keep your working card intact for the first hardware test if you have a spare.
3. In [Raspberry Pi Imager](https://www.raspberrypi.com/software/) select the Pi 5,
   **Use custom**, the downloaded `.img.xz` and the target microSD card.
   Skip OS customisation and let Imager verify the write.
4. Check [display and touch](#display-and-touch) below. With power disconnected,
   attach the DSI ribbon or SPI HAT. Insert the card and power on.
   The first boot expands the ext4 partition to fill the card before starting the UI.
   Check the display orientation and tap buttons near all four corners. Open Devices
   to check that the connected radios appear.

The console runs as `duality`. Its sessions live in
`/home/duality/.local/share/duality-rf/Sessions/` on the second partition.
The ext4 filesystem uses 4 KiB blocks so you can also read it on a Linux workstation.
Copy your sessions off the card before reflashing. Automatic Pi EEPROM updates
are disabled to keep first-boot changes on the card.
The image includes wired DHCP and clock synchronisation. The UI starts offline.
There is no desktop, interactive login password, SSH server or preconfigured Wi-Fi.
Exiting the app restarts it after three seconds.

## Flash a local build from Linux

Run `./scripts/flash_sd.py` from the repository root. The flasher uses Python 3
with curses and lzma, Linux disk utilities (`lsblk` and `umount`) and `sudo`.
It reads local builds from `dist/pi/` and `dist/`. You can also put a downloaded
release image and its matching checksum in either directory.

1. Insert the SD card. Use **↑ / ↓** and **Enter** to choose a card, then choose
   an image. Builds are listed newest first with the build time in your local
   time zone. Older hash-named images and release files use the file modification time.
   **Esc** cancels either menu.
2. Check the device name, capacity and model. USB readers can look like removable
   USB drives. **Writing erases the entire selected device.** Type the requested
   device name to confirm or press **Enter** with an empty line to cancel.
3. Wait for the read-back check to pass before removing the card. The flasher
   handles both `.img` and `.img.xz` and checks a companion `.sha256` when present.
   If you use `dd` separately, decompress the XZ file first.

Use `./scripts/flash_sd.py --list` to see detected devices and builds. Use
`./scripts/flash_sd.py --dry-run` to try the menus and validate the image.
Both modes run without elevated privileges and leave all devices untouched.

The flasher excludes internal drives, system mounts, read-only media and disks
with active swap, RAID, LVM or encryption mappings. It recognises native SD
media and removable USB drives. It can unmount desktop mounts under `/media/`
and `/run/media/` after confirmation. Unmount other card partitions manually
before starting. If the card or its mounts change, select the device again.

## Build locally

From a Git checkout on Linux, use Docker Engine with BuildKit, Bash, Git, GNU coreutils
and xz. Allow several GB of free Docker storage and internet access to download the
build tools, Debian and Raspberry Pi packages and Waveshare overlay. Native ARM64 is
fastest. On x86-64, Docker and the container's chroot both need an ARM64 binfmt
handler with a static QEMU interpreter registered with the `F` flag. On Debian,
install `qemu-user-static` or `qemu-user` and `qemu-user-binfmt` as appropriate
for your distribution. Confirm emulation before building on x86-64.

```sh
docker run --rm --platform linux/arm64 debian:trixie-slim uname -m
# Expected output is aarch64
./scripts/build-pi-image.sh
(cd dist/pi && sha256sum --check *.img.xz.sha256)
```

Set `JOBS=2` before the build command to limit compiler parallelism on a small host.
The result is `dist/pi/dualityrf-pi5-arm64-v<version>-YYYY-MM-DD_HH-MM-SSZ.img.xz`
with a matching SHA-256 sidecar. The script reads the app version from
`CMakeLists.txt` and stamps each verified build in UTC. Builds include current
working tree edits. Rebuilding the same version keeps previous images available.
The manual release workflow still publishes its version-only asset name.

The builder runs in an ephemeral
container with `SYS_ADMIN` for the package bootstrap's mount namespace. Only build
trusted source. The build script passes no host drives or Docker socket to this
container and writes only the compressed image and checksum to the output directory.

On the disposable Ubuntu runner, the workflow sets `PI_IMAGE_UNCONFINED_APPARMOR=1`
for the build step so Docker permits the private devpts, proc and sysfs mounts.
This opts the assembly container out of Docker's AppArmor profile. Local builds
keep the default profile unless you explicitly set the same variable.

## Display and touch

### 4.3″ DSI LCD

Use a build containing `dualityrf-dsi.txt` on the boot partition. Earlier SPI-only
images need a new build. The [Waveshare guide](https://www.waveshare.com/wiki/4.3inch_DSI_LCD)
specifies Rev 2.2 for direct Pi 5 use. Confirm the label on the board.

1. With the Pi off, connect the 22-to-15-pin ribbon to **CAM/DISP 0** near Ethernet.
   The image selects `include dualityrf-dsi.txt` in `BOOT/config.txt` by default.
   For **CAM/DISP 1**, remove `,dsi0` in `BOOT/dualityrf-dsi.txt`.
   The `vc4-kms-dsi-7inch` overlay name is intentional for this Waveshare model.
2. On boot the kiosk looks for a connected 800 × 480 DSI mode and uses the matching
   DRM card. [Qt EGLFS](https://doc.qt.io/qt-6/embedded-linux.html) presents the
   widget UI in portrait. The launcher applies the inverse rotation to
   [libinput touch coordinates](https://doc.qt.io/qt-6/inputs-linux-device.html).
3. If both ends are reversed in the enclosure, power down, change
   `DUALITYRF_DSI_ROTATION=-90` to `DUALITYRF_DSI_ROTATION=90` in `BOOT/dualityrf.env`
   and reboot. That single setting rotates both the picture and touch.
4. Check all four corners, Back and the keypad with a finger. Test pinch zoom
   on a spectrum. Compare the waterfall with the panel idle and updating.
   Actual orientation, touch accuracy and radio interference need a hardware test.

### 3.5″ SPI LCD (B) V2

On images with both profiles, change `include dualityrf-dsi.txt` to
`include dualityrf-spi.txt` in `BOOT/config.txt` before booting the HAT. Use only one
include. The [Waveshare LCD (B) V2 overlay](https://www.waveshare.com/wiki/3.5inch_RPi_LCD_%28B%29)
rotates the framebuffer 180°. The service selects a writable 320 × 480 framebuffer
by size and runs Qt with `linuxfb`. The service retries if neither panel is ready.

The SPI calibration shifts reported taps down about 16 px at the top and 8 px
in the middle. The bottom edge and horizontal positions stay fixed. For a different
mounting orientation, change the following pair together with the Pi powered off.

| Orientation | `BOOT/dualityrf-spi.txt` | `BOOT/dualityrf.env` |
| --- | --- | --- |
| Enclosure | `dtoverlay=waveshare35b-v2,rotate=180,speed=16666667` | `DUALITYRF_SPI_MATRIX="-1.127 0 1.083 0 -1.1291 1.0812"` |
| Original portrait | `dtoverlay=waveshare35b-v2,rotate=0,speed=16666667` | `DUALITYRF_SPI_MATRIX="1.127 0 -0.083 0 1.1291 -0.0812"` |

Older SPI-only images keep the overlay in `BOOT/config.txt` and use
`QT_QPA_LIBINPUT_TOUCH_MATRIX` in `BOOT/dualityrf.env`. Use the same six numbers
for the matching rotation on those images.

### Display clock and interference test

The [LCD (B)](https://www.electrokit.com/3.5ips-480x320px-hat-med-touch)
transfers 16 bits per pixel over SPI. The image uses `speed=16666667`,
above the overlay's 15 MHz default. With the Pi 5's nominal
[200 MHz RP1 clock](https://datasheets.raspberrypi.com/rp1/rp1-peripherals.pdf)
the [SPI driver](https://github.com/raspberrypi/linux/blob/rpi-6.18.y/drivers/spi/spi-dw-core.c#L377-L379)
selects an even divisor of 12. Keep the final 7 in the setting. Rounding
down to 16666666 selects 14 and returns to the original clock.

The faster setting allows 33% more pixel data per second than 12.5 MHz.
The theoretical limits are 6.8 full screens or 26 updates of a 320 × 125
plot per second. Actual rates depend on the changed area and driver overhead.

| SPI setting | Peaks near the channel | Result |
| --- | --- | --- |
| Vendor default | 433.017, 433.910, 434.804 MHz | Observed on the assembled Pi |
| `speed=12500000` | 433.576, 434.357 MHz | Observed with no further false captures |
| `speed=16666667` (SPI default) | 433.315 and 434.358 MHz | Smooth display. The weaker 434.358 MHz peak was below the detection threshold. |

Compare LOOKING at 433.900 MHz and 2.000 MS/s with the same gain, antenna
position and RX corrections. Check the waterfall and stylus for glitches.
Test FOB separately at 433.800 MHz and ±40 kHz for false triggers.

To switch speeds without reflashing, power down, back up `BOOT/dualityrf-spi.txt`
and change only the `speed` value on the Waveshare line. Keep the rotation
and touch matrix unchanged. Eject the card and reboot. If the screen goes
blank, shows corruption or false captures return, restore `speed=12500000`.

## Build details

- The [Release workflow](../.github/workflows/release.yml) builds the SD image on ARM64
  for each new version. The release includes the image and checksum as individual files.
  Pushes to `main` run checks only. Start Release manually from `main` when
  ready to publish. See [the release guide](RELEASE.md).
  Local builds use the checked-out app version. Package repositories can change between builds.
- [The Dockerfile](../image/Dockerfile) compiles the release executable in Debian
  Trixie ARM64 and pins [rpi-image-gen](https://github.com/raspberrypi/rpi-image-gen)
  and the overlay checksum. The image combines a minimal Debian ARM64 root filesystem
  with Raspberry Pi firmware, kernel and packages. Build tools and the source tree
  stay in the builder.
- [The configuration](../image/config/pi5.yaml) selects Pi 5 and the disk layout.
  [The app layer](../image/layer/dualityrf.yaml) selects runtime packages.
  [The install hook](../image/install.sh) installs the kiosk, one-time SD expansion,
  hardware access rules and boot configuration, then checks the ARM64 dependencies.
- [Verification](../image/verify.sh) compares each partition in the finished disk
  against its source filesystem, checks Pi boot files and partition identifiers,
  runs a read-only filesystem check and confirms the enabled service and app binary.
  The host checks the compressed stream before publishing it. Physical display,
  touch and USB operation still need a boot test on the device.
