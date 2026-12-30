#!/usr/bin/env python3
"""Select a removable card and a DualityRF image, then write and verify it on Linux."""

import argparse
from contextlib import contextmanager
import curses
from dataclasses import dataclass
from datetime import datetime, timezone
import hashlib
import json
import lzma
import os
from pathlib import Path
import re
import stat
import struct
import subprocess
import sys
import time

DIST = Path(__file__).resolve().parents[1] / "dist"
CHUNK = 4 * 1024 * 1024
LOCAL_BUILD = re.compile(
    r"dualityrf-pi5-arm64-(v\d+\.\d+\.\d+)-(\d{4}-\d\d-\d\d_\d\d-\d\d-\d\dZ)\.img(?:\.xz)?"
)


@dataclass(frozen=True)
class Card:
    name: str
    size: int
    model: str
    serial: str
    device: str
    sequence: int
    mounted: tuple

    def label(self):
        kind = "SD" if self.name.startswith("mmc") else "USB removable"
        return f"/dev/{self.name}   {self.size / 1e9:.1f} GB   {kind}   {self.model}   {self.serial}".rstrip()


def cards(sys_block=Path("/sys/class/block")):
    columns = "NAME,TYPE,MAJ:MIN,SIZE,RO,RM,TRAN,MODEL,SERIAL,MOUNTPOINTS"
    output = subprocess.check_output(["lsblk", "--json", "--tree", "--bytes", "-o", columns])
    for disk in json.loads(output)["blockdevices"]:
        name = disk["name"]
        if disk["type"] != "disk" or disk["ro"] or not disk["size"]:
            continue
        # A USB reader may look identical to a normal removable USB drive.
        # Native SD and internal eMMC both use mmcblk names. Check the media.
        try:
            if re.fullmatch(r"mmcblk[0-9]+", name):
                if (sys_block / name / "device/type").read_text().strip() != "SD":
                    continue
            elif not (re.fullmatch(r"sd[a-z]+", name) and disk["tran"] == "usb" and disk["rm"]):
                continue
            sequence = int((sys_block / name / "diskseq").read_text())
        except FileNotFoundError:
            continue

        # Reject the entire disk for any system mount, swap, encryption, RAID
        # or LVM child. Only desktop automounts can be unmounted by this tool.
        partitions = disk.get("children", [])
        if any(p["type"] != "part" or p.get("children") for p in partitions):
            continue
        mounts = tuple(
            (p["name"], path)
            for p in [disk, *partitions]
            for path in p["mountpoints"] or []
            if path
        )
        if any(not path.startswith(("/run/media/", "/media/")) for _, path in mounts):
            continue
        yield Card(
            name,
            disk["size"],
            disk["model"] or "",
            disk["serial"] or "",
            disk["maj:min"],
            sequence,
            mounts,
        )


def build_time(path):
    # A copied build can have a new mtime. Prefer its original UTC stamp.
    match = LOCAL_BUILD.fullmatch(path.name)
    if match:
        try:
            stamp = datetime.strptime(match[2], "%Y-%m-%d_%H-%M-%SZ")
            return stamp.replace(tzinfo=timezone.utc)
        except ValueError:
            pass
    return datetime.fromtimestamp(path.stat().st_mtime, timezone.utc)


def images(dist=DIST):
    # Skip in-progress .build.* directories, symlinks and unrelated downloads.
    found = [
        p
        for folder in (dist / "pi", dist)
        for p in folder.glob("dualityrf-*.img*")
        if re.fullmatch(r"dualityrf-(?:pi5-arm64-[\w.-]+|[\w.-]+-pi5-arm64)\.img(?:\.xz)?", p.name)
        and p.is_file()
        and not p.is_symlink()
        and p.stat().st_size
    ]
    return sorted(found, key=build_time, reverse=True)


def image_label(path):
    stamp = build_time(path).astimezone().strftime("%Y-%m-%d %H:%M:%S")
    match = LOCAL_BUILD.fullmatch(path.name)
    if match:
        return f"{stamp}   {match[1]}   Pi 5 ARM64   {path.relative_to(DIST)}"
    return f"{stamp}   {path.relative_to(DIST)}"


