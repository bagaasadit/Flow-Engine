#!/usr/bin/env python3
"""Compile, bundle webroot assets, align, and APK-v2-sign FlowEngine.apk (com.flow.monitor.ui)."""

import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib

ROOT = "/data/data/com.termux/files/home/Flow-Engine"
APP_SRC = os.path.join(ROOT, "app_src")
WEBROOT_DIR = os.path.join(ROOT, "webroot")
KEY_DIR = os.path.join(ROOT, "tools", "keys")
OUT_APK = os.path.join(ROOT, "app", "FlowEngine.apk")
FRAMEWORK_RES = "/system/framework/framework-res.apk"

AAPT2 = "/data/data/com.termux/files/usr/bin/aapt2"
ECJ = "/data/data/com.termux/files/usr/bin/ecj"
DX = "/data/data/com.termux/files/usr/bin/dx"

sys.path.insert(0, os.path.join(ROOT, "tools"))
from build_rro import repack_aligned_zip, sign_apk_v2


def ensure_app_keys():
    os.makedirs(KEY_DIR, exist_ok=True)
    key_pem = os.path.join(KEY_DIR, "flow_app.key.pem")
    cert_der = os.path.join(KEY_DIR, "flow_app.cert.der")
    pub_der = os.path.join(KEY_DIR, "flow_app.pub.der")

    if not (os.path.exists(key_pem) and os.path.exists(cert_der) and os.path.exists(pub_der)):
        subprocess.run(["openssl", "genrsa", "-out", key_pem, "2048"], check=True)
        subprocess.run(
            [
                "openssl",
                "req",
                "-new",
                "-x509",
                "-key",
                key_pem,
                "-out",
                cert_der,
                "-outform",
                "DER",
                "-days",
                "10000",
                "-subj",
                "/CN=FlowEngineApp/O=FlowMonitorUI",
            ],
            check=True,
        )
        subprocess.run(
            ["openssl", "rsa", "-in", key_pem, "-pubout", "-outform", "DER", "-out", pub_der],
            check=True,
        )
    os.chmod(key_pem, 0o600)
    return key_pem, cert_der, pub_der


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


def _sdf_squircle(x, y, half, power=4.2):
    ax = abs(x) / half
    ay = abs(y) / half
    return (ax ** power + ay ** power) ** (1.0 / power) - 1.0


def _dist_seg(px, py, ax, ay, bx, by):
    vx, vy = bx - ax, by - ay
    wx, wy = px - ax, py - ay
    d2 = vx * vx + vy * vy
    t = 0.0 if d2 <= 0.0 else max(0.0, min(1.0, (wx * vx + wy * vy) / d2))
    dx, dy = px - (ax + t * vx), py - (ay + t * vy)
    return math.hypot(dx, dy)


def _blend(dst, src_rgb, alpha):
    if alpha <= 0.0:
        return dst
    a = min(1.0, max(0.0, alpha))
    return (
        int(dst[0] * (1.0 - a) + src_rgb[0] * a + 0.5),
        int(dst[1] * (1.0 - a) + src_rgb[1] * a + 0.5),
        int(dst[2] * (1.0 - a) + src_rgb[2] * a + 0.5),
        int(min(255, dst[3] + 255 * a * (1.0 - dst[3] / 255.0) + 0.5)),
    )


def generate_launcher_png(out_paths, size=192):
    """Render sleek anti-aliased Flow Engine squircle launcher PNG without external libs."""
    rows = bytearray()
    half = size * 0.44
    cx = (size - 1) * 0.5
    cy = (size - 1) * 0.5
    scale = size / 192.0

    for py in range(size):
        rows.append(0)  # filter type 0
        y = py - cy
        ny = y / scale
        for px in range(size):
            x = px - cx
            nx = x / scale
            d_sq = _sdf_squircle(x, y, half, 4.4)
            if d_sq > 1.5 / half:
                rows.extend((0, 0, 0, 0))
                continue

            # Squircle edge anti-aliasing
            aa_edge = min(1.0, max(0.0, 0.5 - d_sq * half * 0.65))
            u = (nx + 90.0) / 180.0
            v = (ny + 90.0) / 180.0
            bg_r = int(12 + 12 * v)
            bg_g = int(18 + 14 * u)
            bg_b = int(32 + 24 * v)
            pix = (bg_r, bg_g, bg_b, int(255 * aa_edge))

            # Glowing outer subtle ring
            ring_r = math.hypot(nx, ny)
            ring_d = abs(ring_r - 58.0)
            if ring_d < 7.0:
                ra = max(0.0, 1.0 - ring_d / 3.4) * 0.85
                t = max(0.0, min(1.0, (nx + ny + 120.0) / 240.0))
                rc = (int(56 + (99 - 56) * t), int(189 + (102 - 189) * t), int(248 + (241 - 248) * t))
                pix = _blend(pix, rc, ra * aa_edge)

            # Inner electric cyan energy core bolt (two clean joined strokes)
            d1 = _dist_seg(nx, ny, 8.0, -34.0, -18.0, 4.0)
            d2 = _dist_seg(nx, ny, -18.0, 4.0, 10.0, 4.0)
            d3 = _dist_seg(nx, ny, 10.0, 4.0, -8.0, 36.0)
            bolt_d = min(d1, d2, d3)
            if bolt_d < 10.5:
                ba = min(1.0, max(0.0, (7.6 - bolt_d) / 1.8))
                grad = max(0.0, min(1.0, (ny + 36.0) / 72.0))
                bc = (int(240 - 110 * grad), int(252 - 35 * grad), 255)
                pix = _blend(pix, bc, ba * aa_edge)

            rows.extend(pix)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(rows), 9)
    png_bytes = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")

    for p in out_paths:
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "wb") as f:
            f.write(png_bytes)


