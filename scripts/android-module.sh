#!/usr/bin/env bash
# Package android-module/ for Magisk; bootctl comes from the Magisk APK. usage: android-module.sh Magisk.apk OUT.zip
set -euo pipefail
python3 -I - "$(realpath "$1")" "$(cd "$(dirname "$0")/../android-module" && pwd)" "$(realpath -m "$2")" <<'P'
import sys, zipfile, pathlib
apk, src, out = zipfile.ZipFile(sys.argv[1]), pathlib.Path(sys.argv[2]), sys.argv[3]
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    for f in sorted(src.iterdir()): z.write(f, f.name)
    z.writestr('bootctl', apk.read('lib/arm64-v8a/libbootctl.so'))
    z.writestr('META-INF/com/google/android/update-binary', apk.read('assets/module_installer.sh'))
    z.writestr('META-INF/com/google/android/updater-script', '#MAGISK\n')
P