def select_card_and_image(screen, targets, builds):
    screen.keypad(True)
    curses.set_escdelay(40)
    highlight = curses.A_REVERSE
    if curses.has_colors() and curses.COLORS >= 8:
        curses.init_pair(1, curses.COLOR_WHITE, curses.COLOR_MAGENTA)
        highlight = curses.color_pair(1) | curses.A_BOLD
    try:
        curses.curs_set(0)
    except curses.error:
        pass
    card = targets[
        choose(
            screen,
            "1/2   Choose the SD card or USB reader",
            [c.label() for c in targets],
            highlight,
        )
    ]
    index = choose(
        screen,
        f"2/2   Choose an image for /dev/{card.name} (newest first)",
        list(map(image_label, builds)),
        highlight,
    )
    return card, builds[index]


def choose(screen, title, labels, highlight):
    index = 0
    while True:
        height, width = screen.getmaxyx()
        if height < 7 or width < 38:
            raise ValueError("Enlarge the terminal to at least 38 columns and 7 lines.")
        rows = height - 5
        start = min(max(0, index - rows // 2), max(0, len(labels) - rows))
        screen.erase()
        screen.addnstr(0, 1, "DualityRF  /  Flash SD card", width - 2, curses.A_BOLD)
        screen.addnstr(2, 1, title, width - 2)
        for i in range(start, min(start + rows, len(labels))):
            selected = i == index
            screen.addnstr(
                3 + i - start,
                1,
                ("> " if selected else "  ") + labels[i],
                width - 2,
                highlight if selected else curses.A_NORMAL,
            )
        screen.addnstr(height - 1, 1, "Up/Down  Move   Enter  Select   Esc  Cancel", width - 2)
        key = screen.getch()
        if key in (curses.KEY_UP, ord("k")):
            index = (index - 1) % len(labels)
        elif key in (curses.KEY_DOWN, ord("j")):
            index = (index + 1) % len(labels)
        elif key in (10, 13, curses.KEY_ENTER):
            return index
        elif key in (27, ord("q")):
            raise KeyboardInterrupt


def copy_stream(source, size, phase, target=None):
    digest = hashlib.sha256()
    done = 0
    updated = 0
    while done < size:
        block = source.read(min(size - done, CHUNK))
        if not block:
            raise ValueError(f"{phase} stopped early at {done} bytes.")
        if target is not None and target.write(block) != len(block):
            raise OSError("Short write to the card.")
        digest.update(block)
        done += len(block)
        if time.monotonic() >= updated or done == size:
            print(
                f"\r{phase}   {done / size:5.1%}   {done / 1e6:.0f} / {size / 1e6:.0f} MB",
                end="\n" if done == size else "",
                flush=True,
            )
            updated = time.monotonic() + 0.25
    return digest.hexdigest()


@contextmanager
def open_image(path):
    with path.open("rb") as raw:
        checksum = Path(f"{path}.sha256")
        if checksum.exists():
            expected = checksum.read_text().split(maxsplit=1)
            actual = copy_stream(raw, os.fstat(raw.fileno()).st_size, "Checking SHA-256")
            if not expected or actual != expected[0]:
                raise ValueError("The SHA-256 checksum does not match the image.")
            raw.seek(0)
        else:
            print("No companion .sha256 file. Only image integrity will be checked.")
        if path.suffix == ".xz":
            with lzma.LZMAFile(raw) as source:
                yield source
        else:
            yield raw


def inspect_image(source, capacity):
    # Match the two-partition layout checked by image/verify.sh. Reading the
    # whole image also checks the XZ stream before any existing data is erased.
    header = source.read(512)
    if header[510:] != b"\x55\xaa" or header[446] != 128 or header[450] != 12 or header[466] != 131:
        raise ValueError("Expected a DualityRF Pi image with a boot and root partition.")
    boot, boot_size = struct.unpack_from("<II", header, 454)
    root, root_size = struct.unpack_from("<II", header, 470)
    size = (root + root_size) * 512
    if not boot or not boot_size or boot + boot_size > root or not root_size:
        raise ValueError("Invalid image partition sizes.")
    if size > capacity:
        raise ValueError(f"The image needs {size} bytes. This card is too small.")
    source.seek(0)
    digest = copy_stream(source, size, "Checking image")
    if source.read(1):
        raise ValueError("Unexpected data after the root partition.")
    source.seek(0)
    return size, digest


def write_and_verify(disk, source, size, digest):
    disk.seek(0)
    if copy_stream(source, size, "Writing", disk) != digest:
        raise ValueError("Image changed during writing. Reflash the card.")
    disk.flush()
    os.fsync(disk.fileno())
    os.posix_fadvise(disk.fileno(), 0, size, os.POSIX_FADV_DONTNEED)
    disk.seek(0)
    if copy_stream(disk, size, "Verifying card") != digest:
        raise ValueError("Read-back verification failed. Do not boot this card.")


def write_card(card, source, size, digest):
    if card not in cards():
        raise ValueError("Card or mounts changed. Select the card again.")
    for name, _ in card.mounted:
        subprocess.run(["umount", "--", f"/dev/{name}"], check=True)
    path = f"/dev/{card.name}"
    # Linux refuses an exclusive block-device open if a filesystem is mounted.
    fd = os.open(path, os.O_RDWR | os.O_EXCL | os.O_NOFOLLOW)
    with os.fdopen(fd, "r+b", buffering=0) as disk:
        info = os.fstat(fd)
        device = f"{os.major(info.st_rdev)}:{os.minor(info.st_rdev)}"
        seq = int((Path("/sys/class/block") / card.name / "diskseq").read_text())
        if (
            not stat.S_ISBLK(info.st_mode)
            or device != card.device
            or seq != card.sequence
            or disk.seek(0, os.SEEK_END) != card.size
        ):
            raise ValueError("The selected device changed. No data was written.")
        write_and_verify(disk, source, size, digest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--list", action="store_true", help="show cards and local builds, then exit"
    )
    parser.add_argument(
        "--dry-run", action="store_true", help="select and check an image without writing"
    )
    args = parser.parse_args()
    targets, builds = list(cards()), images()
    if args.list:
        print("Removable cards and USB readers")
        print("\n".join(c.label() for c in targets) or "None detected")
        print("Local builds")
        print("\n".join(map(image_label, builds)) or "None found")
        return
    if not targets:
        raise ValueError(
            "No eligible SD card. Insert one and unmount any manually mounted partitions."
        )
    if not builds:
        raise ValueError("No Pi image in dist/pi or dist. Run ./scripts/build-pi-image.sh first.")
    if not sys.stdin.isatty() or not sys.stdout.isatty():
        raise ValueError("Use an interactive terminal or --list.")
    if not args.dry_run and os.geteuid() != 0:
        os.execvp("sudo", ["sudo", "--", "/usr/bin/python3", "-I", str(Path(__file__).resolve())])

    card, path = curses.wrapper(select_card_and_image, targets, builds)
    print(f"Card    {card.label()}\nImage   {path}")
    for _, mount in card.mounted:
        print(f"Will unmount   {mount}")
    with open_image(path) as source:
        size, digest = inspect_image(source, card.size)
        if args.dry_run:
            print("Dry run complete. Nothing was unmounted or written.")
            return
        if card.name.startswith("sd"):
            print("USB drives can look like SD readers. Check the device and capacity above.")
        print(f"ERASE ALL DATA on /dev/{card.name} and write {size:,} bytes.")
        if input(f"Type {card.name} to continue, or press Enter to cancel: ") != card.name:
            print("Cancelled.")
            return
        write_card(card, source, size, digest)
    print("Verified. Remove the card and insert it into the powered-off Pi.")


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        sys.exit("Cancelled. If writing started, reflash before booting.")
    except (
        OSError,
        ValueError,
        lzma.LZMAError,
        subprocess.CalledProcessError,
        curses.error,
    ) as error:
        sys.exit(f"Flash stopped. {error}")
