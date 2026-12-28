#!/usr/bin/env python3
"""Compile, verify, and package Flow-Engine-<version>.zip for Magisk / KernelSU / BakaSU / APatch."""

import json
import os
import shutil
import subprocess
import sys
import time
import zipfile

ROOT = "/data/data/com.termux/files/home/Flow-Engine"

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
    "webroot/index.html",
    "webroot/style.css",
    "webroot/i18n.js",
    "webroot/app.js",
    "webroot/icon.png",
    "app/Flow.apk",
]


def read_module_version():
    prop_path = os.path.join(ROOT, "module.prop")
    ver = ""
    ver_code = ""
    with open(prop_path, "r", encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if line.startswith("version="):
                ver = line.split("=", 1)[1].strip()
            elif line.startswith("versionCode="):
                ver_code = line.split("=", 1)[1].strip()
    if not ver or not ver_code.isdigit():
        raise RuntimeError(f"Invalid version/versionCode in {prop_path}: {ver!r} / {ver_code!r}")
    ver_name = ver[1:] if ver.startswith("v") else ver
    return ver, ver_name, ver_code


def verify_version_parity(ver: str, ver_name: str, ver_code: str):
    with open(os.path.join(ROOT, "update.json"), "r", encoding="utf-8") as f:
        upd = json.load(f)
    expected_url = f"https://github.com/bagaasadit/Flow-Engine/releases/download/{ver}/Flow-Engine-{ver}.zip"
    if upd.get("version") != ver or str(upd.get("versionCode")) != ver_code or upd.get("zipUrl") != expected_url:
        raise RuntimeError(f"update.json mismatch: {upd}")

    checks = [
        ("customize.sh", [f"Flow Engine {ver}"]),
        ("service.sh", [f"TARGET_VC={ver_code}"]),
        ("app_src/AndroidManifest.xml", [f'android:versionCode="{ver_code}"', f'android:versionName="{ver_name}"']),
        ("src/flow_engined.c", [f'#define FLOW_ENGINE_VERSION "{ver}"']),
        ("bin/flow_ctl.sh", [f'"version": "{ver}"']),
        ("webroot/app.js", [f'const APP_VERSION_STR = "{ver}";', f"const APP_VERSION_CODE = {ver_code};"]),
        ("webroot/index.html", [f">{ver}<"]),
    ]
    for rel, needles in checks:
        with open(os.path.join(ROOT, rel), "r", encoding="utf-8") as f:
            text = f.read()
        for needle in needles:
            if needle not in text:
                raise RuntimeError(f"Version parity check failed in {rel}: missing {needle!r}")


def lint_shell(path: str):
    subprocess.run(["sh", "-n", path], check=True)
    if os.path.exists("/system/bin/sh"):
        subprocess.run(["/system/bin/sh", "-n", path], check=True)


def main():
    ver, ver_name, ver_code = read_module_version()
    out_zip = os.path.join(ROOT, f"Flow-Engine-{ver}.zip")
    dl_zip = f"/storage/emulated/0/Download/Flow-Engine-{ver}.zip"
    verify_version_parity(ver, ver_name, ver_code)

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

    print("[2/6] Compiling Java helpers (flow_notify.dex: FlowNotify, FlowAppMeta, FlowOverlay)...")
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
                os.path.join(ROOT, "src", "FlowOverlay.java"),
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

    print("[3/6] Building Zero-Root Companion APK (app/Flow.apk)...")
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "build_app.py")], check=True)

    print("[4/6] Verifying module files & shell scripts with sh -n...")
    for rel in INCLUDE_PATHS:
        if rel.startswith("system/") or rel.startswith("product/"):
            raise RuntimeError(f"Banking-safety guard: forbidden /system or /product entry in module ZIP: {rel}")
        full = os.path.join(ROOT, rel)
        if not os.path.exists(full):
            raise FileNotFoundError(f"Missing required module file: {full}")
        if rel.endswith(".sh"):
            lint_shell(full)

    print(f"[5/6] Packaging Flow-Engine-{ver}.zip...")
    meta_dir = os.path.join(ROOT, "META-INF", "com", "google", "android")
    os.makedirs(meta_dir, exist_ok=True)
    ub_path = os.path.join(meta_dir, "update-binary")
    us_path = os.path.join(meta_dir, "updater-script")
    if not os.path.exists(ub_path) or os.path.getsize(ub_path) < 200:
        raise RuntimeError(f"Invalid Magisk module_installer.sh at {ub_path}")
    lint_shell(ub_path)
    with open(us_path, "w") as f:
        f.write("#MAGISK\n")

    now_tuple = time.localtime()[:6]
    all_files = INCLUDE_PATHS + [
        "META-INF/com/google/android/update-binary",
        "META-INF/com/google/android/updater-script",
    ]

    with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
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

    copied_msg = ""
    try:
        shutil.copy2(out_zip, dl_zip)
        copied_msg = f" -> copied to {dl_zip}"
    except OSError as exc:
        copied_msg = f" (skipped Download copy: {exc})"
    sz = os.path.getsize(out_zip)
    print(f"[6/6] Done: {out_zip} ({sz} bytes){copied_msg}")


if __name__ == "__main__":
    main()
