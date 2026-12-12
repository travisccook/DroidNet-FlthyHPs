# DroidNet FlthyHPs fork -- PlatformIO pre: extra script (platformio.ini: extra_scripts).
# Copyright (c) 2026 Travis Cook.  SPDX-License-Identifier: MIT
#
# Defines WDP_FW, the "fw" the board announces to the WCB (src/wdp/wdp_fork.h), as a C string:
#   `git rev-parse --short=7 HEAD`            the commit, as firmware/build-image.sh names images
#   + "-dirty"                                when `git status --porcelain` lists anything
#   "unknown"                                 when git fails (no git, not a checkout)
#   $WDP_FW_PIN, when set                     test/host/avr_identity.sh only: two trees then stamp alike,
#                                             so their images can be compared byte for byte
# env.StringifyMacro() does the quoting (PlatformIO docs, build_flags: Stringification).
import os
import subprocess

Import("env")  # noqa: F821 -- SCons builtin

PROJECT_DIR = env.subst("$PROJECT_DIR")  # noqa: F821


def git(*args):
    return subprocess.check_output(
        ["git", *args], cwd=PROJECT_DIR, stderr=subprocess.DEVNULL
    ).decode("utf-8").strip()


try:
    fw = git("rev-parse", "--short=7", "HEAD")
    if git("status", "--porcelain"):
        fw += "-dirty"
except (OSError, subprocess.CalledProcessError):
    fw = "unknown"

fw = os.environ.get("WDP_FW_PIN") or fw
env.Append(CPPDEFINES=[("WDP_FW", env.StringifyMacro(fw))])  # noqa: F821
print("WDP_FW = %s" % fw)
