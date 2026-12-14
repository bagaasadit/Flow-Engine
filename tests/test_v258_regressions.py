#!/usr/bin/env python3
"""Regression tests for Flow Engine v2.5.8 (dynamic charge HWM & cpufreq unlock/revert)."""

import json
import os
import re
import shutil
import stat
import subprocess
import tempfile
from pathlib import Path

ROOT = Path("/data/data/com.termux/files/home/Flow-Engine")
FLOW_CTL = ROOT / "bin" / "flow_ctl.sh"
FLOW_ENGINED_C = ROOT / "src" / "flow_engined.c"
WEBROOT_APP_JS = ROOT / "webroot" / "app.js"
WEBROOT_I18N_JS = ROOT / "webroot" / "i18n.js"


def extract_sh_fn(text: str, fn_name: str) -> str:
    m = re.search(rf"^{re.escape(fn_name)}\(\)\s*\{{.*?\n\}}", text, flags=re.MULTILINE | re.DOTALL)
    if not m:
        raise AssertionError(f"Missing shell function {fn_name} in {FLOW_CTL}")
    return m.group(0)


def extract_c_fn(text: str, signature_prefix: str) -> str:
    m = re.search(rf"^{re.escape(signature_prefix)}[^\n]*\{{.*?\n\}}", text, flags=re.MULTILINE | re.DOTALL)
    if not m:
        raise AssertionError(f"Missing C function starting with {signature_prefix!r} in {FLOW_ENGINED_C}")
    return m.group(0)


def test_c_charge_hwm_and_unclamped_qcom_restrict() -> None:
    c_src = FLOW_ENGINED_C.read_text(encoding="utf-8")

    m_min = re.search(r"^#define\s+STOCK_CHG_MIN_UA\s+\S+", c_src, flags=re.MULTILINE)
    m_max = re.search(r"^#define\s+STOCK_CHG_MAX_UA\s+\S+", c_src, flags=re.MULTILINE)
    assert m_min and m_max, "Missing STOCK_CHG_MIN_UA / STOCK_CHG_MAX_UA defines"

    fn_hwm = extract_c_fn(c_src, "static long compute_stock_charge_hwm_ua(")
    fn_snap = extract_c_fn(c_src, "static int snapshot_stock_charge_cur(")
    assert "O_EXCL" not in fn_snap, "snapshot_stock_charge_cur must not freeze via O_EXCL"
    assert "rename(" in fn_snap, "snapshot_stock_charge_cur must atomically rename STOCK_CHG_CUR_PATH"

    m_qcom = re.search(
        r"if\s*\(\s*hw\.cur_limit_mode\s*==\s*1\s*\)\s*\{(?P<body>.*?)\}\s*else\s*\{",
        c_src,
        flags=re.DOTALL,
    )
    assert m_qcom, "Missing hw.cur_limit_mode == 1 clamping branch in flow_engined.c"
    assert "stock_charge_max_ua" not in m_qcom.group("body"), (
        "qcom_restrict daemon clamp must not cap restrict_cur down to stock_charge_max_ua"
    )

    driver_c = f"""
#include <assert.h>
#include <stdio.h>

{m_min.group(0)}
{m_max.group(0)}

{fn_hwm}

int main(void) {{
    /* Warm boot 2.6A followed by cooled 5.9A live reading rises to 5.9A */
    assert(compute_stock_charge_hwm_ua(2600000L, 2600000L, 5900000L) == 5900000L);

    /* Subsequent thermal/step-charge drop to 2.6A never lowers HWM */
    assert(compute_stock_charge_hwm_ua(5900000L, 5900000L, 2600000L) == 5900000L);

    /* Out-of-range values (<500mA or >20A) are ignored */
    assert(compute_stock_charge_hwm_ua(0L, -1L, 100000L) == 0L);
    assert(compute_stock_charge_hwm_ua(4900000L, 99999999L, 2600000L) == 4900000L);
    assert(compute_stock_charge_hwm_ua(0L, 500000L, 20000000L) == 20000000L);

    printf("C_CHARGE_HWM_OK\\n");
    return 0;
}}
"""
    clang_bin = "/data/data/com.termux/files/usr/bin/clang"
    if not os.path.exists(clang_bin):
        clang_bin = shutil.which("clang") or "clang"
    with tempfile.TemporaryDirectory(prefix="fe_v258_c_") as tmpdir:
        src_p = Path(tmpdir) / "test_hwm.c"
        bin_p = Path(tmpdir) / "test_hwm"
        src_p.write_text(driver_c, encoding="utf-8")
        subprocess.run(
            [clang_bin, "-O2", "-Wall", "-Wextra", "-Werror", str(src_p), "-o", str(bin_p)],
            check=True,
        )
        out = subprocess.run([str(bin_p)], capture_output=True, text=True, check=True)
        assert "C_CHARGE_HWM_OK" in out.stdout
    print("PASS: test_c_charge_hwm_and_unclamped_qcom_restrict")


