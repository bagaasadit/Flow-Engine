#!/usr/bin/env python3
"""Build and APK-v2-sign real Android RRO overlay APKs for Flow Engine."""

import hashlib
import os
import shutil
import struct
import subprocess
import tempfile
import zipfile

ROOT = "/data/data/com.termux/files/home/Flow-Engine"
FRAMEWORK_RES = "/system/framework/framework-res.apk"
KEY_DIR = os.path.join(ROOT, "tools", "keys")
OUT_DIR = os.path.join(ROOT, "system", "product", "overlay")

APK_SIG_BLOCK_MAGIC = b"APK Sig Block 42"
APK_SIG_V2_BLOCK_ID = 0x7109871A
ALGO_RSA_PKCS1_SHA256 = 0x0103
CHUNK_SIZE = 1024 * 1024  # 1 MiB

OVERLAYS = [
    {
        "apk": "FlowScrollLongGlide.apk",
        "pkg": "com.flow.engine.overlay.scroll.long_glide",
        "category": "com.flow.engine.category.scroll",
        "dimens": """<?xml version="1.0" encoding="utf-8"?>
<resources>
    <item name="config_scrollFriction" format="float" type="dimen">0.0022</item>
    <dimen name="config_viewMaxFlingVelocity">26000dp</dimen>
</resources>
""",
    },
    {
        "apk": "FlowScrollSmooth.apk",
        "pkg": "com.flow.engine.overlay.scroll.smooth",
        "category": "com.flow.engine.category.scroll",
        "dimens": """<?xml version="1.0" encoding="utf-8"?>
<resources>
    <item name="config_scrollFriction" format="float" type="dimen">0.0055</item>
    <dimen name="config_viewMaxFlingVelocity">18000dp</dimen>
</resources>
""",
    },
    {
        "apk": "FlowScrollSilky.apk",
        "pkg": "com.flow.engine.overlay.scroll.silky",
        "category": "com.flow.engine.category.scroll",
        "dimens": """<?xml version="1.0" encoding="utf-8"?>
<resources>
    <item name="config_scrollFriction" format="float" type="dimen">0.0086</item>
    <dimen name="config_viewMaxFlingVelocity">14000dp</dimen>
</resources>
""",
    },
    {
        "apk": "FlowScrollSnappy.apk",
        "pkg": "com.flow.engine.overlay.scroll.snappy",
        "category": "com.flow.engine.category.scroll",
        "dimens": """<?xml version="1.0" encoding="utf-8"?>
<resources>
    <item name="config_scrollFriction" format="float" type="dimen">0.032</item>
    <dimen name="config_viewMaxFlingVelocity">8000dp</dimen>
</resources>
""",
    },
    {
        "apk": "FlowTouchResponsive.apk",
        "pkg": "com.flow.engine.overlay.touch.responsive",
        "category": None,
        "dimens": """<?xml version="1.0" encoding="utf-8"?>
<resources>
    <dimen name="config_viewConfigurationTouchSlop">4.0dp</dimen>
</resources>
""",
    },
]


def ensure_keys():
    os.makedirs(KEY_DIR, exist_ok=True)
    key_pem = os.path.join(KEY_DIR, "flow_rro.key.pem")
    cert_der = os.path.join(KEY_DIR, "flow_rro.cert.der")
    pub_der = os.path.join(KEY_DIR, "flow_rro.pub.der")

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
                "/CN=FlowEngineOverlay/O=FlowEcosystem",
            ],
            check=True,
        )
        subprocess.run(
            ["openssl", "rsa", "-in", key_pem, "-pubout", "-outform", "DER", "-out", pub_der],
            check=True,
        )
    os.chmod(key_pem, 0o600)
    return key_pem, cert_der, pub_der


def lp(data: bytes) -> bytes:
    return struct.pack("<I", len(data)) + data