def build_apk():
    key_pem, cert_der, pub_der = ensure_app_keys()
    _, ver_name, ver_code = read_module_version()

    icon_app_path = os.path.join(APP_SRC, "res", "drawable-nodpi", "ic_launcher.png")
    icon_web_path = os.path.join(WEBROOT_DIR, "icon.png")
    if os.path.exists(icon_app_path):
        if not os.path.exists(icon_web_path):
            shutil.copy2(icon_app_path, icon_web_path)
    else:
        generate_launcher_png([icon_app_path, icon_web_path], 192)

    java_files = []
    java_root = os.path.join(APP_SRC, "java")
    for r, _, fs in os.walk(java_root):
        for fn in sorted(fs):
            if fn.endswith(".java"):
                java_files.append(os.path.join(r, fn))
    if not java_files:
        raise RuntimeError(f"No .java sources found in {java_root}")

    with tempfile.TemporaryDirectory() as td:
        res_compiled = os.path.join(td, "res.zip")
        cls_dir = os.path.join(td, "classes")
        gen_dir = os.path.join(td, "gen")
        assets_dir = os.path.join(td, "assets")
        linked_apk = os.path.join(td, "linked.apk")
        dex_path = os.path.join(td, "classes.dex")
        merged_apk = os.path.join(td, "merged.apk")
        os.makedirs(cls_dir, exist_ok=True)
        os.makedirs(gen_dir, exist_ok=True)

        # Stage only essential webroot UI assets into assets/webroot/
        assets_web = os.path.join(assets_dir, "webroot")
        os.makedirs(assets_web, exist_ok=True)
        for fn in ("index.html", "style.css", "i18n.js", "app.js", "icon.png"):
            src = os.path.join(WEBROOT_DIR, fn)
            if not os.path.exists(src):
                raise FileNotFoundError(f"Missing required webroot asset: {src}")
            shutil.copy2(src, os.path.join(assets_web, fn))

        subprocess.run(
            [AAPT2, "compile", "--dir", os.path.join(APP_SRC, "res"), "-o", res_compiled],
            check=True,
        )
        subprocess.run(
            [
                AAPT2,
                "link",
                "-o",
                linked_apk,
                "--manifest",
                os.path.join(APP_SRC, "AndroidManifest.xml"),
                "-I",
                FRAMEWORK_RES,
                "--java",
                gen_dir,
                "-A",
                assets_dir,
                "--min-sdk-version",
                "30",
                "--target-sdk-version",
                "35",
                "--version-code",
                ver_code,
                "--version-name",
                ver_name,
                res_compiled,
            ],
            check=True,
        )

        all_java = list(java_files)
        for r, _, fs in os.walk(gen_dir):
            for fn in sorted(fs):
                if fn.endswith(".java"):
                    all_java.append(os.path.join(r, fn))

        subprocess.run([ECJ, "-d", cls_dir] + all_java, check=True)
        subprocess.run([DX, "--dex", f"--output={dex_path}", cls_dir], check=True)

        with zipfile.ZipFile(linked_apk, "r") as zin, zipfile.ZipFile(merged_apk, "w") as zout:
            for item in zin.infolist():
                zout.writestr(item, zin.read(item.filename))
            zout.write(dex_path, "classes.dex")

        with open(merged_apk, "rb") as f:
            raw_zip = f.read()

    aligned = repack_aligned_zip(raw_zip)
    signed = sign_apk_v2(aligned, key_pem, cert_der, pub_der)

    os.makedirs(os.path.dirname(OUT_APK), exist_ok=True)
    with open(OUT_APK, "wb") as f:
        f.write(signed)
    os.chmod(OUT_APK, 0o644)
    print(f"Built & APK-v2-signed {OUT_APK} ({len(signed)} bytes)")


if __name__ == "__main__":
    build_apk()
