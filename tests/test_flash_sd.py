"""Hardware-free tests for the SD card selector and image writer."""

from contextlib import redirect_stdout
from dataclasses import replace
from datetime import datetime, timezone
from hashlib import sha256
from io import BytesIO, StringIO
import json
import lzma
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import Mock, patch

from scripts import flash_sd


def disk(name="sdc", **fields):
    return {
        "name": name,
        "type": "disk",
        "size": 32_000_000_000,
        "ro": False,
        "rm": True,
        "tran": "usb",
        "maj:min": "8:32",
        "model": "Reader",
        "serial": "abc",
        "mountpoints": [None],
        **fields,
    }


def partition(mount):
    return {"name": "sdc1", "type": "part", "mountpoints": [mount]}


def image_bytes():
    data = bytearray(8 * 512)
    data[510:512] = b"\x55\xaa"
    data[446], data[450], data[466] = 128, 12, 131
    struct.pack_into("<II", data, 454, 1, 2)
    struct.pack_into("<II", data, 470, 3, 5)
    return bytes(data)


class FlasherTest(unittest.TestCase):
    def setUp(self):
        self.base = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(redirect_stdout(StringIO()))

    def scan(self, *disks, media="SD"):
        for dev in disks:
            sys = self.base / dev["name"]
            (sys / "device").mkdir(parents=True, exist_ok=True)
            (sys / "device/type").write_text(media)
            (sys / "diskseq").write_text("12")
        with patch.object(
            flash_sd.subprocess, "check_output", return_value=json.dumps({"blockdevices": disks})
        ):
            return list(flash_sd.cards(self.base))

    def test_only_writable_removable_cards(self):
        devices = self.scan(
            disk(),
            disk("sda", tran="sata"),
            disk("sdb", rm=False),
            disk("sdd", ro=True),
            disk("sde", size=0),
            disk("mmcblk0", tran=None, rm=False),
            disk("sdc1", type="part"),
        )
        self.assertEqual([d.name for d in devices], ["sdc", "mmcblk0"])
        self.assertEqual(self.scan(disk("mmcblk0"), media="MMC"), [])

    def test_arrow_keys_and_escape(self):
        screen = Mock()
        screen.getmaxyx.return_value = (7, 80)
        screen.getch.side_effect = [
            flash_sd.curses.KEY_UP,
            flash_sd.curses.KEY_DOWN,
            flash_sd.curses.KEY_DOWN,
            13,
            27,
        ]
        labels = ["first", "second", "third"]
        self.assertEqual(flash_sd.choose(screen, "Pick an image", labels, 0), 1)
        with self.assertRaises(KeyboardInterrupt):
            flash_sd.choose(screen, "Pick a card", labels, 0)

    def test_protect_system_disks_even_if_removable(self):
        for mounted in ["/", "/boot/firmware", "/home", "[SWAP]", "/mnt/manual"]:
            with self.subTest(mounted=mounted):
                self.assertEqual(self.scan(disk(children=[partition(mounted)])), [])
        self.assertEqual(self.scan(disk(mountpoints=["/"])), [])
        encrypted = dict(partition(None), children=[{"type": "crypt", "mountpoints": ["/"]}])
        self.assertEqual(self.scan(disk(children=[encrypted])), [])
        (card,) = self.scan(disk(children=[partition("/run/media/user/BOOT")]))
        self.assertEqual(card.mounted, (("sdc1", "/run/media/user/BOOT"),))

    def test_swapped_card_aborts_before_unmount_or_open(self):
        (card,) = self.scan(disk(children=[partition("/media/user/BOOT")]))
        with (
            patch.object(flash_sd, "cards", return_value=[replace(card, sequence=17)]),
            patch.object(flash_sd.os, "open") as opener,
            patch.object(flash_sd.subprocess, "run") as unmount,
        ):
            with self.assertRaisesRegex(ValueError, "changed"):
                flash_sd.write_card(card, BytesIO(), 0, "")
            opener.assert_not_called()
            unmount.assert_not_called()

    def test_dry_run_and_cancel_leave_devices_untouched(self):
        (card,) = self.scan(disk())
        image = self.base / "dualityrf-2.4.0-pi5-arm64.img"
        image.write_bytes(image_bytes())
        self.enterContext(patch.object(flash_sd, "cards", return_value=[card]))
        self.enterContext(patch.object(flash_sd, "images", return_value=[image]))
        self.enterContext(patch.object(flash_sd.curses, "wrapper", return_value=(card, image)))
        self.enterContext(patch.object(flash_sd.os, "geteuid", return_value=0))
        self.enterContext(patch("sys.stdin.isatty", return_value=True))
        self.enterContext(patch("sys.stdout.isatty", return_value=True))
        writer = self.enterContext(patch.object(flash_sd, "write_card"))
        with patch("sys.argv", ["flash_sd.py", "--dry-run"]), patch("builtins.input") as prompt:
            flash_sd.main()
            prompt.assert_not_called()
        for answer in ["", "yes", "sda"]:
            with patch("sys.argv", ["flash_sd.py"]), patch("builtins.input", return_value=answer):
                flash_sd.main()
        writer.assert_not_called()

    def test_image_selection_skips_partial_outputs(self):
        local = self.base / "pi/dualityrf-pi5-arm64-123abc-dirty.img.xz"
        release = self.base / "dualityrf-2.4.0-pi5-arm64.img"
        partial = self.base / "pi/.build.123/dualityrf-pi5-arm64-abcdef.img.xz"
        partial.parent.mkdir(parents=True)
        for f in [local, release, partial, self.base / "other.img", Path(f"{local}.sha256")]:
            f.write_bytes(b"placeholder")
        os.utime(local, (10, 10))
        self.assertEqual(flash_sd.images(self.base), [release, local])

    def test_build_date_survives_copy_and_version_changes(self):
        folder = self.base / "pi"
        folder.mkdir()
        newer = folder / "dualityrf-pi5-arm64-v2.4.0-2026-12-30_22-03-04Z.img.xz"
        older = folder / "dualityrf-pi5-arm64-v2.5.0-2026-12-30_22-03-03Z.img.xz"
        legacy = folder / "dualityrf-pi5-arm64-0cb7430bf7ff.img.xz"
        for i, path in enumerate([newer, older, legacy]):
            path.write_bytes(b"placeholder")
            os.utime(path, (10 + i, 10 + i))
        self.assertEqual(flash_sd.images(self.base), [newer, older, legacy])
        date = datetime(2026, 12, 30, 22, 3, 4, tzinfo=timezone.utc)
        self.assertEqual(flash_sd.build_time(newer), date)
        with patch.object(flash_sd, "DIST", self.base):
            label = flash_sd.image_label(newer)
            self.assertIn("v2.4.0", label[:32])
            self.assertTrue(label.startswith(date.astimezone().strftime("%Y-%m-%d %H:%M:%S")))

    def test_build_script_names_and_checksums(self):
        # Exercise the actual publisher and release output without building a disk.
        tools = self.base / "scripts"
        tools.mkdir()
        builder = tools / "build-pi-image.sh"
        shutil.copy(Path(flash_sd.__file__).with_name(builder.name), builder)
        (self.base / "CMakeLists.txt").write_text("project(DualityRF VERSION 8.10.2 LANGUAGES CXX)\n")
        (tools / "docker").write_text(
            '#!/bin/sh\nset -eu\n'
            'if [ "$1" = build ]; then\n'
            '    while [ "$1" != --iidfile ]; do shift; done\n'
            '    echo fake > "$2"\n'
            'else\n'
            '    printf sample | xz -c\n'
            'fi\n'
        )
        (tools / "docker").chmod(0o755)
        (tools / "date").write_text('#!/bin/sh\necho "$STAMP"\n')
        (tools / "date").chmod(0o755)
        output = self.base / "output"
        env = dict(os.environ, PATH=f"{tools}:{os.environ['PATH']}", GITHUB_OUTPUT=str(output))
        for second in ("04", "05"):
            env["STAMP"] = f"2026-12-30_22-03-{second}Z"
            subprocess.run(["bash", builder], check=True, env=env, capture_output=True)
        images = flash_sd.images(self.base / "dist")
        self.assertEqual(len(images), 2)
        self.assertEqual(images[0].name, "dualityrf-pi5-arm64-v8.10.2-2026-12-30_22-03-05Z.img.xz")
        self.assertEqual(output.read_text().splitlines(),
                         [f"image={p.relative_to(self.base)}" for p in reversed(images)])
        for image in images:
            with flash_sd.open_image(image) as source:
                self.assertEqual(source.read(), b"sample")
            self.assertTrue(Path(f"{image}.sha256").read_text().endswith(f"  {image.name}\n"))

    def test_xz_writes_decompressed_bytes_and_verifies(self):
        data = image_bytes()
        path = self.base / "test.img.xz"
        path.write_bytes(lzma.compress(data))
        checksum = Path(f"{path}.sha256")
        checksum.write_text(f"{sha256(path.read_bytes()).hexdigest()}  {path.name}\n")
        with flash_sd.open_image(path) as source, tempfile.TemporaryFile() as output:
            size, digest = flash_sd.inspect_image(source, len(data))
            flash_sd.write_and_verify(output, source, size, digest)
            output.seek(0)
            self.assertEqual(output.read(), data)
        checksum.write_text("0" * 64)
        with self.assertRaisesRegex(ValueError, "checksum"), flash_sd.open_image(path):
            self.fail("Bad checksum accepted")

    def test_invalid_images_and_undersized_card(self):
        data = image_bytes()
        for bad in [data[:-1], data + b"x", bytes(len(data)), lzma.compress(data)]:
            with self.assertRaises(ValueError):
                flash_sd.inspect_image(BytesIO(bad), len(data))
        with self.assertRaisesRegex(ValueError, "too small"):
            flash_sd.inspect_image(BytesIO(data), len(data) - 1)

    def test_readback_detects_corruption(self):
        data = image_bytes()
        with tempfile.TemporaryFile() as output:

            def corrupt(*args):
                os.pwrite(output.fileno(), b"X", 0)

            with (
                patch.object(flash_sd.os, "posix_fadvise", side_effect=corrupt),
                self.assertRaisesRegex(ValueError, "Read-back"),
            ):
                flash_sd.write_and_verify(
                    output, BytesIO(data), len(data), sha256(data).hexdigest()
                )


if __name__ == "__main__":
    unittest.main()