def repack_aligned_zip(src_zip: bytes) -> bytes:
    """Repack ZIP storing resources.arsc uncompressed and 4-byte aligned, no comment."""
    with tempfile.NamedTemporaryFile(suffix=".apk", delete=False) as tf:
        tf.write(src_zip)
        tmp_in = tf.name

    try:
        entries = []
        with zipfile.ZipFile(tmp_in, "r") as zin:
            for info in zin.infolist():
                entries.append((info, zin.read(info.filename)))
    finally:
        os.unlink(tmp_in)

    body = bytearray()
    cd = bytearray()

    for info, payload in entries:
        fname = info.filename.encode("utf-8")
        # Keep resources.arsc, classes.dex, and PNGs STORED & 4-byte aligned; compress text/XML with DEFLATED
        if info.filename in ("resources.arsc", "classes.dex") or info.filename.lower().endswith(".png"):
            comp_type = zipfile.ZIP_STORED
            comp_data = payload
            align = 4
        else:
            comp_type = zipfile.ZIP_DEFLATED
            import zlib
            c = zlib.compressobj(9, zlib.DEFLATED, -zlib.MAX_WBITS)
            comp_data = c.compress(payload) + c.flush()
            align = 1

        crc = zipfile.crc32(payload) & 0xFFFFFFFF
        local_offset = len(body)
        base_data_offset = local_offset + 30 + len(fname)
        pad_len = (align - (base_data_offset % align)) % align if align > 1 else 0
        extra = b"\x00" * pad_len

        d = info.date_time
        yr = max(1980, d[0])
        dos_time = (d[3] << 11) | (d[4] << 5) | (d[5] // 2)
        dos_date = ((yr - 1980) << 9) | (d[1] << 5) | d[2]

        lh = struct.pack(
            "<IHHHHHIIIHH",
            0x04034B50,
            20,  # version needed
            0x0800,  # UTF-8 flag
            comp_type,
            dos_time,
            dos_date,
            crc,
            len(comp_data),
            len(payload),
            len(fname),
            len(extra),
        )
        body.extend(lh)
        body.extend(fname)
        body.extend(extra)
        data_offset = len(body)
        if align > 1:
            assert data_offset % align == 0, f"{info.filename} not aligned: {data_offset}"
        body.extend(comp_data)

        ch = struct.pack(
            "<IHHHHHHIIIHHHHHII",
            0x02014B50,
            (3 << 8) | 20,  # UNIX | v2.0
            20,
            0x0800,
            comp_type,
            dos_time,
            dos_date,
            crc,
            len(comp_data),
            len(payload),
            len(fname),
            0,  # extra len in CD
            0,  # comment len
            0,  # disk start
            0,  # internal attrs
            (0o100644 << 16),
            local_offset,
        )
        cd.extend(ch)
        cd.extend(fname)

    cd_offset = len(body)
    cd_size = len(cd)
    n_entries = len(entries)
    eocd = struct.pack(
        "<IHHHHIIH",
        0x06054B50,
        0,
        0,
        n_entries,
        n_entries,
        cd_size,
        cd_offset,
        0,
    )
    return bytes(body) + bytes(cd) + eocd


def compute_v2_content_digest(sections) -> bytes:
    chunk_digests = bytearray()
    total_chunks = 0
    for sec in sections:
        off = 0
        n = len(sec)
        while off < n:
            chunk = sec[off : off + CHUNK_SIZE]
            h = hashlib.sha256()
            h.update(b"\xa5")
            h.update(struct.pack("<I", len(chunk)))
            h.update(chunk)
            chunk_digests.extend(h.digest())
            total_chunks += 1
            off += len(chunk)

    top = hashlib.sha256()
    top.update(b"\x5a")
    top.update(struct.pack("<I", total_chunks))
    top.update(chunk_digests)
    return top.digest()


def sign_apk_v2(zip_bytes: bytes, key_pem: str, cert_der_path: str, pub_der_path: str) -> bytes:
    eocd_offset = len(zip_bytes) - 22
    sig, _, _, _, _, cd_size, cd_offset, cmt_len = struct.unpack(
        "<IHHHHIIH", zip_bytes[eocd_offset:]
    )
    assert sig == 0x06054B50 and cmt_len == 0
    assert cd_offset + cd_size == eocd_offset

    part_entries = zip_bytes[:cd_offset]
    part_cd = zip_bytes[cd_offset:eocd_offset]
    part_eocd = zip_bytes[eocd_offset:]  # CD offset in EOCD == apkSigningBlockOffset

    content_digest = compute_v2_content_digest([part_entries, part_cd, part_eocd])

    with open(cert_der_path, "rb") as f:
        cert_der = f.read()
    with open(pub_der_path, "rb") as f:
        pub_der = f.read()

    digest_entry = lp(struct.pack("<I", ALGO_RSA_PKCS1_SHA256) + lp(content_digest))
    digests = lp(digest_entry)
    certs = lp(lp(cert_der))
    attrs = lp(b"")
    signed_data = digests + certs + attrs

    with tempfile.NamedTemporaryFile(delete=False) as tf:
        tf.write(signed_data)
        sd_path = tf.name
    try:
        sig_proc = subprocess.run(
            ["openssl", "dgst", "-sha256", "-sign", key_pem, sd_path],
            check=True,
            stdout=subprocess.PIPE,
        )
        signature = sig_proc.stdout
        with tempfile.NamedTemporaryFile(delete=False) as sf:
            sf.write(signature)
            sig_path = sf.name
        try:
            subprocess.run(
                ["openssl", "dgst", "-sha256", "-verify", pub_der_path, "-signature", sig_path, sd_path],
                check=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
            )
        finally:
            os.unlink(sig_path)
    finally:
        os.unlink(sd_path)

    signatures = lp(lp(struct.pack("<I", ALGO_RSA_PKCS1_SHA256) + lp(signature)))
    signer_body = lp(signed_data) + signatures + lp(pub_der)
    signers = lp(lp(signer_body))
    v2_block_value = signers

    v2_pair = struct.pack("<Q", 4 + len(v2_block_value)) + struct.pack("<I", APK_SIG_V2_BLOCK_ID) + v2_block_value
    # Add Verity 4096-byte padding block (0x42726577) matching Android apksigner
    # Total signing block size = 8 + len(v2_pair) + 8 + 4 + pad + 8 + 16
    base_total = 8 + len(v2_pair) + 8 + 16
    rem = base_total % 4096
    pairs = v2_pair
    if rem != 0:
        pad_pair_total = (4096 - rem)
        if pad_pair_total < 12:
            pad_pair_total += 4096
        pad_val = b"\x00" * (pad_pair_total - 12)
        pad_pair = struct.pack("<Q", 4 + len(pad_val)) + struct.pack("<I", 0x42726577) + pad_val
        pairs = v2_pair + pad_pair

    block_size_field = len(pairs) + 8 + 16
    signing_block = (
        struct.pack("<Q", block_size_field)
        + pairs
        + struct.pack("<Q", block_size_field)
        + APK_SIG_BLOCK_MAGIC
    )

    new_cd_offset = cd_offset + len(signing_block)
    new_eocd = bytearray(part_eocd)
    struct.pack_into("<I", new_eocd, 16, new_cd_offset)

    return part_entries + signing_block + part_cd + bytes(new_eocd)


def build_one(item, key_pem: str, cert_der: str, pub_der: str):
    pkg = item["pkg"]
    apk_out = os.path.join(OUT_DIR, item["apk"])
    with tempfile.TemporaryDirectory() as td:
        res_dir = os.path.join(td, "res", "values")
        os.makedirs(res_dir, exist_ok=True)
        with open(os.path.join(res_dir, "dimens.xml"), "w") as f:
            f.write(item["dimens"])

        cat = item.get("category")
        cat_attr = f'\n        android:category="{cat}"' if cat else ""
        manifest_path = os.path.join(td, "AndroidManifest.xml")
        with open(manifest_path, "w") as f:
            f.write(
                f"""<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    package="{pkg}"
    android:versionCode="100"
    android:versionName="1.0.0">
    <uses-sdk android:minSdkVersion="30" android:targetSdkVersion="35" />
    <application android:hasCode="false" />
    <overlay
        android:targetPackage="android"
        android:isStatic="false"
        android:priority="999"{cat_attr} />
</manifest>
"""
            )

        compiled_zip = os.path.join(td, "compiled.zip")
        linked_apk = os.path.join(td, "linked.apk")
        subprocess.run(
            ["aapt2", "compile", "--dir", os.path.join(td, "res"), "-o", compiled_zip],
            check=True,
        )
        subprocess.run(
            [
                "aapt2",
                "link",
                "-o",
                linked_apk,
                "--manifest",
                manifest_path,
                "-I",
                FRAMEWORK_RES,
                "--min-sdk-version",
                "30",
                "--target-sdk-version",
                "35",
                "--version-code",
                "100",
                "--version-name",
                "1.0.0",
                compiled_zip,
            ],
            check=True,
        )
        with open(linked_apk, "rb") as f:
            raw_zip = f.read()

    aligned = repack_aligned_zip(raw_zip)
    signed = sign_apk_v2(aligned, key_pem, cert_der, pub_der)
    os.makedirs(OUT_DIR, exist_ok=True)
    with open(apk_out, "wb") as f:
        f.write(signed)
    os.chmod(apk_out, 0o644)
    print(f"Built & v2-signed {item['apk']} ({len(signed)} bytes)")


def main():
    key_pem, cert_der, pub_der = ensure_keys()
    for item in OVERLAYS:
        build_one(item, key_pem, cert_der, pub_der)


if __name__ == "__main__":
    main()