def test_sh_charge_hwm_and_apply_rom_key() -> None:
    sh_src = FLOW_CTL.read_text(encoding="utf-8")
    fns = [
        extract_sh_fn(sh_src, fn)
        for fn in (
            "read_str",
            "read_num",
            "is_sysfs_writable",
            "_sanitize_stock_ua",
            "snapshot_stock_charge_cur",
            "get_stock_charge_cur",
            "restore_stock_charge_cur",
        )
    ]

    m_case = re.search(
        r"^\s+charge_current_limit_ma\)\n(?P<body>.*?)^\s+;;",
        sh_src,
        flags=re.MULTILINE | re.DOTALL,
    )
    assert m_case, "Missing charge_current_limit_ma) case in apply_rom_key"

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v258_chg_") as tmpdir:
        tmp = Path(tmpdir)
        psy_dir = tmp / "psy"
        (psy_dir / "battery").mkdir(parents=True)
        (psy_dir / "main").mkdir(parents=True)
        bat_fcc = psy_dir / "battery" / "constant_charge_current_max"
        main_fcc = psy_dir / "main" / "constant_charge_current_max"
        restrict_cur = tmp / "restrict_cur"
        restrict_chg = tmp / "restrict_chg"
        sysfs_fcc = tmp / "sysfs_fcc"
        stock_file = tmp / "stock_chg_ua"

        snap_mocked = fns[4].replace("/sys/class/power_supply", str(psy_dir))
        fns[4] = snap_mocked

        bat_fcc.write_text("4900000\n", encoding="utf-8")
        main_fcc.write_text("5900000\n", encoding="utf-8")
        stock_file.write_text("2600000\n", encoding="utf-8")
        restrict_cur.write_text("0\n", encoding="utf-8")
        restrict_chg.write_text("0\n", encoding="utf-8")
        sysfs_fcc.write_text("2600000\n", encoding="utf-8")
        os.chmod(restrict_cur, 0o644)
        os.chmod(restrict_chg, 0o644)
        os.chmod(sysfs_fcc, 0o644)

        apply_fn = f"""
apply_charge_limit() {{
    v="$1"
{m_case.group("body")}
}}
"""
        script = f"""#!/bin/sh
export PATH="/system/bin:/data/data/com.termux/files/usr/bin:$PATH"
STOCK_CHG_CUR="{stock_file}"
CUR_LIMIT_SUPPORTED=1
STOCK_CHARGE_MAX_UA=0
CUR_LIMIT_MODE="qcom_restrict"
CUR_MAX_PATH="{restrict_cur}"
CUR_EN_PATH="{restrict_chg}"

{chr(10).join(fns)}

{apply_fn}

# 1. Warm cached 2.6A rises to 5.9A when cooled sysfs node reads 5.9A
snapshot_stock_charge_cur
printf 'AFTER_UP=%s\\n' "$(get_stock_charge_cur)"

# 2. Subsequent drop to 3.0A does not lower HWM
printf '3000000\\n' > "{bat_fcc}"
printf '3000000\\n' > "{main_fcc}"
snapshot_stock_charge_cur
printf 'AFTER_DROP=%s\\n' "$(get_stock_charge_cur)"

# 3. qcom_restrict allows 4.5A even if cached stock is 2.6A
printf '2600000\\n' > "{stock_file}"
printf '2600000\\n' > "{bat_fcc}"
printf '2600000\\n' > "{main_fcc}"
STOCK_CHARGE_MAX_UA=0
apply_charge_limit 4500
printf 'QCOM_CUR=%s\\n' "$(cat "{restrict_cur}")"
printf 'QCOM_EN=%s\\n' "$(cat "{restrict_chg}")"

# 4. sysfs_fcc clamps 4.5A down to 2.6A stock ceiling
CUR_LIMIT_MODE="sysfs_fcc"
CUR_MAX_PATH="{sysfs_fcc}"
CUR_EN_PATH=""
printf '2600000\\n' > "{stock_file}"
printf '2600000\\n' > "{sysfs_fcc}"
apply_charge_limit 4500
printf 'SYSFS_CUR=%s\\n' "$(cat "{sysfs_fcc}")"
"""
        res = subprocess.run([sh_bin, "-c", script], capture_output=True, text=True, check=True)
        kv = dict(ln.split("=", 1) for ln in res.stdout.splitlines() if "=" in ln)
        assert kv.get("AFTER_UP") == "5900000", f"Expected HWM upgrade to 5900000, got {kv}"
        assert kv.get("AFTER_DROP") == "5900000", f"Expected HWM to remain 5900000, got {kv}"
        assert kv.get("QCOM_CUR") == "4500000", f"Expected unclamped qcom_restrict 4500000, got {kv}"
        assert kv.get("QCOM_EN") == "1", f"Expected restrict_chg=1, got {kv}"
        assert kv.get("SYSFS_CUR") == "2600000", f"Expected sysfs_fcc safety clamp to 2600000, got {kv}"
    print("PASS: test_sh_charge_hwm_and_apply_rom_key (4/4 scenarios)")


