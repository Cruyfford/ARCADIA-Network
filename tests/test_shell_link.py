import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]

class ShellLinkTest(unittest.TestCase):
    def test_explicit_launch(self):
        with tempfile.TemporaryDirectory() as directory:
            app = pathlib.Path(directory) / "link"
            subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            str(ROOT / "console/ps4-link/src/link.c"),
                            str(ROOT / "console/ps4-link/tests/link_test.c"),
                            "-o", str(app)], check=True)
            subprocess.run([str(app)], check=True)

    def test_native_capabilities_with_mock_sdk(self):
        with tempfile.TemporaryDirectory() as directory:
            app = pathlib.Path(directory) / "native-probe"
            link = ROOT / "console/ps4-link"
            subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-DARCADIA_PS4", "-I", str(link / "tests/mock"),
                            str(link / "src/link.c"), str(link / "src/link_ps4.c"),
                            str(link / "src/firmware_ps4.c"),
                            str(ROOT / "console/ps4-plugin/src/compat.c"),
                            str(link / "tests/native_probe_test.c"), "-o", str(app)], check=True)
            subprocess.run([str(app)], check=True)

if __name__ == "__main__":
    unittest.main()
