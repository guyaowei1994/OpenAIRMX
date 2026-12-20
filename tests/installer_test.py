"""Dry-run the first installation with synthetic chip reports, never a serial device."""
import contextlib
import io
from pathlib import Path
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
import install

PORT = SimpleNamespace(device="TEST0",vid=0x303a,pid=0x1001)
INFO = """Chip type: ESP32-S3 (QFN56)
Features: Embedded PSRAM 8MB (AP_3v3)
MAC: 00:00:00:00:00:01
Detected flash size: 16MB
"""


class InstallerTest(unittest.TestCase):
    def test_refuse(self):
        for ports in ([], [PORT, PORT], [SimpleNamespace(device="OTHER",vid=1,pid=2)]):
            with self.assertRaises(ValueError):
                install.choose_port(ports,None)
        for wrong in ("ESP32-S3", "8MB", "16MB", "MAC:"):
            with self.assertRaises(ValueError):
                install.check_board(INFO.replace(wrong,"?"))

    def simulate(self, blank):
        writes = []
        def run(port,*args):
            self.assertEqual(port,"TEST0")
            if args[0]=="read-flash":
                Path(args[-1]).write_bytes((b"\xff" if blank else b"\x00")*int(args[2],16))
            if args[0]=="write-flash":
                writes.append(args[1::2])
            return INFO
        with patch.object(sys,"argv",["install","--install"]), patch("serial.tools.list_ports.comports",return_value=[PORT]), \
             patch.object(install,"run_tool",side_effect=run), patch.object(install,"usb_status",return_value=install.VERSION), \
             contextlib.redirect_stdout(io.StringIO()):
            if blank:
                install.main()
                self.assertEqual(writes,[("0x0","0x8000","0xe000","0x10000")])
            else:
                with self.assertRaisesRegex(ValueError,"已有程序"):
                    install.main()
                self.assertFalse(writes)

    def test_first_install(self):
        self.simulate(True)
        self.simulate(False)


if __name__=="__main__":
    unittest.main()
