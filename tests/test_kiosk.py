"""Exercise the Pi launcher with fake DRM connectors and framebuffer files."""

import json
from pathlib import Path
import subprocess
import tempfile
import unittest


FILES = Path(__file__).resolve().parents[1] / "image" / "files"


class KioskTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.kiosk = (FILES / "dualityrf-kiosk").read_text()
        self.kiosk = self.kiosk.replace("/sys/", "./sys/").replace("/dev/", "./dev/")
        self.kiosk = self.kiosk.replace("/usr/local/bin/duality_rf", "./app")
        stub = self.root / "app"
        stub.write_text('#!/bin/sh\n[ "$1" = --kiosk ] || exit 2\nenv\n')
        stub.chmod(0o755)
        self.env = {"XDG_RUNTIME_DIR": str(self.root), "PATH": "/usr/bin:/bin"}

    def put(self, path, value=""):
        dest = self.root / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(value + "\n")

    def launch(self, success=True):
        result = subprocess.run(
            ["/bin/sh", "-ec", self.kiosk],
            cwd=self.root, env=self.env, capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0 if success else 1, result.stderr)
        return dict(line.split("=", 1) for line in result.stdout.splitlines())

    def test_portrait_mapping(self):
        self.put("sys/class/drm/card1-DSI-1/status", "connected")
        self.put("sys/class/drm/card1-DSI-1/modes", "800x480")
        self.put("dev/dri/card1")
        for angle in (-90, 90):
            if angle == 90:
                self.env["DUALITYRF_DSI_ROTATION"] = "90"
            env = self.launch()
            self.assertEqual(env["DUALITYRF_DISPLAY"], "dsi")
            self.assertEqual(env["QT_QPA_PLATFORM"], "eglfs")
            kms = json.loads(Path(env["QT_QPA_EGLFS_KMS_CONFIG"]).read_text())
            self.assertEqual(kms["device"], "./dev/dri/card1")
            self.assertEqual(int(env["QT_QPA_EGLFS_ROTATION"]), angle)
            a, b, c, d, e, f = map(float, env["QT_QPA_LIBINPUT_TOUCH_MATRIX"].split())
            for x, y in ((0, 0), (1, 0), (0, 1), (1, 1), (0.32, 0.75)):
                # Project a Qt position to the native landscape surface and tap it.
                u, v = (1 - y, x) if angle == -90 else (y, 1 - x)
                self.assertAlmostEqual(a * u + b * v + c, x)
                self.assertAlmostEqual(d * u + e * v + f, y)
        self.env["DUALITYRF_DSI_ROTATION"] = "180"
        self.launch(success=False)

    def test_ignore_unusable_displays(self):
        for connector, state, mode in (
            ("card0-HDMI-A-1", "connected", "800x480"),
            ("card1-DSI-1", "disconnected", "800x480"),
            ("card2-DSI-1", "connected", "1024x600"),
            ("card3-DSI-1", "connected", "800x480"),
        ):
            self.put(f"sys/class/drm/{connector}/status", state)
            self.put(f"sys/class/drm/{connector}/modes", mode)
            if not connector.startswith("card3"):
                self.put("dev/dri/" + connector.split("-")[0])
        self.launch(success=False)

    def test_spi_calibration(self):
        self.put("sys/class/graphics/fb0/virtual_size", "800,480")
        self.put("dev/fb0")
        self.put("sys/class/graphics/fb2/virtual_size", "320,480")
        self.put("dev/fb2")
        env = self.launch()
        self.assertEqual(env["DUALITYRF_DISPLAY"], "spi")
        self.assertEqual(env["QT_QPA_PLATFORM"], "linuxfb:fb=./dev/fb2")
        self.assertEqual(env["QT_QPA_LIBINPUT_TOUCH_MATRIX"], "-1.127 0 1.083 0 -1.1291 1.0812")
        self.assertNotIn("QT_QPA_EGLFS_ROTATION", env)
