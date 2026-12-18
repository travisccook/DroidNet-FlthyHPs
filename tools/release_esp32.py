#!/usr/bin/env python3
"""Package the ESP32 (QT Py ESP32-S3 #5700) build for a mesh OTA update through the SignalBooster.

Run after `pio run -e FlthyHPs-qtpys3` (or `--env FlthyHPs-qtpys3-rollbacktest` for the bench rollback
image). Writes release/esp32/<image>.bin and release/esp32/manifest.json (size, SHA-256, chip family, version) for the Booster's
"Update a mesh node" feature to check before it sends anything.

The .bin has this droid's mesh password compiled in (include/mesh_config.h). release/esp32/ is
gitignored: never commit or share it.
Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys

DEFAULT_ENV = "FlthyHPs-qtpys3"
OTA_ENVS = ("FlthyHPs-qtpys3", "FlthyHPs-qtpys3-rollbacktest")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


FW_FIELD_MAX = 27   # WCB_Client's WDP fw field: char fw[28]


def read_fw_base(mesh_intake_text):
    m = re.search(r'#define\s+MESH_FW_BASE\s+"([^"]+)"', mesh_intake_text)
    if not m:
        raise ValueError("MESH_FW_BASE not found in src/mesh/mesh_intake.h")
    return m.group(1)


def full_version(base, commit):
    """What the board announces: MESH_FW_BASE "-" WDP_FW (src/mesh/mesh_intake.h)."""
    version = f"{base}-{commit}"
    if len(version) > FW_FIELD_MAX:
        raise ValueError(f"version {version} is {len(version)} characters; the mesh keeps "
                         f"{FW_FIELD_MAX}. Shorten MESH_FW_BASE.")
    return version


IMAGE_MARKER = "DROIDNET-IMAGE:FlthyHPs:qtpys3"   # IMAGE_MARKER in src/ota/ota_core.h


def check_marker_in_image(image):
    """The board refuses an image without its marker at END; refuse it here, before sending."""
    if IMAGE_MARKER.encode() not in image:
        raise ValueError(f"the image does not contain {IMAGE_MARKER}: it is not a FlthyHPs ESP32 "
                         "build (or predates the marker). Rebuild it, then run this again.")


def check_version_in_image(image, version):
    """The image must carry the version the manifest will claim (it announces it on the mesh)."""
    if version.encode() not in image:
        raise ValueError(f"the image does not contain version {version}: it is a stale build. "
                         "Rebuild it, then run this again.")


def newer_sources(bin_mtime, source_mtimes):
    """Source files changed after the image was built."""
    return sorted(p for p, m in source_mtimes.items() if m > bin_mtime)


def _source_mtimes():
    out = {}
    for top in ("src", "include", "lib"):
        for dirpath, _, files in os.walk(os.path.join(ROOT, top)):
            for fn in files:
                p = os.path.join(dirpath, fn)
                out[os.path.relpath(p, ROOT)] = os.path.getmtime(p)
    out["platformio.ini"] = os.path.getmtime(os.path.join(ROOT, "platformio.ini"))
    return out


def build_bin_path(env):
    if env not in OTA_ENVS:
        raise ValueError(f"{env} is not an OTA env (one of: {', '.join(OTA_ENVS)})")
    return os.path.join(ROOT, ".pio", "build", env, "firmware.bin")


def bin_name(env):
    return "flthyhps-qtpys3" + env[len(DEFAULT_ENV):].lower() + ".bin"


def build_manifest(bin_bytes, version, commit, env=DEFAULT_ENV):
    if not bin_bytes:
        raise ValueError("firmware image is empty")
    if env != DEFAULT_ENV:
        version += env[len(DEFAULT_ENV):].lower()      # e.g. 1.1.0-esp32-rollbacktest: never mistaken for a release
    return {
        "node": "FlthyHPs",
        "version": version,
        "built_from_commit": commit,
        "env": env,
        "board": "adafruit_qtpy_esp32s3_n4r2",
        "chip_family": 1,
        "image_marker": IMAGE_MARKER,
        "tested_on_hardware": False,
        "ota_requires": "a WCB switched on and in range (the new image must hear the mesh within "
                        "30 s of booting and hear it after 2 minutes, or it rolls back)",
        "ota": {
            "method": "wcb-relay",
            "packet_types": {"begin": 20, "data": 21, "ack": 22, "end": 23, "abort": 24},
            "data_payload": 192,
        },
        "files": {
            "ota": {
                "file": bin_name(env),
                "size": len(bin_bytes),
                "sha256": hashlib.sha256(bin_bytes).hexdigest(),
            }
        },
    }


def _git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True,
                          check=True).stdout.strip()


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--env", default=DEFAULT_ENV, choices=OTA_ENVS,
                    help="PlatformIO env whose image to package (default %(default)s)")
    env = ap.parse_args().env
    src = build_bin_path(env)
    if not os.path.isfile(src):
        sys.exit(f"no build at {src}: run `pio run -e {env}` first")
    with open(src, "rb") as f:
        image = f.read()
    with open(os.path.join(ROOT, "src", "mesh", "mesh_intake.h")) as f:
        base = read_fw_base(f.read())
    commit = _git("rev-parse", "--short=7", "HEAD")   # as scripts/wdp_fw.py stamps the build
    if _git("status", "--porcelain"):
        commit += "-dirty"
    try:
        version = full_version(base, commit)
        check_version_in_image(image, version)
        check_marker_in_image(image)
    except ValueError as e:
        sys.exit(str(e))
    newer = newer_sources(os.path.getmtime(src), _source_mtimes())
    if newer:
        print(f"WARNING: {len(newer)} source file(s) changed after this image was built "
              f"(e.g. {newer[0]}). Rebuild with `pio run -e {env}` unless that is intended.")
    out = os.path.join(ROOT, "release", "esp32")
    os.makedirs(out, exist_ok=True)
    bin_path = os.path.join(out, bin_name(env))
    with open(bin_path, "wb") as f:
        f.write(image)
    man_path = os.path.join(out, "manifest.json")
    with open(man_path, "w") as f:
        json.dump(build_manifest(image, version, commit, env), f, indent=2)
        f.write("\n")
    print(bin_path)
    print(man_path)
    print("WARNING: the .bin holds this droid's mesh password. Never commit or share it.")


if __name__ == "__main__":
    main()
