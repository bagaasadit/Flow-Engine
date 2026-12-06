#!/usr/bin/env python3
"""Compile, verify, and package Flow-Engine-v2.4.1.zip for Magisk / KernelSU / BakaSU / APatch."""

import os
import shutil
import stat
import subprocess
import sys
import time
import zipfile

ROOT = "/data/data/com.termux/files/home/Flow-Engine"
OUT_ZIP = os.path.join(ROOT, "Flow-Engine-v2.4.1.zip")
DL_ZIP = "/storage/emulated/0/Download/Flow-Engine-v2.4.1.zip"

EXEC_FILES = {
    "bin/flow_engined",
    "bin/flow_ctl.sh",
    "customize.sh",
    "post-fs-data.sh",
    "service.sh",
    "action.sh",
    "uninstall.sh",
    "META-INF/com/google/android/update-binary",
}

INCLUDE_PATHS = [
    "module.prop",
    "system.prop",
    "customize.sh",
    "post-fs-data.sh",
    "service.sh",
    "action.sh",
    "uninstall.sh",
    "bin/flow_engined",
    "bin/flow_ctl.sh",
    "bin/flow_notify.dex",
    "config/default.conf",
    "config/adblock_base.hosts",
    "config/gamelist_default.txt",
    "system/product/overlay/FlowScrollLongGlide.apk",
    "system/product/overlay/FlowScrollSmooth.apk",
    "system/product/overlay/FlowScrollSilky.apk",
    "system/product/overlay/FlowScrollSnappy.apk",
    "system/product/overlay/FlowTouchResponsive.apk",
    "payloads/miatoll/powerhint.json",
    "webroot/index.html",
    "webroot/style.css",
    "webroot/i18n.js",
    "webroot/app.js",
    "webroot/icon.png",
    "app/FlowEngine.apk",
]


def main():
    os.makedirs(os.path.join(ROOT, "bin"), exist_ok=True)

    print("[1/6] Compiling native C daemon (flow_engined)...")
    clang_bin = (
        "/data/data/com.termux/files/usr/bin/clang"
        if os.path.exists("/data/data/com.termux/files/usr/bin/clang")
        else "clang"
    )
    subprocess.run(
        [
            clang_bin,
            "-O2",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-pthread",
            "-o",
            os.path.join(ROOT, "bin", "flow_engined"),
            os.path.join(ROOT, "src", "flow_engined.c"),
            "-lm",
        ],
        check=True,
    )

    print("[2/6] Compiling Java notification & metadata helpers (flow_notify.dex)...")
    tmp_j = os.path.join(ROOT, ".tmp_java_build")
    shutil.rmtree(tmp_j, ignore_errors=True)
    os.makedirs(tmp_j, exist_ok=True)
    try:
        subprocess.run(
            [
                "/data/data/com.termux/files/usr/bin/ecj",
                "-d",
                tmp_j,
                os.path.join(ROOT, "src", "FlowNotify.java"),
                os.path.join(ROOT, "src", "FlowAppMeta.java"),
            ],
            check=True,
        )
        subprocess.run(
            [
                "/data/data/com.termux/files/usr/bin/dx",
                "--dex",
                f"--output={os.path.join(ROOT, 'bin', 'flow_notify.dex')}",
                tmp_j,
            ],
            check=True,
        )
    finally:
        shutil.rmtree(tmp_j, ignore_errors=True)

    print("[3/6] Building Zero-Root Companion APK (app/FlowEngine.apk)...")
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "build_app.py")], check=True)

    print("[4/6] Verifying module files & shell scripts with sh -n...")
    for rel in INCLUDE_PATHS:
        full = os.path.join(ROOT, rel)
        if not os.path.exists(full):
            raise FileNotFoundError(f"Missing required module file: {full}")
        if rel.endswith(".sh"):
            subprocess.run(["sh", "-n", full], check=True)

    print("[5/6] Packaging Flow-Engine-v2.4.1.zip...")
    meta_dir = os.path.join(ROOT, "META-INF", "com", "google", "android")
    os.makedirs(meta_dir, exist_ok=True)
    ub_path = os.path.join(meta_dir, "update-binary")
    us_path = os.path.join(meta_dir, "updater-script")
    if not os.path.exists(ub_path) or os.path.getsize(ub_path) < 200:
        raise RuntimeError(f"Invalid Magisk module_installer.sh at {ub_path}")
    subprocess.run(["sh", "-n", ub_path], check=True)
    with open(us_path, "w") as f:
        f.write("#MAGISK\n")

    now_tuple = time.localtime()[:6]
    all_files = INCLUDE_PATHS + [
        "META-INF/com/google/android/update-binary",
        "META-INF/com/google/android/updater-script",
    ]

    with zipfile.ZipFile(OUT_ZIP, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for rel in all_files:
            full = os.path.join(ROOT, rel)
            with open(full, "rb") as f:
                data = f.read()
            zi = zipfile.ZipInfo(rel, date_time=now_tuple)
            zi.create_system = 3  # UNIX
            zi.compress_type = zipfile.ZIP_DEFLATED
            mode = 0o100755 if rel in EXEC_FILES else 0o100644
            zi.external_attr = mode << 16
            zf.writestr(zi, data)

    shutil.copy2(OUT_ZIP, DL_ZIP)
    sz = os.path.getsize(OUT_ZIP)
    print(f"[6/6] Done: {OUT_ZIP} ({sz} bytes) -> copied to {DL_ZIP}")


if __name__ == "__main__":
    main()
