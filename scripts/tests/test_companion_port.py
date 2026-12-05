"""Host-side packaging checks. Synthetic images are test fixtures, not firmware."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import build_firmware as bf


def fixture(chip):
    b = bytearray(300)
    b[0] = 0xe9
    struct.pack_into('<H', b, 12, chip)
    struct.pack_into('<I', b, 32, 0xabcd5432)
    b[48:53] = b'0.1.0'
    return bytes(b)


class CompanionPort(unittest.TestCase):
    def test_partition_layouts(self):
        for file, limit in [('partitions.csv', 4 << 20), ('partitions_s3.csv', 16 << 20)]:
            end = 0x9000
            for name, (offset, size) in bf.partitions(file).items():
                self.assertGreaterEqual(offset, end)
                self.assertEqual(offset % (0x10000 if name in ('factory', 'companion') else 0x1000), 0)
                self.assertEqual(size % 0x1000, 0)
                end = offset + size
            self.assertLessEqual(end, limit)

    def test_package_both_targets(self):
        for chip, filename, label in [(5, 'partitions.csv', 'ESP32-C3'), (9, 'partitions_s3.csv', 'ESP32-S3-N16R8')]:
            with tempfile.TemporaryDirectory() as d:
                root = Path(d)
                for name in ('app', 'recovery'):
                    folder = root / name
                    folder.mkdir()
                    (folder / 'firmware.bin').write_bytes(fixture(chip))
                    (folder / 'bootloader.bin').write_bytes(fixture(chip))
                    (folder / 'partitions.bin').write_bytes(b'test table')
                opts = dict(recovery_environment='recovery', partition_file=filename, chip_id=chip, label=label)
                usb, app, recovery = bf.package(root, root / 'out', '0.1.0', 'app', **opts)
                raw = usb.read_bytes()
                layout = bf.partitions(filename)
                for name, img in [('factory', recovery), ('companion', app)]:
                    offset, _ = layout[name]
                    self.assertEqual(raw[offset:offset+300], img.read_bytes())
                self.assertEqual(raw[:300], fixture(chip))
                self.assertEqual(raw[0x8000:0x800a], b'test table')
                self.assertIn(label, usb.name)
                (root / 'app' / 'firmware.bin').write_bytes(fixture(9 if chip == 5 else 5))
                with self.assertRaisesRegex(ValueError, 'wrong ESP chip ID'):
                    bf.package(root, root / 'bad', '0.1.0', 'app', **opts)

    def test_wrong_version(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / 'firmware.bin'
            path.write_bytes(fixture(9))
            with self.assertRaises(ValueError):
                bf.esp_image(path, '1.0.0', 9)

if __name__ == '__main__':
    unittest.main()