def test_sh_cpufreq_unlock_and_error_contract() -> None:
    sh_src = FLOW_CTL.read_text(encoding="utf-8")
    fns = [
        extract_sh_fn(sh_src, fn)
        for fn in (
            "json_esc",
            "read_str",
            "read_num",
            "has_word_in_file",
            "is_sysfs_writable",
            "write_sysfs_unlock",
            "write_kernel_target",
            "read_kernel_target_live",
            "cmd_set_kernel",
        )
    ]

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v258_cpu_") as tmpdir:
        tmp = Path(tmpdir)
        little = tmp / "policy0"
        big = tmp / "policy6"
        little.mkdir()
        big.mkdir()
        conf = tmp / "config.conf"
        stock_tun = tmp / "stock_tuning.conf"
        conf.write_text("kernel_profile=flow_default\n", encoding="utf-8")
        stock_tun.write_text("", encoding="utf-8")

        (big / "scaling_available_governors").write_text("userspace powersave performance schedutil\n", encoding="utf-8")
        big_gov = big / "scaling_governor"
        big_gov.write_text("performance\n", encoding="utf-8")
        os.chmod(big_gov, 0o444)

        (little / "scaling_available_governors").write_text("performance schedutil\n", encoding="utf-8")
        # Make scaling_governor a directory so printf redirection fails cleanly -> return 2
        (little / "scaling_governor").mkdir()

        script = f"""#!/bin/sh
export PATH="/system/bin:/data/data/com.termux/files/usr/bin:$PATH"
CPU_LITTLE_DIR="{little}"
CPU_BIG_DIR="{big}"
GPU_AVAILABLE=0
GPU_AVAIL_GOVS_PATH=""
GPU_AVAIL_FREQS_PATH=""
GPU_GOV_PATH=""
GPU_MIN_PATH=""
GPU_MAX_PATH=""
HAS_KGSL_KNOBS=0
KGSL_DIR=""
IO_SCHED_PATH=""
STOCK_TUNING="{stock_tun}"
CONF="{conf}"

get_conf() {{
    awk -F= -v k="$1" '$1==k {{v=substr($0, length(k)+2)}} END {{if (v!="") print v; else print "'"$2"'"}}' "$CONF" 2>/dev/null
}}

put_conf() {{
    printf '%s=%s\\n' "$1" "$2" >> "$CONF"
}}

{chr(10).join(fns)}

# 1. 0444-locked governor must unlock to 0644 and switch to schedutil
out1="$(cmd_set_kernel cpu_big_gov schedutil)"
rc1=$?
printf 'RC1=%d OUT1=%s GOV1=%s\\n' "$rc1" "$out1" "$(cat "{big_gov}")"

# 2. Invalid governor returns exit 1 and invalid_kernel_value + live readback
out2="$(cmd_set_kernel cpu_big_gov fakegov)"
rc2=$?
printf 'RC2=%d OUT2=%s\\n' "$rc2" "$out2"

# 3. Unwritable node returns rc=2 from write_kernel_target and kernel_write_denied from cmd_set_kernel
write_kernel_target cpu_little_gov schedutil
rc3_w=$?
out3="$(cmd_set_kernel cpu_little_gov schedutil)"
rc3_c=$?
printf 'RC3_W=%d RC3_C=%d OUT3=%s\\n' "$rc3_w" "$rc3_c" "$out3"
"""
        res = subprocess.run([sh_bin, "-c", script], capture_output=True, text=True, check=True)
        lines = res.stdout.splitlines()

        m1 = re.match(r"RC1=(\d+) OUT1=(\{.*\}) GOV1=(\S+)", lines[0])
        assert m1, f"Unexpected line 1: {lines[0]!r}"
        assert m1.group(1) == "0"
        assert json.loads(m1.group(2)) == {"ok": True, "target": "cpu_big_gov", "value": "schedutil"}
        assert m1.group(3) == "schedutil"
        mode = stat.S_IMODE(big_gov.stat().st_mode)
        assert mode & stat.S_IWUSR, f"Expected write permission unlocked, got {oct(mode)}"

        m2 = re.match(r"RC2=(\d+) OUT2=(\{.*\})", lines[1])
        assert m2, f"Unexpected line 2: {lines[1]!r}"
        assert m2.group(1) == "1"
        assert json.loads(m2.group(2)) == {
            "ok": False,
            "err": "invalid_kernel_value",
            "target": "cpu_big_gov",
            "live": "schedutil",
        }

        m3 = re.match(r"RC3_W=(\d+) RC3_C=(\d+) OUT3=(\{.*\})", lines[2])
        assert m3, f"Unexpected line 3: {lines[2]!r}"
        assert m3.group(1) == "2"
        assert m3.group(2) == "1"
        assert json.loads(m3.group(3)) == {
            "ok": False,
            "err": "kernel_write_denied",
            "target": "cpu_little_gov",
            "live": "",
        }
    print("PASS: test_sh_cpufreq_unlock_and_error_contract (3/3 scenarios)")


