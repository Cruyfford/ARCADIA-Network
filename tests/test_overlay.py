import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]

class OverlayTest(unittest.TestCase):
    def test_portable_overlay(self):
        with tempfile.TemporaryDirectory() as tmp:
            executable = pathlib.Path(tmp) / "overlay-test"
            subprocess.run([
                "cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                str(ROOT / "console/ps4/src/overlay.c"),
                str(ROOT / "console/ps4/tests/overlay_test.c"),
                "-o", str(executable)
            ], check=True)
            subprocess.run([str(executable)], check=True)

if __name__ == "__main__":
    unittest.main()
