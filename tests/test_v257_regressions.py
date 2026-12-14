#!/usr/bin/env python3
"""Regression tests for Flow Engine v2.5.7 (E6 autostart import guard & E1 ETA smoother)."""

import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path("/data/data/com.termux/files/home/Flow-Engine")
FLOW_CTL = ROOT / "bin" / "flow_ctl.sh"
FLOW_ENGINED_C = ROOT / "src" / "flow_engined.c"


def extract_sh_fn(text: str, fn_name: str) -> str:
    m = re.search(rf"^{re.escape(fn_name)}\(\)\s*\{{.*?\n\}}", text, flags=re.MULTILINE | re.DOTALL)
    if not m:
        raise AssertionError(f"Missing shell function {fn_name} in {FLOW_CTL}")
    return m.group(0)


def extract_autostart_case(text: str) -> str:
    m = re.search(
        r"^\s+A:\*\).*?^\s+;;",
        text,
        flags=re.MULTILINE | re.DOTALL,
    )
    if not m:
        raise AssertionError(f"Missing A:*) case block in {FLOW_CTL}")
    return m.group(0)


def test_e6_import_autostart_guard() -> None:
    src = FLOW_CTL.read_text(encoding="utf-8")
    fn_hib = extract_sh_fn(src, "is_hib_protected")
    fn_debloat = extract_sh_fn(src, "is_debloat_protected")
    case_block = extract_autostart_case(src)

    # Replace `pm disable ...` side effect with recording line to stdout
    harness_case = re.sub(
        r'pm disable "\$_ac"[^\n]*',
        r'printf "ACCEPT:%s|%s\\n" "$_ap" "$_ac"',
        case_block,
    )

    with tempfile.TemporaryDirectory(prefix="fe_e6_") as tmpdir:
        autolist = Path(tmpdir) / "autostart.list"
        script = f"""#!/bin/sh
HOME_LAUNCHER=""
IME_PKG=""
_IME_RESOLVED=""
ROOT_MGR_CACHE=""
AUTOSTART_LIST="{autolist}"
has_autob=1

{fn_hib}

{fn_debloat}

for line in "$@"; do
    case "$line" in
{harness_case}
    esac
done
"""
        sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
        cases = [
            ("A:com.fake.app|com.android.systemui", False),
            ("A:com.fake.app|com.android.systemui/.Svc", False),
            ("A:com.fake.app|com.fake.app/a/b", False),
            ("A:com.android.systemui|com.android.systemui/.Boot", False),
            ("A:com.example.app|com.example.app/.BootReceiver", True),
            ("A:com.example.app|com.example.app/com.example.app.Pkg$Boot", True),
        ]
        res = subprocess.run(
            [sh_bin, "-c", script, "test_e6", *[c[0] for c in cases]],
            capture_output=True,
            text=True,
            check=True,
        )
        accepted = {
            ln.split(":", 1)[1].strip()
            for ln in res.stdout.splitlines()
            if ln.startswith("ACCEPT:")
        }
        for raw, should_accept in cases:
            payload = raw[2:]
            is_acc = payload in accepted
            assert is_acc == should_accept, f"E6 mismatch for {payload!r}: got {is_acc}, expected {should_accept}"
        tmp_files = list(Path(tmpdir).glob("autostart.list.tmp.*"))
        saved = set(tmp_files[0].read_text(encoding="utf-8").splitlines()) if tmp_files else set()
        expected_saved = {c[0][2:] for c in cases if c[1]}
        assert saved == expected_saved, f"E6 saved mismatch: {saved} != {expected_saved}"
    print("PASS: test_e6_import_autostart_guard (6/6 vectors)")