def test_webui_and_i18n_invariants() -> None:
    app_js = WEBROOT_APP_JS.read_text(encoding="utf-8")
    i18n_js = WEBROOT_I18N_JS.read_text(encoding="utf-8")

    assert "cma > stockMaxMa" not in app_js, "Charge presets must not be hidden via cma > stockMaxMa"
    assert "sel.dataset.lastVal" in app_js, "fillSelect / kernel select handler must track sel.dataset.lastVal"
    assert "r.live" in app_js and "prevVal" in app_js, "Kernel select handler must revert using r.live / prevVal"
    assert '"kernel_write_denied"' in app_js and '"invalid_kernel_value"' in app_js

    assert len(re.findall(r'"kern\.err_denied"\s*:', i18n_js)) == 2, "Expected EN + ID kern.err_denied"
    assert len(re.findall(r'"kern\.err_invalid"\s*:', i18n_js)) == 2, "Expected EN + ID kern.err_invalid"
    print("PASS: test_webui_and_i18n_invariants")


def main() -> int:
    test_c_charge_hwm_and_unclamped_qcom_restrict()
    test_sh_charge_hwm_and_apply_rom_key()
    test_sh_cpufreq_unlock_and_error_contract()
    test_webui_and_i18n_invariants()
    print("ALL_V258_REGRESSION_TESTS_PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
