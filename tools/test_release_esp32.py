"""Tests for tools/release_esp32.py (run from test/host/run.sh stage 3)."""
import hashlib
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import release_esp32  # noqa: E402


class ReleaseManifestTest(unittest.TestCase):
    def test_manifest_size_and_sha(self):
        m = release_esp32.build_manifest(b"abc", "1.1.0-esp32", "abc1234")
        ota = m["files"]["ota"]
        self.assertEqual(ota["size"], 3)
        self.assertEqual(ota["sha256"], hashlib.sha256(b"abc").hexdigest())
        self.assertEqual(ota["file"], "flthyhps-qtpys3.bin")

    def test_manifest_fixed_fields(self):
        m = release_esp32.build_manifest(b"x", "1.1.0-esp32", "abc1234")
        self.assertEqual(m["node"], "FlthyHPs")
        self.assertEqual(m["version"], "1.1.0-esp32")
        self.assertEqual(m["built_from_commit"], "abc1234")
        self.assertEqual(m["board"], "adafruit_qtpy_esp32s3_n4r2")
        self.assertEqual(m["chip_family"], 1)
        self.assertEqual(m["ota"]["method"], "wcb-relay")
        self.assertEqual(m["ota"]["packet_types"],
                         {"begin": 20, "data": 21, "ack": 22, "end": 23, "abort": 24})
        self.assertEqual(m["ota"]["data_payload"], 192)
        self.assertIs(m["tested_on_hardware"], False)
        self.assertIn("30 s", m["ota_requires"])

    def test_read_fw_base(self):
        self.assertEqual(
            release_esp32.read_fw_base('#define MESH_FW_BASE "1.1.0-esp32"\n'), "1.1.0-esp32")
        with self.assertRaises(ValueError):
            release_esp32.read_fw_base("// nothing here\n")

    def test_full_version_carries_the_commit(self):
        # The board announces MESH_FW_BASE "-" WDP_FW (scripts/wdp_fw.py), so two builds
        # never share a version and a version check after an update means something.
        self.assertEqual(release_esp32.full_version("1.1.0-esp32", "c1d025e"), "1.1.0-esp32-c1d025e")
        self.assertEqual(release_esp32.full_version("1.1.0-esp32", "c1d025e-dirty"),
                         "1.1.0-esp32-c1d025e-dirty")

    def test_full_version_fits_the_wdp_fw_field(self):
        with self.assertRaises(ValueError):                 # WCB_Client keeps 27 characters
            release_esp32.full_version("1.1.0-esp32-long-base", "c1d025e-dirty")

    def test_source_defines_the_version_from_the_stamp(self):
        with open(os.path.join(release_esp32.ROOT, "src", "mesh", "mesh_intake.h")) as f:
            text = f.read()
        self.assertIn('#define MESH_FW_VERSION MESH_FW_BASE "-" WDP_FW', text)
        release_esp32.read_fw_base(text)

    def test_refuses_empty_bin(self):
        with self.assertRaises(ValueError):
            release_esp32.build_manifest(b"", "1.1.0-esp32", "abc1234")


    def test_env_in_manifest_and_rollbacktest_marked(self):
        m = release_esp32.build_manifest(b"x", "1.1.0-esp32", "abc1234")
        self.assertEqual(m["env"], "FlthyHPs-qtpys3")
        r = release_esp32.build_manifest(b"x", "1.1.0-esp32", "abc1234",
                                         env="FlthyHPs-qtpys3-rollbacktest")
        self.assertEqual(r["env"], "FlthyHPs-qtpys3-rollbacktest")
        self.assertEqual(r["version"], "1.1.0-esp32-rollbacktest")
        self.assertEqual(r["files"]["ota"]["file"], "flthyhps-qtpys3-rollbacktest.bin")

    def test_build_path_follows_env(self):
        self.assertTrue(release_esp32.build_bin_path("FlthyHPs-qtpys3-rollbacktest").endswith(
            ".pio/build/FlthyHPs-qtpys3-rollbacktest/firmware.bin"))
        with self.assertRaises(ValueError):
            release_esp32.build_bin_path("FlthyHPs")   # the AVR env has no OTA image


    def test_version_must_be_in_image(self):
        release_esp32.check_version_in_image(b"..FlthyHPs\x001.1.0-esp32\x00..", "1.1.0-esp32")
        with self.assertRaises(ValueError):
            release_esp32.check_version_in_image(b"..1.0.0-esp32..", "1.1.0-esp32")

    def test_marker_in_manifest_matches_the_firmware(self):
        m = release_esp32.build_manifest(b"x", "1.1.0-esp32", "abc1234")
        self.assertEqual(m["image_marker"], "DROIDNET-IMAGE:FlthyHPs:qtpys3")
        with open(os.path.join(release_esp32.ROOT, "src", "ota", "ota_core.h")) as f:
            self.assertIn('IMAGE_MARKER[] = "%s"' % m["image_marker"], f.read())

    def test_marker_must_be_in_image(self):
        release_esp32.check_marker_in_image(b"..DROIDNET-IMAGE:FlthyHPs:qtpys3\x00..")
        with self.assertRaises(ValueError):
            release_esp32.check_marker_in_image(b"..DROIDNET-IMAGE:PSI:qtpys3..")

    def test_stale_build_detected(self):
        self.assertEqual(release_esp32.newer_sources(100.0, {"a.cpp": 90.0, "b.h": 99.9}), [])
        self.assertEqual(release_esp32.newer_sources(100.0, {"a.cpp": 90.0, "b.h": 101.0}), ["b.h"])


if __name__ == "__main__":
    unittest.main()