def test_e1_eta_smoother_deadband() -> None:
    c_src = FLOW_ENGINED_C.read_text(encoding="utf-8")

    m_struct = re.search(r"typedef struct \{[^}]*double smoothed_sec;[^}]*\} EtaSmoother;", c_src, re.DOTALL)
    assert m_struct, "Missing double smoothed_sec in EtaSmoother"

    m_quant = re.search(
        r"static long quantize_eta_sec\(long sec, int coarse_steps\) \{.*?\n\}",
        c_src,
        re.DOTALL,
    )
    assert m_quant, "Missing quantize_eta_sec in flow_engined.c"

    m_step = re.search(
        r"double clamped_raw = \(double\)raw_sec;.*?ts->eta\.last_target = target_soc;\n\s*\}",
        c_src,
        re.DOTALL,
    )
    assert m_step, "Missing updated smoother/slew-clamp block in compute_eta()"

    driver_c = f"""
#include <stdio.h>
#include <assert.h>
#include <string.h>

{m_struct.group(0)}

typedef struct {{
    EtaSmoother eta;
}} DummyStore;

typedef struct {{
    int usb_online;
    int capacity;
}} DummyBatt;

{m_quant.group(0)}

static long step_eta(DummyStore *ts, int usb_online, int cap, int target_soc, long raw_sec, long long now) {{
    DummyBatt b_val = {{ usb_online, cap }};
    DummyBatt *b = &b_val;
    int coarse_quant = usb_online ? 0 : 1;
    long hold_sec = usb_online ? 15L : 30L;
    double prev_weight = usb_online ? 0.50 : 0.65;

{m_step.group(0)}
    return ts->eta.displayed_sec;
}}

int main(void) {{
    /* 1. Charging 120s -> 60s must reach 60s (1m) within 2 steps */
    DummyStore ts;
    memset(&ts, 0, sizeof(ts));
    ts.eta.smoothed_sec = -1.0;
    ts.eta.displayed_sec = -1;
    ts.eta.last_target = -1;

    long d0 = step_eta(&ts, 1, 98, 100, 120, 1000);
    assert(d0 == 120);
    long d1 = step_eta(&ts, 1, 99, 100, 60, 1015);
    long d2 = step_eta(&ts, 1, 99, 100, 60, 1030);
    assert(d1 == 60 || d2 == 60);

    /* 2. Discharging 7500s -> 7200s must reach 7200s (2h 00m) within 2 steps */
    memset(&ts, 0, sizeof(ts));
    ts.eta.smoothed_sec = -1.0;
    ts.eta.displayed_sec = -1;
    ts.eta.last_target = -1;

    long q0 = step_eta(&ts, 0, 50, 0, 7500, 2000);
    assert(q0 == 7500);
    long q1 = step_eta(&ts, 0, 50, 0, 7200, 2030);
    long q2 = step_eta(&ts, 0, 50, 0, 7200, 2060);
    assert(q1 == 7200 || q2 == 7200);

    /* 3. Abrupt 21600s -> 7200s must slew-limit <= 600s per discharging step */
    memset(&ts, 0, sizeof(ts));
    ts.eta.smoothed_sec = -1.0;
    ts.eta.displayed_sec = -1;
    ts.eta.last_target = -1;

    step_eta(&ts, 0, 70, 0, 21600, 3000);
    double prev_s = ts.eta.smoothed_sec;
    step_eta(&ts, 0, 70, 0, 7200, 3030);
    double diff = prev_s - ts.eta.smoothed_sec;
    assert(diff > 599.0 && diff <= 600.001);

    /* 4. Mode change (usb 0 -> 1) must snap immediately */
    long snapped = step_eta(&ts, 1, 70, 100, 1800, 3031);
    assert(snapped == 1800);
    assert(ts.eta.smoothed_sec == 1800.0);

    printf("C_ETA_REGRESSION_OK\\n");
    return 0;
}}
"""
    clang_bin = "/data/data/com.termux/files/usr/bin/clang"
    if not os.path.exists(clang_bin):
        clang_bin = shutil.which("clang") or "clang"
    with tempfile.TemporaryDirectory(prefix="fe_e1_") as tmpdir:
        src_p = Path(tmpdir) / "test_e1.c"
        bin_p = Path(tmpdir) / "test_e1"
        src_p.write_text(driver_c, encoding="utf-8")
        subprocess.run([clang_bin, "-O2", "-Wall", "-Wextra", "-Werror", str(src_p), "-o", str(bin_p)], check=True)
        out = subprocess.run([str(bin_p)], capture_output=True, text=True, check=True)
        assert "C_ETA_REGRESSION_OK" in out.stdout
    print("PASS: test_e1_eta_smoother_deadband (4/4 scenarios)")


def main() -> int:
    test_e6_import_autostart_guard()
    test_e1_eta_smoother_deadband()
    print("ALL_REGRESSION_TESTS_PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
