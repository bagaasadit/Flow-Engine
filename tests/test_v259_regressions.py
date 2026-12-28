#!/usr/bin/env python3
"""Regression tests for Flow Engine v2.5.9.

Covers:
1. Auto-Bypass in Games moved to Game Booster with hardware-unsupported guard & EN/ID hints.
2. Power > Charging reorganized into 4 functional cards & bypass_auto_off_unplug default = 1.
3. Non-intrusive top In-App Update Notification Banner, modals, 12h cache, timeout, zero daemon polling.
4. Companion App / APK installer --user 0 isolation + safe non-0 profile clone cleanup.
5. On-demand sanitized Export Error Log (zero background logging, strict secret & privacy redaction).
6. README anti-stacking warning, CHANGELOG v2.5.9, full version parity & packaged ZIP integrity.
"""

from html.parser import HTMLParser
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path("/data/data/com.termux/files/home/Flow-Engine")
FLOW_CTL = ROOT / "bin" / "flow_ctl.sh"
FLOW_ENGINED_C = ROOT / "src" / "flow_engined.c"
SERVICE_SH = ROOT / "service.sh"
DEFAULT_CONF = ROOT / "config" / "default.conf"
WEBROOT_HTML = ROOT / "webroot" / "index.html"
WEBROOT_CSS = ROOT / "webroot" / "style.css"
WEBROOT_APP_JS = ROOT / "webroot" / "app.js"
WEBROOT_I18N_JS = ROOT / "webroot" / "i18n.js"
README_MD = ROOT / "README.md"
CHANGELOG_MD = ROOT / "CHANGELOG.md"


class DomNode:
    def __init__(self, tag: str, attrs: dict, parent=None):
        self.tag = tag
        self.attrs = attrs
        self.parent = parent
        self.children = []

    @property
    def id(self) -> str:
        return self.attrs.get("id", "")

    @property
    def classes(self) -> set:
        return set(self.attrs.get("class", "").split())

    def iter_descendants(self):
        for ch in self.children:
            yield ch
            yield from ch.iter_descendants()


class SimpleDomParser(HTMLParser):
    VOID_TAGS = {
        "area", "base", "br", "col", "embed", "hr", "img", "input",
        "link", "meta", "param", "source", "track", "wbr",
    }

    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.root = DomNode("root", {})
        self.stack = [self.root]
        self.by_id = {}
        self.dup_ids = []
        self.i18n_keys = set()

    def handle_starttag(self, tag, attrs):
        attr_map = {k: (v if v is not None else "") for k, v in attrs}
        node = DomNode(tag, attr_map, parent=self.stack[-1])
        self.stack[-1].children.append(node)
        nid = attr_map.get("id")
        if nid:
            if nid in self.by_id:
                self.dup_ids.append(nid)
            self.by_id[nid] = node
        for ik in ("data-i18n", "data-i18n-html", "data-i18n-ph", "data-i18n-title"):
            val = attr_map.get(ik, "").strip()
            if val:
                self.i18n_keys.add(val)
        if tag not in self.VOID_TAGS:
            self.stack.append(node)

    def handle_startendtag(self, tag, attrs):
        self.handle_starttag(tag, attrs)
        if tag not in self.VOID_TAGS and len(self.stack) > 1 and self.stack[-1].tag == tag:
            self.stack.pop()

    def handle_endtag(self, tag):
        for idx in range(len(self.stack) - 1, 0, -1):
            if self.stack[idx].tag == tag:
                del self.stack[idx:]
                break


def extract_sh_fn(text: str, fn_name: str) -> str:
    m = re.search(rf"^{re.escape(fn_name)}\(\)\s*\{{.*?\n\}}", text, flags=re.MULTILINE | re.DOTALL)
    if not m:
        raise AssertionError(f"Missing shell function {fn_name}")
    return m.group(0)


def parse_i18n_sections(i18n_src: str):
    m_en = re.search(r"en:\s*\{(.*?)\n    \},\s*\n\s*id:\s*\{(.*?)\n    \},\s*\n  \};", i18n_src, flags=re.DOTALL)
    if not m_en:
        raise AssertionError("Failed to locate EN and ID DICT sections in webroot/i18n.js")
    en_block, id_block = m_en.group(1), m_en.group(2)

    def collect(block: str):
        keys = []
        for ln in block.splitlines():
            m = re.match(r'^\s*"([^"]+)"\s*:', ln)
            if m:
                keys.append(m.group(1))
        dups = [k for k in set(keys) if keys.count(k) > 1]
        return set(keys), dups

    en_keys, en_dups = collect(en_block)
    id_keys, id_dups = collect(id_block)
    return en_keys, en_dups, id_keys, id_dups


def check_js_balanced_delimiters(path: Path) -> None:
    """Lex JS/CSS comments, quotes, and template literals to verify balanced () [] {}."""
    s = path.read_text(encoding="utf-8")
    n = len(s)
    i = 0
    stack = []
    pairs = {")": "(", "]": "[", "}": "{"}
    line = 1
    in_line_comment = False
    in_block_comment = False
    quote = None
    tpl_expr_depth = []

    while i < n:
        ch = s[i]
        nxt = s[i + 1] if i + 1 < n else ""
        if ch == "\n":
            line += 1
            in_line_comment = False
            i += 1
            continue
        if in_line_comment:
            i += 1
            continue
        if in_block_comment:
            if ch == "*" and nxt == "/":
                in_block_comment = False
                i += 2
            else:
                i += 1
            continue
        if quote is not None:
            if ch == "\\":
                i += 2
                continue
            if quote == "`" and ch == "$" and nxt == "{":
                tpl_expr_depth.append(len(stack))
                stack.append(("{", line))
                quote = None
                i += 2
                continue
            if ch == quote:
                quote = None
            i += 1
            continue

        if ch == "/" and nxt == "/":
            in_line_comment = True
            i += 2
            continue
        if ch == "/" and nxt == "*":
            in_block_comment = True
            i += 2
            continue
        if ch in ("'", '"', "`"):
            quote = ch
            i += 1
            continue
        if ch == "/" and path.suffix == ".js":
            # Heuristic regex literal check after operators/delimiters/keywords
            j = i - 1
            while j >= 0 and s[j] in " \t\r\n":
                j -= 1
            prev = s[j] if j >= 0 else ""
            prev_word = ""
            if prev.isalnum() or prev == "_":
                k = j
                while k >= 0 and (s[k].isalnum() or s[k] == "_"):
                    k -= 1
                prev_word = s[k + 1 : j + 1]
            if prev in "(=,:;!?&|+-*%{[~\n" or prev == "" or prev_word in ("return", "case", "throw", "in", "typeof"):
                i += 1
                in_cc = False
                while i < n and s[i] != "\n":
                    if s[i] == "\\":
                        i += 2
                        continue
                    if s[i] == "[":
                        in_cc = True
                    elif s[i] == "]":
                        in_cc = False
                    elif s[i] == "/" and not in_cc:
                        i += 1
                        break
                    i += 1
                continue

        if ch in "([{":
            stack.append((ch, line))
        elif ch in ")]}":
            if not stack or stack[-1][0] != pairs[ch]:
                raise AssertionError(f"Unmatched {ch!r} in {path} at line {line} (stack tail: {stack[-3:]})")
            stack.pop()
            if ch == "}" and tpl_expr_depth and len(stack) == tpl_expr_depth[-1]:
                tpl_expr_depth.pop()
                quote = "`"
        i += 1

    if quote is not None or in_block_comment or stack:
        raise AssertionError(
            f"Unclosed construct in {path}: quote={quote!r}, block_comment={in_block_comment}, stack={stack[-3:]}"
        )


def test_c_default_bypass_auto_off_unplug_and_ctl_whitelist() -> None:
    c_src = FLOW_ENGINED_C.read_text(encoding="utf-8")
    assert '#define FLOW_ENGINE_VERSION "v2.5.9"' in c_src

    # Ensure zero daemon background update polling or disk error logging
    assert "update.json" not in c_src, "flow_engined.c must not poll update.json"
    assert "raw.githubusercontent.com" not in c_src, "flow_engined.c must not access GitHub"
    assert "Flow-Engine-Logs-" not in c_src, "flow_engined.c must not write background error logs"
    assert "Flow-Engine-Logs-" not in SERVICE_SH.read_text(encoding="utf-8")

    # Verify export_error_log is whitelisted in handle_api_ctl and invalidates storage cache
    m_ctl = re.search(r"static void handle_api_ctl\(.*?\n\}", c_src, flags=re.DOTALL)
    assert m_ctl, "Missing handle_api_ctl in flow_engined.c"
    ctl_body = m_ctl.group(0)
    assert '"export_error_log"' in ctl_body, "export_error_log must be in allowed_cmds[]"
    assert re.search(r'strcmp\(cmd,\s*"export_error_log"\)\s*==\s*0', ctl_body), (
        "export_error_log should invalidate storage cache"
    )

    # Extract FlowConfig + init_default_config and execute compiled C assertion
    m_cfg_struct = re.search(r"typedef struct \{[^}]*int bypass_auto_off_unplug;[^}]*\} FlowConfig;", c_src, flags=re.DOTALL)
    assert m_cfg_struct, "Missing FlowConfig struct"
    m_init = re.search(r"static void init_default_config\(FlowConfig \*c\) \{.*?\n\}", c_src, flags=re.DOTALL)
    assert m_init, "Missing init_default_config()"

    driver_c = f"""
#include <assert.h>
#include <stdio.h>
#include <string.h>

{m_cfg_struct.group(0)}

{m_init.group(0)}

int main(void) {{
    FlowConfig cfg;
    init_default_config(&cfg);
    assert(cfg.bypass_auto_off_unplug == 1);
    assert(cfg.auto_bypass_game == 1);
    assert(cfg.charge_limit_enabled == 0);
    assert(cfg.bypass_charging == 0);
    printf("C_DEFAULTS_V259_OK\\n");
    return 0;
}}
"""
    clang_bin = "/data/data/com.termux/files/usr/bin/clang"
    if not os.path.exists(clang_bin):
        clang_bin = shutil.which("clang") or "clang"
    with tempfile.TemporaryDirectory(prefix="fe_v259_c_") as tmpdir:
        src_p = Path(tmpdir) / "test_def.c"
        bin_p = Path(tmpdir) / "test_def"
        src_p.write_text(driver_c, encoding="utf-8")
        subprocess.run([clang_bin, "-O2", "-Wall", "-Wextra", "-Werror", str(src_p), "-o", str(bin_p)], check=True)
        out = subprocess.run([str(bin_p)], capture_output=True, text=True, check=True)
        assert "C_DEFAULTS_V259_OK" in out.stdout

    # Verify unplug auto-off resets only manual bypass (never charge_limit_enabled)
    m_unplug = re.search(
        r"if\s*\(!mode_once\s*&&\s*cfg\.bypass_auto_off_unplug\s*&&.*?run_quiet_cmd\(CTL_BIN_PATH\s*\" set_conf bypass_charging 0\"\);\s*\}",
        c_src,
        flags=re.DOTALL,
    )
    assert m_unplug, "Missing bypass_auto_off_unplug unplug reset block in flow_engined.c"
    assert "charge_limit_enabled" not in m_unplug.group(0), (
        "bypass_auto_off_unplug must never reset charge_limit_enabled on unplug"
    )

    # Verify config/default.conf & bin/flow_ctl.sh fallback parity
    def_conf = DEFAULT_CONF.read_text(encoding="utf-8")
    assert re.search(r"^bypass_auto_off_unplug=1$", def_conf, flags=re.MULTILINE), (
        "config/default.conf must set bypass_auto_off_unplug=1"
    )
    sh_src = FLOW_CTL.read_text(encoding="utf-8")
    assert 'get_conf bypass_auto_off_unplug 1' in sh_src, (
        "bin/flow_ctl.sh fallback for bypass_auto_off_unplug must be 1"
    )
    print("PASS: test_c_default_bypass_auto_off_unplug_and_ctl_whitelist")


def test_pm_user0_isolation_and_clone_cleanup() -> None:
    # 1. Static repo-wide audit: every pm install in every .sh file must include --user 0
    sh_files = [
        ROOT / "service.sh",
        ROOT / "bin" / "flow_ctl.sh",
        ROOT / "customize.sh",
        ROOT / "post-fs-data.sh",
        ROOT / "action.sh",
        ROOT / "uninstall.sh",
    ]
    pm_install_count = 0
    for sf in sh_files:
        text = sf.read_text(encoding="utf-8")
        for lineno, ln in enumerate(text.splitlines(), 1):
            stripped = ln.strip()
            if stripped.startswith("#"):
                continue
            if re.search(r"\bpm\s+install\b", stripped):
                pm_install_count += 1
                assert "--user 0" in stripped, f"{sf.name}:{lineno} pm install missing --user 0: {stripped}"
    assert pm_install_count >= 4, f"Expected >= 4 pm install calls across service.sh/flow_ctl.sh, found {pm_install_count}"

    svc_src = SERVICE_SH.read_text(encoding="utf-8")
    assert 'pm grant --user 0 "$COMP_PKG" android.permission.POST_NOTIFICATIONS' in svc_src
    assert 'cmd appops set --user 0 "$COMP_PKG" POST_NOTIFICATION allow' in svc_src

    # 2. Live execution test of service.sh legacy + clone cleanup under /system/bin/sh
    m_cleanup = re.search(
        r"if \[ -d \"/data/user/0/\$LEGACY_COMP_PKG\".*?for _udir in /data/user/\* /data/user_de/\*; do.*?done",
        svc_src,
        flags=re.DOTALL,
    )
    assert m_cleanup, "Missing legacy + deduplicated /data/user/* + /data/user_de/* clone cleanup block in service.sh"

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_clone_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        pm_log = tmp / "pm.log"
        pm_mock = mock_bin / "pm"
        pm_mock.write_text(
            f'#!/system/bin/sh\nif [ "$1" = "path" ]; then exit 1; fi\nprintf "%s\\n" "$*" >> "{pm_log}"\nexit 0\n',
            encoding="utf-8",
        )
        os.chmod(pm_mock, 0o755)

        user_root = tmp / "user"
        user_de_root = tmp / "user_de"
        # user 0 has BOTH new com.flow.app (MUST KEEP) and legacy com.flow.monitor.ui (MUST REMOVE)
        (user_root / "0" / "com.flow.app").mkdir(parents=True)
        (user_de_root / "0" / "com.flow.app").mkdir(parents=True)
        (user_root / "0" / "com.flow.monitor.ui").mkdir(parents=True)
        # uid 10 exists in BOTH /data/user and /data/user_de for both pkgs -> uninstalled ONCE each
        (user_root / "10" / "com.flow.app").mkdir(parents=True)
        (user_de_root / "10" / "com.flow.app").mkdir(parents=True)
        (user_root / "10" / "com.flow.monitor.ui").mkdir(parents=True)
        (user_de_root / "10" / "com.flow.monitor.ui").mkdir(parents=True)
        # uid 11 has empty /data/user/11 and com.flow.app in /data/user_de/11
        (user_root / "11").mkdir(parents=True)
        (user_de_root / "11" / "com.flow.app").mkdir(parents=True)
        # uid 12 is a locked FBE profile: ONLY /data/user_de/12 exists (both pkgs)
        (user_de_root / "12" / "com.flow.app").mkdir(parents=True)
        (user_de_root / "12" / "com.flow.monitor.ui").mkdir(parents=True)
        (user_root / "999").mkdir(parents=True)
        (user_root / "notanumber" / "com.flow.app").mkdir(parents=True)

        loop_code = m_cleanup.group(0).replace("/data/user_de", str(user_de_root)).replace("/data/user", str(user_root))
        script = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
COMP_PKG="com.flow.app"
LEGACY_COMP_PKG="com.flow.monitor.ui"
{loop_code}
"""
        subprocess.run([sh_bin, "-c", script], check=True)
        calls = pm_log.read_text(encoding="utf-8").splitlines() if pm_log.exists() else []
        assert calls == [
            "uninstall --user 0 com.flow.monitor.ui",
            "uninstall --user 10 com.flow.monitor.ui",
            "uninstall --user 10 com.flow.app",
            "uninstall --user 11 com.flow.app",
            "uninstall --user 12 com.flow.monitor.ui",
            "uninstall --user 12 com.flow.app",
        ], f"Unexpected legacy+clone cleanup pm calls: {calls}"

    # 3. Live execution test of cmd_install_apk (streamed + fallback + rejection paths)
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fn_esc = extract_sh_fn(ctl_src, "json_esc")
    fn_inst = extract_sh_fn(ctl_src, "cmd_install_apk")

    with tempfile.TemporaryDirectory(prefix="fe_v259_inst_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        pm_log = tmp / "pm_inst.log"
        pm_mode = tmp / "pm_mode"
        pm_mock = mock_bin / "pm"
        pm_mock.write_text(
            f"""#!/system/bin/sh
printf "%s\\n" "$*" >> "{pm_log}"
mode="$(cat "{pm_mode}" 2>/dev/null)"
if [ "$mode" = "fallback" ] && printf '%s' "$*" | grep -q -- "-S"; then
    echo "Failure [INSTALL_FAILED_STREAM]"
    exit 1
fi
echo "Success"
exit 0
""",
            encoding="utf-8",
        )
        os.chmod(pm_mock, 0o755)
        fake_apk = tmp / "sample.apk"
        fake_apk.write_bytes(b"PK\x03\x04fakeapkpayload")
        (tmp / "sub").mkdir()
        bad_txt = tmp / "notes.txt"
        bad_txt.write_text("hi", encoding="utf-8")
        inst_mocked = fn_inst.replace("/data/local/tmp/.flow_inst_$$.apk", str(tmp / ".flow_inst_$$.apk"))

        script = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
{fn_esc}
{inst_mocked}
printf 'stream' > "{pm_mode}"
OUT_S="$(cmd_install_apk "{fake_apk}")"
printf 'STREAM=%s\\n' "$OUT_S"
printf 'fallback' > "{pm_mode}"
OUT_F="$(cmd_install_apk "{fake_apk}")"
printf 'FALLBACK=%s\\n' "$OUT_F"
OUT_BAD="$(cmd_install_apk "{bad_txt}")"
printf 'BAD=%s\\n' "$OUT_BAD"
OUT_TRAV="$(cmd_install_apk "{tmp}/sub/../sample.apk")"
printf 'TRAV=%s\\n' "$OUT_TRAV"
OUT_TRAV_MISS="$(cmd_install_apk "{tmp}/sub/../does_not_exist.apk")"
printf 'TRAV_MISS=%s\\n' "$OUT_TRAV_MISS"
OUT_MISS="$(cmd_install_apk "{tmp}/nonexistent.apk")"
printf 'MISS=%s\\n' "$OUT_MISS"
"""
        res = subprocess.run([sh_bin, "-c", script], capture_output=True, text=True, check=True)
        kv = dict(ln.split("=", 1) for ln in res.stdout.splitlines() if "=" in ln)
        assert json.loads(kv["STREAM"]) == {"ok": True}
        assert json.loads(kv["FALLBACK"]) == {"ok": True}
        assert json.loads(kv["BAD"]) == {"ok": False, "err": "not_apk"}
        assert json.loads(kv["TRAV"]) == {"ok": False, "err": "path_forbidden"}
        assert json.loads(kv["TRAV_MISS"]) == {"ok": False, "err": "path_forbidden"}
        assert json.loads(kv["MISS"]) == {"ok": False, "err": "apk_not_found"}
        pm_calls = pm_log.read_text(encoding="utf-8").splitlines()
        assert len(pm_calls) == 3, f"Expected 3 pm calls (1 stream + 1 failed stream + 1 fallback), got {pm_calls}"
        for call in pm_calls:
            assert call.startswith("install --user 0 -r"), f"pm install missing --user 0: {call}"
        leftovers = list(tmp.glob(".flow_inst_*.apk"))
        assert not leftovers, f"Leftover temp APKs not cleaned up: {leftovers}"

    print("PASS: test_pm_user0_isolation_and_clone_cleanup")


def test_export_error_log_and_sanitization() -> None:
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fn_esc = extract_sh_fn(ctl_src, "json_esc")
    fn_san = extract_sh_fn(ctl_src, "sanitize_log_stream")
    fn_exp = extract_sh_fn(ctl_src, "cmd_export_error_log")
    assert "export_error_log)    cmd_export_error_log ;;" in ctl_src

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    secret_hex = "a1b2c3d4e5f60718293a4b5c6d7e8f90" * 2
    with tempfile.TemporaryDirectory(prefix="fe_v259_log_") as tmpdir:
        tmp = Path(tmpdir)
        dl_dir = tmp / "Download"
        dl_dir.mkdir()
        rt_dir = tmp / "rt"
        rt_dir.mkdir()
        data_dir = tmp / "data"
        data_dir.mkdir()
        mod_dir = tmp / "mod"
        mod_dir.mkdir()
        mock_bin = tmp / "bin"
        mock_bin.mkdir()

        (mod_dir / "module.prop").write_text("version=v2.5.9\nversionCode=259\n", encoding="utf-8")
        conf = tmp / "config.conf"
        conf.write_text("bypass_auto_off_unplug=1\nauto_bypass_game=1\n", encoding="utf-8")
        (rt_dir / "state.json").write_text(
            json.dumps({
                "ok": True,
                "version": "v2.5.9",
                "device": "miatoll",
                "canary_token": secret_hex,
                "config": {"bypass_auto_off_unplug": 1},
            }, indent=2) + "\n",
            encoding="utf-8",
        )
        # Mock dmesg, logcat, am
        (mock_bin / "dmesg").write_text(
            """#!/system/bin/sh
echo "[    1.234] Kernel warn command line: androidboot.serialno=SECRET_SERIAL_999 quiet"
echo "[   12.456] qcom-battery: battery temp 41.2C charge limit active"
echo "[   15.789] aw8697_haptic: error probe timeout"
echo "[   20.000] benign unrelated usb mouse attach"
""",
            encoding="utf-8",
        )
        (mock_bin / "logcat").write_text(
            f"""#!/system/bin/sh
echo "12-26 10:00:01.000  1000  1000 E com.flow.app: MainActivity ipc retry failed"
echo "12-26 10:00:01.100  1234  1234 E AndroidRuntime: Process: com.flow.app, PID: 1234"
echo "12-26 10:00:01.101  1234  1234 E AndroidRuntime: java.lang.IllegalStateException: WebView init failed"
echo "12-26 10:00:02.000  1000  1000 D flow_engined: read /dev/.flow_engine_rt/.flow_ipc.json ok"
echo "12-26 10:00:03.000  1000  1000 D flow_engined: X-Flow-Token: {secret_hex} Authorization: Bearer eyJ.secret.jwt"
echo '12-26 10:00:04.000  1000  1000 D flow_engined: {{"token":"{secret_hex}","password":"supersecret","ipc_token":987654,"Authorization":"Bearer hdrsecret"}}'
echo '12-26 10:00:04.500  1000  1000 D flow_engined: {{"password":"pass\\"word","after":"keep_after_esc"}}'
echo '12-26 10:00:05.000  1000  1000 W flow_engined: Cookie: session=abc999 api_key=XYZ123SECRET secret="my spaced secret"'
echo '12-26 10:00:05.500  1000  1000 W flow_engined: Authorization: Token tok_secret_42'
echo '12-26 10:00:05.600  1000  1000 W flow_engined: Authorization: Digest username="bob", response="digest_secret_99"'
echo "12-26 10:00:05.700  1000  1000 W flow_engined: jwt=eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiIxIn0.bareJwtSig99 user=alice.test@example.com"
echo "12-26 10:00:05.800  1000  1000 I android.hardware.thermal@2.0-service.qti: thermal zone ok"
echo "12-26 10:00:05.900  1234  1234 D BypassTileService: toggle bypass ok"
echo "12-26 10:00:06.000  1000  1000 W BatteryService: battery level=80 status=not_charging"
echo "12-26 10:00:06.500  7777  7777 D WireGuardTileService: private vpn endpoint leak"
echo "12-26 10:00:06.600  8888  8888 E AndroidRuntime: Process: com.whatsapp, PID: 8888"
echo "12-26 10:00:06.601  8888  8888 E AndroidRuntime: java.lang.RuntimeException: private whatsapp crash"
echo "12-26 10:00:07.000  1000  1000 I WhatsApp: private message from Mom about bank PIN 4321"
echo "12-26 10:00:08.000  1000  1000 E com.bca.mobile: account balance 999999999"
""",
            encoding="utf-8",
        )
        (mock_bin / "am").write_text("#!/system/bin/sh\nexit 0\n", encoding="utf-8")
        for tool in ("dmesg", "logcat", "am"):
            os.chmod(mock_bin / tool, 0o755)

        # Verify unsanitized scratch files stay in private RT_DIR with 0600 perms, never /sdcard/Download
        assert '${_priv_dir}/.exp_dmesg.$$' in fn_exp and '${_priv_dir}/.exp_logcat.$$' in fn_exp
        assert "umask 077" in fn_exp, "cmd_export_error_log must create scratch files with umask 077 (0600)"

        # Direct Android /system/bin/awk + strict POSIX/lint gawk check for escaped quotes,
        # unterminated/truncated strings, single-quoted values, and quoted headers
        san_vectors = [
            ('{"password":"pass\\"word"}', '{"[REDACTED_KEY]":"[REDACTED]"}'),
            ('{"password":"abc\\\\","next":"keep_me"}', '{"[REDACTED_KEY]":"[REDACTED]","next":"keep_me"}'),
            ('{"password":"abc\\\\\\\\\\"def","next":"keep_me"}', '{"[REDACTED_KEY]":"[REDACTED]","next":"keep_me"}'),
            ('{"password":"unterminated_secret_123', '{"[REDACTED_KEY]":"[REDACTED]"'),
            ('{"password":"unterminated\\"secret_456', '{"[REDACTED_KEY]":"[REDACTED]"'),
            ('{"password":"trailing_slash\\', '{"[REDACTED_KEY]":"[REDACTED]"'),
            ('password="pass\\"word" ok=1', "[REDACTED_SECRET] ok=1"),
            ('password="unterminated_kv_secret', "[REDACTED_SECRET]"),
            ("password='my secret' ok=1", "[REDACTED_SECRET] ok=1"),
            ("password='pass\\'word' ok=1", "[REDACTED_SECRET] ok=1"),
            ('serialno="SN_ESC\\"999" ok=1', "[REDACTED_ID] ok=1"),
            ('X-Flow-Token: "quoted_tok\\"end" next=1', "[REDACTED_FLOW_TOKEN] next=1"),
            ('Authorization: Bearer "quoted_jwt\\"x" next=1', "[REDACTED_AUTH] next=1"),
        ]
        san_input = "\n".join(v[0] for v in san_vectors) + "\n"
        san_expected = [v[1] for v in san_vectors]
        san_script = f"""#!/system/bin/sh
export PATH="/system/bin:/data/data/com.termux/files/usr/bin"
{fn_san}
sanitize_log_stream
"""
        san_res = subprocess.run([sh_bin, "-c", san_script], input=san_input, capture_output=True, text=True, check=True)
        assert san_res.stderr == "", f"sanitize_log_stream emitted stderr on escaped quotes: {san_res.stderr!r}"
        assert san_res.stdout.splitlines() == san_expected, (
            f"Unexpected escaped-quote sanitization output: {san_res.stdout.splitlines()}"
        )
        for leaked in ("pass", "word", "unterminated_secret_123", "secret_456", "trailing_slash", "my secret", "SN_ESC", "quoted_tok", "quoted_jwt"):
            assert leaked not in san_res.stdout, f"Secret fragment leaked: {leaked!r} in {san_res.stdout!r}"

        # Also verify strict POSIX + lint compliance on gawk if installed
        gawk_bin = "/data/data/com.termux/files/usr/bin/awk"
        if os.path.exists(gawk_bin):
            m_awk = re.search(r"awk '(.*)'", fn_san, flags=re.DOTALL)
            assert m_awk, "Failed to extract AWK program from sanitize_log_stream"
            for flag in ("--posix", "--lint"):
                g_res = subprocess.run([gawk_bin, flag, m_awk.group(1)], input=san_input, capture_output=True, text=True, check=True)
                assert g_res.stderr == "", f"gawk {flag} emitted warnings/errors: {g_res.stderr!r}"
                assert g_res.stdout.splitlines() == san_expected, f"gawk {flag} output mismatch: {g_res.stdout.splitlines()}"

        perm_log = tmp / "scratch_perms.log"
        fn_san_wrapped = fn_san.replace("sanitize_log_stream()", "_real_sanitize_log_stream()", 1)
        exp_mocked = fn_exp.replace('"/sdcard/Download"', f'"{dl_dir}"')
        # Put /system/bin ahead of Termux so Android's /system/bin/awk is exercised directly
        script = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
umask 022
MODDIR="{mod_dir}"
RT_DIR="{rt_dir}"
RUN_DIR="{tmp}/run"
DATA_DIR="{data_dir}"
CONF="{conf}"
PID_FILE="{tmp}/flow_engined.pid"
DEVICE_NAME="miatoll"
SDK_INT="36"
ensure_runtime_files() {{ :; }}
{fn_esc}
{fn_san_wrapped}
sanitize_log_stream() {{
    printf '%s %s\\n' "$(stat -c '%a' "{rt_dir}/.exp_dmesg.$$" 2>/dev/null)" "$(stat -c '%a' "{rt_dir}/.exp_logcat.$$" 2>/dev/null)" >> "{perm_log}"
    _real_sanitize_log_stream
}}
{exp_mocked}
cmd_export_error_log
# Pre-create stale 0644 scratch files to prove rm -f + umask 077 recreates them as 0600
: > "{rt_dir}/.exp_dmesg.$$" && chmod 644 "{rt_dir}/.exp_dmesg.$$"
: > "{rt_dir}/.exp_logcat.$$" && chmod 644 "{rt_dir}/.exp_logcat.$$"
cmd_export_error_log
printf 'UMASK=%s\\n' "$(umask)" >> "{perm_log}"
"""
        res = subprocess.run([sh_bin, "-c", script], capture_output=True, text=True, check=True)
        assert res.stderr == "", f"cmd_export_error_log emitted stderr: {res.stderr!r}"
        perm_lines = perm_log.read_text(encoding="utf-8").splitlines()
        assert perm_lines[:2] == ["600 600", "600 600"], f"Expected 0600 scratch files, got {perm_lines}"
        assert perm_lines[2] in ("UMASK=0022", "UMASK=022"), f"umask 077 leaked to caller shell: {perm_lines}"
        out_lines = [ln for ln in res.stdout.splitlines() if ln.strip()]
        assert len(out_lines) == 2, f"Expected 2 sequential export JSON outputs, got {out_lines}"
        payload = json.loads(out_lines[0])
        payload_seq2 = json.loads(out_lines[1])
        assert payload["ok"] is True and payload_seq2["ok"] is True, f"Export failed: {out_lines}"
        out_path = Path(payload["path"])
        out_path2 = Path(payload_seq2["path"])
        assert out_path != out_path2, f"Same-second collision overwrote file: {out_path}"
        assert out_path.exists() and out_path2.exists(), f"Output file missing: {out_path} / {out_path2}"
        assert re.match(r"^Flow-Engine-Logs-\d{8}-\d{6}\.txt$", out_path.name), f"Bad filename: {out_path.name}"
        assert re.match(r"^Flow-Engine-Logs-\d{8}-\d{6}(?:-\d+)?\.txt$", out_path2.name), f"Bad filename2: {out_path2.name}"
        assert payload["bytes"] == out_path.stat().st_size and payload["bytes"] > 200
        assert payload["dmesg_lines"] == 3, f"Expected 3 filtered dmesg lines, got {payload['dmesg_lines']}"
        assert payload["logcat_lines"] == 14, f"Expected 14 filtered logcat lines, got {payload['logcat_lines']}"

        content = out_path.read_text(encoding="utf-8")
        # Required sections and relevant entries preserved (including Flow crash + HIDL HAL name + redacted serialno)
        for must_have in (
            "[1] DIAGNOSTICS SNAPSHOT (JSON)",
            "[2] ACTIVE CONFIGURATION (NON-SECRET)",
            "[3] KERNEL LOG",
            "[4] ANDROID LOGCAT",
            "bypass_auto_off_unplug=1",
            "Kernel warn command line: [REDACTED_ID] quiet",
            "qcom-battery: battery temp 41.2C",
            "aw8697_haptic: error probe timeout",
            "com.flow.app: MainActivity ipc retry failed",
            "java.lang.IllegalStateException: WebView init failed",
            '12-26 10:00:04.500  1000  1000 D flow_engined: {"[REDACTED_KEY]":"[REDACTED]","after":"keep_after_esc"}',
            "android.hardware.thermal@2.0-service.qti: thermal zone ok",
            "BypassTileService: toggle bypass ok",
            "BatteryService: battery level=80",
        ):
            assert must_have in content, f"Missing expected diagnostic content: {must_have!r}"

        # Strict secret & third-party privacy redaction checks
        for forbidden in (
            ".flow_ipc.json",
            secret_hex,
            "SECRET_SERIAL_999",
            "eyJ.secret.jwt",
            "hdrsecret",
            "987654",
            "supersecret",
            "word",
            "XYZ123SECRET",
            "my spaced secret",
            "tok_secret_42",
            "digest_secret_99",
            "bareJwtSig99",
            "alice.test@example.com",
            "session=abc999",
            "private vpn endpoint leak",
            "private whatsapp crash",
            "private message from Mom",
            "account balance 999999999",
            "benign unrelated usb mouse",
        ):
            assert forbidden not in content, f"Sanitization leak! Found forbidden string {forbidden!r} in log!"

        # No leftover temp files in Download or RT_DIR
        leftovers = [p.name for p in dl_dir.iterdir() if p not in (out_path, out_path2)]
        assert not leftovers, f"Leftover temp files in Download: {leftovers}"
        rt_leftovers = [p.name for p in rt_dir.iterdir() if p.name.startswith(".exp_")]
        assert not rt_leftovers, f"Leftover temp files in RT_DIR: {rt_leftovers}"

        # Scenario 2: Missing state.json & failing dmesg/logcat must still produce sanitized fallback log
        (rt_dir / "state.json").unlink()
        (mock_bin / "dmesg").write_text("#!/system/bin/sh\nexit 1\n", encoding="utf-8")
        (mock_bin / "logcat").write_text("#!/system/bin/sh\nexit 1\n", encoding="utf-8")
        dl_dir2 = tmp / "Download2"
        dl_dir2.mkdir()
        exp_mocked2 = fn_exp.replace('"/sdcard/Download"', f'"{dl_dir2}"')
        script2 = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
MODDIR="{mod_dir}"
RT_DIR="{rt_dir}"
DATA_DIR="{data_dir}"
CONF="{conf}"
PID_FILE="{tmp}/flow_engined.pid"
DEVICE_NAME="miatoll"
SDK_INT="36"
ensure_runtime_files() {{ :; }}
cmd_status() {{ printf '{{"ok":true,"version":"v2.5.9","fallback":true}}\\n'; }}
{fn_esc}
{fn_san}
{exp_mocked2}
cmd_export_error_log
"""
        res2 = subprocess.run([sh_bin, "-c", script2], capture_output=True, text=True, check=True)
        payload2 = json.loads(res2.stdout.strip())
        assert payload2["ok"] is True
        assert payload2["dmesg_lines"] == 0 and payload2["logcat_lines"] == 0
        c2 = Path(payload2["path"]).read_text(encoding="utf-8")
        assert '"fallback":true' in c2
        assert "(no matching dmesg entries or dmesg unavailable)" in c2
        assert "(no matching logcat entries or logcat unavailable)" in c2

    print("PASS: test_export_error_log_and_sanitization")


def test_webui_structure_charging_4cards_gamebooster_and_update_banner() -> None:
    html = WEBROOT_HTML.read_text(encoding="utf-8")
    parser = SimpleDomParser()
    parser.feed(html)
    assert not parser.dup_ids, f"Duplicate HTML IDs detected: {parser.dup_ids}"

    def desc_ids(node: DomNode) -> set:
        return {d.id for d in node.iter_descendants() if d.id}

    # 1. Auto-Bypass in Games moved to Game Booster (#perf-gb -> #col-gb) and removed from #pwr-charge
    perf_gb = parser.by_id["perf-gb"]
    col_gb = parser.by_id["col-gb"]
    pwr_charge = parser.by_id["pwr-charge"]
    assert "chk-auto-bypass" in desc_ids(col_gb), "#chk-auto-bypass must be inside Game Booster (#col-gb)"
    assert "gb-auto-bypass-unavail" in desc_ids(perf_gb), "Missing hardware-unsupported hint in Game Booster"
    assert "chk-auto-bypass" not in desc_ids(pwr_charge), "#chk-auto-bypass must be removed from #pwr-charge"

    # 2. Power > Charging reorganized into exactly 4 functional cards
    chg_cards = [ch for ch in pwr_charge.children if ch.tag == "div" and "card" in ch.classes]
    assert [c.id for c in chg_cards] == [
        "card-bypass",
        "card-chg-limit",
        "card-chg-speed",
        "card-thermal-safety",
    ], f"Expected 4 charging cards in order, got {[c.id for c in chg_cards]}"

    bypass_ids = desc_ids(chg_cards[0])
    for req in ("chk-bypass", "chg-bypass-state", "chg-bypass-ma", "btn-test-bypass", "chk-bypass-autooff", "chk-bypass-notify"):
        assert req in bypass_ids, f"Missing {req} inside #card-bypass"
    assert "checked" in parser.by_id["chk-bypass-autooff"].attrs, "#chk-bypass-autooff should default checked in HTML"

    limit_ids = desc_ids(chg_cards[1])
    for req in ("chk-chg-limit", "col-chg-limit", "rng-lim-stop", "rng-lim-res", "btn-full-once", "chk-chg-lim-notif", "chk-chg-full-notif"):
        assert req in limit_ids, f"Missing {req} inside #card-chg-limit"

    speed_ids = desc_ids(chg_cards[2])
    assert "chg-speed-seg" in speed_ids

    therm_ids = desc_ids(chg_cards[3])
    for req in ("chk-tguard", "col-tguard", "rng-tguard", "chk-twarn", "col-twarn", "rng-twarn"):
        assert req in therm_ids, f"Missing {req} inside #card-thermal-safety"

    # 3. Non-intrusive top Update Banner + Modals + Settings controls + Export Error Log button
    upd_banner = parser.by_id["update-banner"]
    assert "hidden" in upd_banner.classes, "#update-banner must start hidden"
    for req in ("upd-banner-ver", "btn-upd-info", "btn-upd-action", "btn-upd-dismiss"):
        assert req in desc_ids(upd_banner), f"Missing {req} in #update-banner"

    for mid, reqs in (
        ("update-changelog-modal", ("upd-cl-title", "upd-cl-body", "btn-close-upd-cl", "btn-upd-cl-close", "btn-upd-cl-go")),
        ("update-action-modal", ("upd-act-cur", "upd-act-new", "btn-upd-download", "btn-upd-release", "btn-close-upd-act")),
        ("settings-modal", ("chk-auto-update", "btn-check-update", "upd-check-status", "btn-copy-diag", "btn-export-log", "diag-log-result")),
    ):
        modal = parser.by_id[mid]
        assert "hidden" in modal.classes, f"#{mid} must start hidden"
        mids = desc_ids(modal)
        for req in reqs:
            assert req in mids, f"Missing {req} in #{mid}"

    # 4. i18n EN & ID 100% parity + every HTML data-i18n key exists in both EN and ID
    i18n_src = WEBROOT_I18N_JS.read_text(encoding="utf-8")
    en_keys, en_dups, id_keys, id_dups = parse_i18n_sections(i18n_src)
    assert not en_dups, f"Duplicate EN i18n keys: {en_dups}"
    assert not id_dups, f"Duplicate ID i18n keys: {id_dups}"
    assert en_keys == id_keys, f"EN/ID i18n mismatch: EN-ID={en_keys - id_keys}, ID-EN={id_keys - en_keys}"
    missing_html_keys = parser.i18n_keys - en_keys
    assert not missing_html_keys, f"HTML data-i18n keys missing from i18n.js: {missing_html_keys}"

    # 5. JS & CSS structural invariants
    app_js = WEBROOT_APP_JS.read_text(encoding="utf-8")
    assert 'const APP_VERSION_STR = "v2.5.9";' in app_js
    assert "const APP_VERSION_CODE = 259;" in app_js
    assert "setInterval(" not in app_js, "app.js must not use background setInterval polling"
    m_ttl = re.search(r"UPDATE_CACHE_TTL_MS\s*=\s*(\d+)\s*\*\s*3600\s*\*\s*1000", app_js)
    assert m_ttl and 12 <= int(m_ttl.group(1)) <= 24, "UPDATE_CACHE_TTL_MS must be 12-24h"
    m_tmo = re.search(r"UPDATE_FETCH_TIMEOUT_MS\s*=\s*(\d+)", app_js)
    assert m_tmo and 3000 <= int(m_tmo.group(1)) <= 5000, "UPDATE_FETCH_TIMEOUT_MS must be 3-5s"
    assert 'zipUrl.startsWith("https://github.com/bagaasadit/Flow-Engine/")' in app_js
    assert 'rawCl.startsWith("https://raw.githubusercontent.com/bagaasadit/Flow-Engine/")' in app_js
    assert 'rawCl.startsWith("https://github.com/bagaasadit/Flow-Engine/")' not in app_js, (
        "validateUpdatePayload must not accept non-raw github.com HTML URLs for changelog fetch()"
    )
    assert "timeoutPromise.catch(() => {});" in app_js, "fetchTextWithTimeout must guard timeoutPromise rejection"
    assert "return await Promise.race([textPromise, timeoutPromise]);" in app_js, (
        "fetchTextWithTimeout must race resp.text() body transfer inside timeout"
    )
    assert "updateCheckPendingManual" in app_js and "updateCheckPromise" in app_js, (
        "checkAppUpdate must promote in-flight auto-check when manual Check for Updates is clicked"
    )
    assert "updateClSeq" in app_js, "openUpdateChangelogModal must guard against stale async renders"
    assert r"/\*\*((?:(?!\*\*).)+)\*\*/g" in app_js, "formatChangelogInline must allow single * inside bold spans"
    assert 'cfg.bypass_auto_off_unplug ?? 1' in app_js
    assert '"gb-auto-bypass-unavail"' in app_js
    assert 'ctl("export_error_log")' in app_js
    assert '"update-action-modal"' in app_js and '"update-changelog-modal"' in app_js

    style_css = WEBROOT_CSS.read_text(encoding="utf-8")
    assert ".upd-txt > span:last-child" in style_css, "Missing flex child ellipsis rule for narrow viewports"
    assert ".upd-changelog-body li.upd-sub-li" in style_css, "Missing nested changelog bullet style"
    assert re.search(
        r"\.result-banner\s+strong\s*\{[^}]*display\s*:\s*block\b[^}]*margin-bottom\s*:\s*2px\b[^}]*\}",
        style_css,
        flags=re.DOTALL,
    ), "Missing .result-banner strong { display: block; margin-bottom: 2px; } rule in webroot/style.css"

    # Verify every static $("...") call in app.js refers to an ID in index.html or dynamic templates
    known_ids = set(parser.by_id.keys()) | set(re.findall(r'\bid="([a-zA-Z0-9_-]+)"', app_js))
    for m_id in re.finditer(r'\$\("([a-zA-Z0-9_-]+)"\)', app_js):
        ref_id = m_id.group(1)
        assert ref_id in known_ids, f'app.js references missing HTML id "{ref_id}"'

    # Balanced JS & CSS delimiter checks
    for asset in (WEBROOT_APP_JS, WEBROOT_I18N_JS, WEBROOT_CSS):
        check_js_balanced_delimiters(asset)

    print("PASS: test_webui_structure_charging_4cards_gamebooster_and_update_banner")


def test_docs_version_parity_and_zip_artifact() -> None:
    readme = README_MD.read_text(encoding="utf-8")
    for needle in ("Do NOT stack Flow Engine", "Project Raco", "Encore", "ACC", "AdAway", "Bindhosts", "raw.githubusercontent.com"):
        assert needle in readme, f"README.md missing expected detail: {needle!r}"
    manifest = (ROOT / "app_src" / "AndroidManifest.xml").read_text(encoding="utf-8")
    assert "raw.githubusercontent.com" in manifest and "127.0.0.1" in manifest, (
        "AndroidManifest.xml INTERNET comment must transparently note both 127.0.0.1 IPC and raw.githubusercontent.com update check"
    )

    changelog = CHANGELOG_MD.read_text(encoding="utf-8")
    assert changelog.startswith("# Changelog\n\n## v2.5.9\n"), "CHANGELOG.md must start with ## v2.5.9"

    # Run build_zip.py's authoritative verify_version_parity()
    sys.path.insert(0, str(ROOT))
    import build_zip

    ver, ver_name, ver_code = build_zip.read_module_version()
    assert (ver, ver_name, ver_code) == ("v2.5.9", "2.5.9", "259")
    build_zip.verify_version_parity(ver, ver_name, ver_code)

    zip_path = ROOT / f"Flow-Engine-{ver}.zip"
    assert zip_path.exists() and zip_path.stat().st_size > 100000, f"Missing built ZIP: {zip_path}"
    zip_bytes = zip_path.read_bytes()
    zip_sha = hashlib.sha256(zip_bytes).hexdigest()
    assert zip_sha in readme, f"README.md SHA-256 mismatch: expected {zip_sha}"
    assert f"{len(zip_bytes):,} bytes" in readme, f"README.md size mismatch: expected {len(zip_bytes):,} bytes"
    with zipfile.ZipFile(zip_path, "r") as zf:
        names = set(zf.namelist())
        for req in build_zip.INCLUDE_PATHS:
            assert req in names, f"ZIP missing {req}"
            assert zf.read(req) == (ROOT / req).read_bytes(), f"ZIP entry {req} out of sync with workspace"
        for exe in build_zip.EXEC_FILES:
            info = zf.getinfo(exe)
            mode = (info.external_attr >> 16) & 0o777
            assert mode == 0o755, f"Expected 0755 on {exe}, got {oct(mode)}"
        # Banking-safety: ZERO /system or /product entries inside the packaged module ZIP
        bad_mounts = [n for n in names if n.startswith("system/") or n.startswith("product/")]
        assert not bad_mounts, f"Forbidden /system or /product entries in ZIP: {bad_mounts}"
        # Verify packaged Companion APK embeds ALL exact workspace webroot/* assets
        import io
        with zipfile.ZipFile(io.BytesIO(zf.read("app/Flow.apk")), "r") as apk_zf:
            for fn in ("index.html", "style.css", "i18n.js", "app.js", "icon.png"):
                assert apk_zf.read(f"assets/webroot/{fn}") == (ROOT / "webroot" / fn).read_bytes(), (
                    f"Flow.apk assets/webroot/{fn} is out of sync with webroot/{fn}"
                )
        # Verify FlowOverlay compiled into bin/flow_notify.dex inside ZIP
        dex_bytes = zf.read("bin/flow_notify.dex")
        assert b"LFlowOverlay;" in dex_bytes, "FlowOverlay class missing from packaged bin/flow_notify.dex"

    # Verify synced Download copy exists and matches SHA-256 byte-for-byte
    dl_zip = Path(f"/storage/emulated/0/Download/Flow-Engine-{ver}.zip")
    if dl_zip.exists():
        assert hashlib.sha256(dl_zip.read_bytes()).hexdigest() == zip_sha, (
            f"Download copy SHA-256 mismatch: {dl_zip}"
        )

    print("PASS: test_docs_version_parity_and_zip_artifact")


def test_fabricated_overlays_and_zero_system_mount() -> None:
    cust_src = (ROOT / "customize.sh").read_text(encoding="utf-8")
    assert re.search(r"^SKIPMOUNT=true$", cust_src, flags=re.MULTILINE), (
        "customize.sh must set SKIPMOUNT=true so root manager/NoMount never hijacks /system or /product"
    )
    fo_src = (ROOT / "src" / "FlowOverlay.java").read_text(encoding="utf-8")
    for needle in (
        "android:dimen/config_scrollFriction",
        "android:dimen/config_viewMaxFlingVelocity",
        "android:dimen/config_viewConfigurationTouchSlop",
        "0.0022f", "26000", "0.0055f", "18000", "0.0086f", "14000", "0.032f", "8000",
        "encodeDipInt(4)",
        "aosp_scroll_long_glide", "aosp_scroll_smooth", "aosp_scroll_silky", "aosp_scroll_snappy",
        "aosp_touch_responsive",
        "unregisterFabricatedOverlay",
        "setHighestPriorityBestEffort",
    ):
        assert needle in fo_src, f"FlowOverlay.java missing expected symbol/constant: {needle!r}"

    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    uninst_src = (ROOT / "uninstall.sh").read_text(encoding="utf-8")
    assert "FlowOverlay cleanup" in uninst_src, "uninstall.sh must invoke FlowOverlay cleanup"
    assert "chmod 0444 /data/local/tmp/.flow_notify.dex" in uninst_src, (
        "uninstall.sh must stage flow_notify.dex as read-only 0444"
    )
    assert "if [ ! -r /data/local/tmp/.flow_notify.dex ]" not in uninst_src, (
        "uninstall.sh must overwrite stale pre-v2.5.9 .flow_notify.dex so FlowOverlay cleanup cannot fail"
    )
    for ov in (
        "android:aosp_scroll_long_glide",
        "android:aosp_scroll_smooth",
        "android:aosp_scroll_silky",
        "android:aosp_scroll_snappy",
        "android:aosp_touch_responsive",
        "com.flow.engine.overlay.scroll.long_glide",
        "com.flow.engine.overlay.touch.responsive",
    ):
        assert ov in uninst_src, f"uninstall.sh missing overlay cleanup for {ov}"

    fn_leg = extract_sh_fn(ctl_src, "_disable_legacy_scroll_overlays")
    fn_sc = extract_sh_fn(ctl_src, "apply_scroll_overlay")
    fn_tc = extract_sh_fn(ctl_src, "apply_touch_overlay")
    fn_esc = extract_sh_fn(ctl_src, "json_esc")
    fn_rom = extract_sh_fn(ctl_src, "apply_rom_key")
    fn_set = extract_sh_fn(ctl_src, "cmd_set_conf")

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_ov_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        ov_state = tmp / "ov_list.txt"
        cmd_log = tmp / "cmd.log"
        app_log = tmp / "app.log"
        app_rc = tmp / "app_rc"
        app_rc.write_text("0\n", encoding="utf-8")
        (mock_bin / "cmd").write_text(
            f"""#!/system/bin/sh
if [ "$1" = "overlay" ] && [ "$2" = "list" ]; then
    cat "{ov_state}" 2>/dev/null || true
    exit 0
fi
printf "CMD:%s\\n" "$*" >> "{cmd_log}"
exit 0
""",
            encoding="utf-8",
        )
        fake_app = mock_bin / "fake_app_proc"
        fake_app.write_text(
            f'#!/system/bin/sh\nprintf "APP:%s\\n" "$*" >> "{app_log}"\nexit "$(cat "{app_rc}" 2>/dev/null || echo 0)"\n',
            encoding="utf-8",
        )
        os.chmod(mock_bin / "cmd", 0o755)
        os.chmod(fake_app, 0o755)

        conf_f = tmp / "config.conf"
        conf_f.write_text("scroll_mode=stock\ntouch_slop_mode=stock\n", encoding="utf-8")

        script = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
APP_PROC="{fake_app}"
STAGE_DEX="/tmp/fake.dex"
PENDING_OV="{tmp}/pending_ov"
CONF="{conf_f}"
stage_notify_dex() {{ return 0; }}
get_conf() {{ awk -F= -v k="$1" '$1==k{{v=$2}} END{{print (v!=""?v:"'"$2"'")}}' "$CONF"; }}
put_conf() {{
    awk -F= -v k="$1" -v v="$2" 'BEGIN{{f=0}} $1==k{{print k"="v; f=1; next}} {{print}} END{{if(!f) print k"="v}}' "$CONF" > "$CONF.tmp" && mv -f "$CONF.tmp" "$CONF"
}}
{fn_esc}
{fn_leg}
{fn_sc}
{fn_tc}
{fn_rom}
{fn_set}

# 1. Stock fast-path: empty overlay list -> zero FlowOverlay spawn, returns false
: > "{ov_state}"
R1="$(apply_scroll_overlay stock)"
R2="$(apply_touch_overlay stock)"
printf 'R1=%s R2=%s\\n' "$R1" "$R2"

# 2. Legacy enabled + apply silky -> disables legacy AND calls FlowOverlay scroll silky
printf '[x] com.flow.engine.overlay.scroll.smooth\\n[x] com.flow.engine.overlay.touch.responsive\\n' > "{ov_state}"
R3="$(apply_scroll_overlay silky)"
R4="$(apply_touch_overlay responsive)"
printf 'R3=%s R4=%s\\n' "$R3" "$R4"

# 3. Already active silky & responsive -> idempotent no-op (zero extra FlowOverlay calls)
printf '[x] android:aosp_scroll_silky\\n[x] android:aosp_touch_responsive\\n' > "{ov_state}"
R5="$(apply_scroll_overlay silky)"
R6="$(apply_touch_overlay responsive)"
printf 'R5=%s R6=%s\\n' "$R5" "$R6"

# 3b. Active silky + stale disabled smooth -> must NOT skip cleanup, must call FlowOverlay scroll silky
printf '[x] android:aosp_scroll_silky\\n[ ] android:aosp_scroll_smooth\\n[x] android:aosp_touch_responsive\\n' > "{ov_state}"
R5B="$(apply_scroll_overlay silky)"
printf 'R5B=%s\\n' "$R5B"

# 4. Reset back to stock when fabricated overlays exist -> calls FlowOverlay scroll/touch stock
R7="$(apply_scroll_overlay stock)"
R8="$(apply_touch_overlay stock)"
printf 'R7=%s R8=%s\\n' "$R7" "$R8"

# 5. FlowOverlay failure -> cmd_set_conf rolls back config and returns overlay_apply_failed
: > "{ov_state}"
printf '1\\n' > "{app_rc}"
OUT_FAIL_SC="$(cmd_set_conf scroll_mode silky)"; RC_FAIL_SC=$?
OUT_FAIL_TC="$(cmd_set_conf touch_slop_mode responsive)"; RC_FAIL_TC=$?
printf 'FAIL_SC=%d|%s|%s\\n' "$RC_FAIL_SC" "$OUT_FAIL_SC" "$(get_conf scroll_mode stock)"
printf 'FAIL_TC=%d|%s|%s\\n' "$RC_FAIL_TC" "$OUT_FAIL_TC" "$(get_conf touch_slop_mode stock)"
"""
        res = subprocess.run([sh_bin, "-c", script], capture_output=True, text=True, check=True)
        kv = {}
        for line in res.stdout.splitlines():
            if line.startswith(("FAIL_SC=", "FAIL_TC=")):
                k, v = line.split("=", 1)
                kv[k] = v
            else:
                assert "true" not in line, f"Fabricated overlays must never return pending_reboot=true: {line}"
        cmd_calls = cmd_log.read_text(encoding="utf-8").splitlines() if cmd_log.exists() else []
        app_calls = app_log.read_text(encoding="utf-8").splitlines() if app_log.exists() else []
        assert cmd_calls == [
            "CMD:overlay disable com.flow.engine.overlay.scroll.smooth",
            "CMD:overlay disable com.flow.engine.overlay.touch.responsive",
        ], f"Unexpected legacy disable calls: {cmd_calls}"
        assert app_calls == [
            "APP:/system/bin FlowOverlay scroll silky",
            "APP:/system/bin FlowOverlay touch responsive",
            "APP:/system/bin FlowOverlay scroll silky",
            "APP:/system/bin FlowOverlay scroll stock",
            "APP:/system/bin FlowOverlay touch stock",
            "APP:/system/bin FlowOverlay scroll silky",
            "APP:/system/bin FlowOverlay touch responsive",
        ], f"Unexpected FlowOverlay calls: {app_calls}"
        rc_sc, js_sc, val_sc = kv["FAIL_SC"].split("|", 2)
        rc_tc, js_tc, val_tc = kv["FAIL_TC"].split("|", 2)
        assert rc_sc == "1" and json.loads(js_sc) == {"ok": False, "err": "overlay_apply_failed", "key": "scroll_mode"}
        assert val_sc == "stock", f"scroll_mode was not rolled back on overlay failure: {val_sc}"
        assert rc_tc == "1" and json.loads(js_tc) == {"ok": False, "err": "overlay_apply_failed", "key": "touch_slop_mode"}
        assert val_tc == "stock", f"touch_slop_mode was not rolled back on overlay failure: {val_tc}"

        # 6. Verify uninstall.sh DEX staging replaces stale 0444 pre-v2.5.9 DEX with current 0444 DEX
        m_udex = re.search(
            r'if \[ -r "\$MODDIR/bin/flow_notify\.dex" \]; then.*?fi',
            uninst_src,
            flags=re.DOTALL,
        )
        assert m_udex, "Missing unconditional flow_notify.dex staging block in uninstall.sh"
        mod_fake = tmp / "mod_uninst"
        (mod_fake / "bin").mkdir(parents=True)
        (mod_fake / "bin" / "flow_notify.dex").write_bytes(b"NEW_DEX_WITH_FLOW_OVERLAY")
        stale_dex = tmp / ".flow_notify.dex"
        stale_dex.write_bytes(b"STALE_V258_DEX")
        os.chmod(stale_dex, 0o444)
        udex_blk = m_udex.group(0).replace("/data/local/tmp/.flow_notify.dex", str(stale_dex))
        subprocess.run([sh_bin, "-c", f'MODDIR="{mod_fake}"\n{udex_blk}'], check=True)
        assert stale_dex.read_bytes() == b"NEW_DEX_WITH_FLOW_OVERLAY", "uninstall.sh failed to replace stale DEX"
        assert (stale_dex.stat().st_mode & 0o777) == 0o444, f"Expected 0444 DEX mode, got {oct(stale_dex.stat().st_mode & 0o777)}"

        # 7. Verify stage_notify_dex() replaces stale newer-mtime DEX and keeps inode when identical
        fn_stage_dex = extract_sh_fn(ctl_src, "stage_notify_dex")
        src_dex = tmp / "src_notify.dex"
        dst_dex = tmp / "stage_notify.dex"
        src_dex.write_bytes(b"NEW_DEX_WITH_FLOW_OVERLAY")
        dst_dex.write_bytes(b"STALE_V258_DEX")
        os.chmod(dst_dex, 0o444)
        newer_ts = src_dex.stat().st_mtime + 3600
        os.utime(dst_dex, (newer_ts, newer_ts))
        stage_script = f"""#!/system/bin/sh
NOTIFY_DEX="{src_dex}"
STAGE_DEX="{dst_dex}"
{fn_stage_dex}
stage_notify_dex
"""
        subprocess.run([sh_bin, "-c", stage_script], check=True)
        assert dst_dex.read_bytes() == b"NEW_DEX_WITH_FLOW_OVERLAY", "stage_notify_dex failed to replace stale newer-mtime DEX"
        assert (dst_dex.stat().st_mode & 0o777) == 0o444, f"Expected 0444 staged DEX mode, got {oct(dst_dex.stat().st_mode & 0o777)}"
        ino_staged = dst_dex.stat().st_ino
        subprocess.run([sh_bin, "-c", stage_script], check=True)
        assert dst_dex.stat().st_ino == ino_staged, "stage_notify_dex rewrote identical staged DEX"

    print("PASS: test_fabricated_overlays_and_zero_system_mount")


def test_banking_safe_adblock_susfs_and_fallback() -> None:
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fns = [
        extract_sh_fn(ctl_src, name)
        for name in (
            "json_esc",
            "adblock_ensure_files",
            "adblock_build_hosts",
            "_adblock_mounts_file",
            "_adblock_is_mounted",
            "_adblock_susfs_run",
            "_adblock_has_susfs_redirect",
            "_adblock_file_ino",
            "_adblock_is_active",
            "_adblock_backend_name",
            "_adblock_stock_hosts_dump",
            "_adblock_write_live_inplace",
            "_adblock_umount_hosts",
            "_adblock_clear_umount_config",
            "_adblock_disable_locked",
            "_adblock_apply_locked",
            "cmd_adblock_state",
        )
    ]

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_adb_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        adb_dir = tmp / "adb_flow"
        live_dir = tmp / "misc_net"
        live_dir.mkdir()
        rt_dir = tmp / "rt"
        rt_dir.mkdir()
        mod_dir = tmp / "mod"
        (mod_dir / "config").mkdir(parents=True)
        (mod_dir / "config" / "adblock_base.hosts").write_text(
            "0.0.0.0 ads.example.com\n0.0.0.0 tracker.example.com\n", encoding="utf-8"
        )

        susfs_mode = tmp / "susfs_mode"
        susfs_log = tmp / "susfs.log"
        mount_log = tmp / "mount.log"
        ksud_log = tmp / "ksud.log"
        fake_mounts = tmp / "mounts"
        fake_mounts.write_text("", encoding="utf-8")
        conf = tmp / "config.conf"
        conf.write_text("adblock_enabled=1\n", encoding="utf-8")

        (mock_bin / "ksu_susfs").write_text(
            f"""#!/system/bin/sh
if [ "$1" = "show" ] && [ "$2" = "enabled_features" ]; then
    [ "$(cat "{susfs_mode}" 2>/dev/null)" = "on" ] && echo "CONFIG_KSU_SUSFS_OPEN_REDIRECT"
    exit 0
fi
printf "SUSFS:%s\\n" "$*" >> "{susfs_log}"
exit 0
""",
            encoding="utf-8",
        )
        (mock_bin / "ksud").write_text(
            f"""#!/system/bin/sh
if [ "$1" = "susfs" ]; then
    shift
    if [ "$1" = "show" ] && [ "$2" = "enabled_features" ]; then
        [ "$(cat "{susfs_mode}" 2>/dev/null)" = "ksud_on" ] && echo "CONFIG_KSU_SUSFS_OPEN_REDIRECT"
        exit 0
    fi
    printf "KSUD_SUSFS:%s\\n" "$*" >> "{susfs_log}"
    exit 0
fi
if [ "$1" = "umount-config" ] && [ "$2" = "list" ]; then
    echo "[]"
    exit 0
fi
if [ "$1" = "kernel" ] && [ "$2" = "umount" ] && [ "$3" = "list" ]; then
    echo "[]"
    exit 0
fi
printf "KSUD:%s\\n" "$*" >> "{ksud_log}"
exit 0
""",
            encoding="utf-8",
        )
        (mock_bin / "nsenter").write_text(
            f"""#!/system/bin/sh
while [ $# -gt 0 ]; do
    case "$1" in
        --) shift; break ;;
        *) shift ;;
    esac
done
exec "$@"
""",
            encoding="utf-8",
        )
        (mock_bin / "mount").write_text(
            f"""#!/system/bin/sh
printf "MOUNT:%s\\n" "$*" >> "{mount_log}"
printf 'tmpfs /system/etc/hosts tmpfs rw 0 0\\n' > "{fake_mounts}"
exit 0
""",
            encoding="utf-8",
        )
        (mock_bin / "umount").write_text(
            f"""#!/system/bin/sh
printf "UMOUNT:%s\\n" "$*" >> "{mount_log}"
: > "{fake_mounts}"
exit 0
""",
            encoding="utf-8",
        )
        for stub in ("chown", "chcon", "restorecon"):
            (mock_bin / stub).write_text("#!/system/bin/sh\nexit 0\n", encoding="utf-8")
        for tool in ("ksu_susfs", "ksud", "nsenter", "mount", "umount", "chown", "chcon", "restorecon"):
            os.chmod(mock_bin / tool, 0o755)

        patched_fns = "\n".join(fns).replace('"/proc/1/mounts"', f'"{fake_mounts}"').replace('"/proc/mounts"', f'"{fake_mounts}"')
        live_hosts = live_dir / "hosts_cache"
        script = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
MODDIR="{mod_dir}"
RT_DIR="{rt_dir}"
ADB_DIR="{adb_dir}"
ADB_BASE="{adb_dir}/base.hosts"
ADB_WL="{adb_dir}/whitelist.txt"
ADB_HOSTS="{adb_dir}/hosts"
ADB_META="{adb_dir}/meta.txt"
ADB_UMOUNT_MARK="{adb_dir}/umount_managed"
ADB_KUMOUNT_MARK="{rt_dir}/adblock_kumount.managed"
ADB_LIVE_DIR="{live_dir}"
ADB_LIVE_HOSTS="{live_hosts}"
ADB_SUSFS_MARK="{rt_dir}/adblock_susfs.active"
ADB_SUSFS_REG="{rt_dir}/adblock_susfs.registered"
CONF="{conf}"
get_conf() {{ awk -F= -v k="$1" '$1==k{{v=$2}} END{{print (v!=""?v:"'"$2"'")}}' "$CONF"; }}
{patched_fns}

# === TIER 1: SUSFS OPEN_REDIRECT ===
printf 'on' > "{susfs_mode}"
printf 'adblock_enabled=1\\n' > "$CONF"
T1_ON="$(_adblock_apply_locked)"
INO1="$(stat -c '%i' "$ADB_LIVE_HOSTS")"
T1_ST1="$(cmd_adblock_state)"
# Whitelist update & re-apply MUST keep same inode & avoid duplicate add_open_redirect
printf 'ads.example.com\\n' > "$ADB_WL"
T1_RE="$(_adblock_apply_locked)"
INO2="$(stat -c '%i' "$ADB_LIVE_HOSTS")"
# Toggle OFF once, then OFF twice -> must preserve inode & fill stock localhost (NEVER unlink while registered)
printf 'adblock_enabled=0\\n' > "$CONF"
T1_OFF1="$(_adblock_apply_locked)"
T1_OFF2="$(_adblock_apply_locked)"
INO3="$(stat -c '%i' "$ADB_LIVE_HOSTS")"
T1_ST2="$(cmd_adblock_state)"
OFF_BODY="$(cat "$ADB_LIVE_HOSTS")"
printf 'T1_ON=%s\\nT1_ST1=%s\\nT1_RE=%s\\nT1_OFF1=%s\\nT1_OFF2=%s\\nT1_ST2=%s\\nINOS=%s:%s:%s\\nOFF_HAS_AD=%s\\nOFF_HAS_LOCAL=%s\\n' \
    "$T1_ON" "$T1_ST1" "$T1_RE" "$T1_OFF1" "$T1_OFF2" "$T1_ST2" "$INO1" "$INO2" "$INO3" \
    "$(printf '%s' "$OFF_BODY" | grep -c 'tracker.example.com')" \
    "$(printf '%s' "$OFF_BODY" | grep -c 'localhost')"

# === TIER 1B: Integrated `ksud susfs` when standalone `ksu_susfs` is absent ===
rm -f "{mock_bin}/ksu_susfs" "$ADB_SUSFS_REG" "$ADB_SUSFS_MARK" "$ADB_LIVE_HOSTS"
printf 'ksud_on' > "{susfs_mode}"
printf 'adblock_enabled=1\\n' > "$CONF"
T1B_ON="$(_adblock_apply_locked)"
printf 'T1B_ON=%s\\n' "$T1B_ON"

# === TIER 2: NON-SUSFS FALLBACK (staged in misc_net, NEVER adb_flow, + live & persistent ksud umount) ===
rm -f "$ADB_SUSFS_REG" "$ADB_SUSFS_MARK" "$ADB_LIVE_HOSTS"
printf 'off' > "{susfs_mode}"
printf 'adblock_enabled=1\\n' > "$CONF"
T2_ON="$(_adblock_apply_locked)"
T2_ST1="$(cmd_adblock_state)"
printf 'adblock_enabled=0\\n' > "$CONF"
T2_OFF="$(_adblock_apply_locked)"
LIVE_EXISTS_AFTER_T2_OFF="no"
[ -e "$ADB_LIVE_HOSTS" ] && LIVE_EXISTS_AFTER_T2_OFF="yes"
printf 'T2_ON=%s\\nT2_ST1=%s\\nT2_OFF=%s\\nLIVE_EXISTS=%s\\n' "$T2_ON" "$T2_ST1" "$T2_OFF" "$LIVE_EXISTS_AFTER_T2_OFF"
"""
        res = subprocess.run([sh_bin, "-c", script], capture_output=True, text=True, check=True)
        kv = dict(ln.split("=", 1) for ln in res.stdout.splitlines() if "=" in ln)

        # Tier 1 assertions
        assert json.loads(kv["T1_ON"]) == {"ok": True, "enabled": True, "mounted": True, "backend": "susfs_redirect"}
        assert json.loads(kv["T1_ST1"])["backend"] == "susfs_redirect"
        assert json.loads(kv["T1_ST1"])["mounted"] is True
        assert json.loads(kv["T1_RE"])["backend"] == "susfs_redirect"
        assert json.loads(kv["T1_OFF1"]) == {"ok": True, "enabled": False, "mounted": False, "backend": "none"}
        assert json.loads(kv["T1_OFF2"]) == {"ok": True, "enabled": False, "mounted": False, "backend": "none"}
        assert json.loads(kv["T1_ST2"])["mounted"] is False
        inos = kv["INOS"].split(":")
        assert len(set(inos)) == 1 and inos[0].isdigit(), f"Inode changed across in-place updates: {inos}"
        assert kv["OFF_HAS_AD"] == "0" and int(kv["OFF_HAS_LOCAL"]) >= 1
        susfs_calls = susfs_log.read_text(encoding="utf-8").splitlines()
        assert susfs_calls == [
            f"SUSFS:add_open_redirect /system/etc/hosts {live_hosts} 1",
            f"SUSFS:add_open_redirect /system/etc/hosts {live_hosts} 1",
            f"KSUD_SUSFS:add_open_redirect /system/etc/hosts {live_hosts} 1",
        ], f"Expected re-registered ksu_susfs (T1_ON + T1_RE) + ksud susfs add_open_redirect with uid_scheme=1, got {susfs_calls}"
        assert json.loads(kv["T1B_ON"]) == {"ok": True, "enabled": True, "mounted": True, "backend": "susfs_redirect"}

        # Tier 2 assertions
        assert json.loads(kv["T2_ON"]) == {"ok": True, "enabled": True, "mounted": True, "backend": "bind_umount"}
        assert json.loads(kv["T2_ST1"])["backend"] == "bind_umount"
        assert json.loads(kv["T2_OFF"]) == {"ok": True, "enabled": False, "mounted": False, "backend": "none"}
        assert kv["LIVE_EXISTS"] == "no", "Non-SUSFS disable must delete live hosts_cache"
        mount_calls = mount_log.read_text(encoding="utf-8").splitlines()
        assert mount_calls == [
            f"MOUNT:--bind {live_hosts} /system/etc/hosts",
            "UMOUNT:-l /system/etc/hosts",
        ], f"Tier 2 mount must stage from misc_net (never adb_flow): {mount_calls}"
        ksud_calls = ksud_log.read_text(encoding="utf-8").splitlines()
        assert ksud_calls == [
            "KSUD:umount-config add -f 2 /system/etc/hosts",
            "KSUD:kernel umount add -f 2 /system/etc/hosts",
            "KSUD:kernel umount del /system/etc/hosts",
            "KSUD:umount-config del /system/etc/hosts",
        ], f"Unexpected ksud umount calls: {ksud_calls}"

    # Execute uninstall.sh's actual Adblock cleanup block for both reboot (zero-trace delete) and live (in-place stock restore)
    uninst_src = (ROOT / "uninstall.sh").read_text(encoding="utf-8")
    m_uadb = re.search(
        r"if \[ -f /dev/\.flow_engine_rt/adblock_kumount\.managed \].*?rm -f /data/misc/net/hosts_cache 2>/dev/null \|\| true\s*\n\s*fi\nfi",
        uninst_src,
        flags=re.DOTALL,
    )
    assert m_uadb, "Missing Adblock cleanup block in uninstall.sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_uadb_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        ksud_log = tmp / "u_ksud.log"
        (mock_bin / "ksud").write_text(f'#!/system/bin/sh\nprintf "%s\\n" "$*" >> "{ksud_log}"\nexit 0\n', encoding="utf-8")
        (mock_bin / "chcon").write_text("#!/system/bin/sh\nexit 0\n", encoding="utf-8")
        os.chmod(mock_bin / "ksud", 0o755)
        os.chmod(mock_bin / "chcon", 0o755)

        adb_um = tmp / "umount_managed"
        adb_kum = tmp / "adblock_kumount.managed"
        live_hc = tmp / "hosts_cache"
        sus_reg = tmp / "adblock_susfs.registered"
        blk = (
            m_uadb.group(0)
            .replace("/dev/.flow_engine_rt/adblock_kumount.managed", str(adb_kum))
            .replace("/data/adb/flow_engine/adblock/umount_managed", str(adb_um))
            .replace("/data/misc/net/hosts_cache", str(live_hc))
            .replace("/dev/.flow_engine_rt/adblock_susfs.registered", str(sus_reg))
        )

        # Case A: Live uninstall (adblock_susfs.registered exists) -> overwrite in-place preserving inode
        adb_um.write_text("", encoding="utf-8")
        adb_kum.write_text("", encoding="utf-8")
        live_hc.write_text("0.0.0.0 ad.blocked.test\n", encoding="utf-8")
        sus_reg.write_text("123\n", encoding="utf-8")
        ino_before = live_hc.stat().st_ino
        subprocess.run([sh_bin, "-c", f'export PATH="{mock_bin}:/system/bin"\n{blk}'], check=True)
        assert live_hc.exists(), "Live uninstall must not unlink hosts_cache while SUSFS open_redirect is active"
        assert live_hc.stat().st_ino == ino_before, "Live uninstall must preserve hosts_cache inode"
        hc_txt = live_hc.read_text(encoding="utf-8")
        assert "ad.blocked.test" not in hc_txt and "127.0.0.1" in hc_txt and "localhost" in hc_txt
        assert not adb_um.exists() and not adb_kum.exists()
        assert ksud_log.read_text(encoding="utf-8").splitlines() == [
            "kernel umount del /system/etc/hosts",
            "umount-config del /system/etc/hosts",
        ]

        # Case B: Reboot/post-fs-data uninstall (no adblock_susfs.registered) -> completely delete hosts_cache
        sus_reg.unlink()
        live_hc.write_text("0.0.0.0 ad.blocked.test\n", encoding="utf-8")
        subprocess.run([sh_bin, "-c", f'export PATH="{mock_bin}:/system/bin"\n{blk}'], check=True)
        assert not live_hc.exists(), "Post-fs-data uninstall must delete hosts_cache for zero trace"

    print("PASS: test_banking_safe_adblock_susfs_and_fallback")


def test_companion_app_rename_and_signing_cert() -> None:
    # 1. Zero legacy com.flow.monitor.ui outside explicit upgrade/uninstall cleanup & historical changelog
    scan_dirs = [ROOT / "app_src", ROOT / "src", ROOT / "webroot"]
    scan_files = [ROOT / "bin" / "flow_ctl.sh", ROOT / "tools" / "build_app.py", ROOT / "build_zip.py"]
    for sd in scan_dirs:
        for p in sd.rglob("*"):
            if p.is_file() and p.suffix in (".java", ".xml", ".c", ".js", ".html", ".css", ".sh", ".py"):
                assert "com.flow.monitor.ui" not in p.read_text(encoding="utf-8"), (
                    f"Legacy package com.flow.monitor.ui still present in {p.relative_to(ROOT)}"
                )
    for sf in scan_files:
        assert "com.flow.monitor.ui" not in sf.read_text(encoding="utf-8"), (
            f"Legacy package com.flow.monitor.ui still present in {sf.relative_to(ROOT)}"
        )

    # 2. Verify built app/Flow.apk manifest badging, authority, action, and neutral cert subject
    apk_path = ROOT / "app" / "Flow.apk"
    assert apk_path.exists(), f"Missing built APK: {apk_path}"
    assert not (ROOT / "app" / "FlowEngine.apk").exists(), "Legacy app/FlowEngine.apk should be removed"
    aapt2 = "/data/data/com.termux/files/usr/bin/aapt2"
    if not os.path.exists(aapt2):
        aapt2 = shutil.which("aapt2") or "aapt2"
    badging = subprocess.check_output([aapt2, "dump", "badging", str(apk_path)], text=True)
    assert "package: name='com.flow.app' versionCode='259' versionName='2.5.9'" in badging
    assert "application-label:'Flow'" in badging
    assert "launchable-activity: name='com.flow.app.MainActivity'  label='Flow'" in badging
    perms = re.findall(r"uses-permission: name='([^']+)'", badging)
    assert sorted(perms) == ["android.permission.INTERNET", "android.permission.POST_NOTIFICATIONS"], (
        f"Unexpected APK permissions: {perms}"
    )
    xmltree = subprocess.check_output([aapt2, "dump", "xmltree", str(apk_path), "--file", "AndroidManifest.xml"], text=True)
    assert "com.flow.app.fileprovider" in xmltree
    assert "com.flow.app.ACTION_HIBERNATE_NOW" in xmltree
    assert "com.flow.monitor.ui" not in xmltree

    cert_der = ROOT / "tools" / "keys" / "flow_app_v2.cert.der"
    assert cert_der.exists(), f"Missing neutral signing cert: {cert_der}"
    subj = subprocess.check_output(
        ["openssl", "x509", "-inform", "DER", "-in", str(cert_der), "-noout", "-subject"],
        text=True,
    )
    assert "CN=Flow" in subj and "FlowMonitorUI" not in subj and "FlowEngineApp" not in subj, (
        f"Unexpected signing cert subject: {subj!r}"
    )

    # 3. Execute uninstall.sh's multi-profile uninstall block for BOTH com.flow.app & legacy com.flow.monitor.ui
    uninst_src = (ROOT / "uninstall.sh").read_text(encoding="utf-8")
    m_upkg = re.search(
        r"for _upkg in com\.flow\.app com\.flow\.monitor\.ui; do.*?done\s*\n\s*done",
        uninst_src,
        flags=re.DOTALL,
    )
    assert m_upkg, "Missing dual-package uninstall loop in uninstall.sh"
    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_upkg_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        pm_log = tmp / "upm.log"
        (mock_bin / "pm").write_text(f'#!/system/bin/sh\nprintf "%s\\n" "$*" >> "{pm_log}"\nexit 0\n', encoding="utf-8")
        os.chmod(mock_bin / "pm", 0o755)
        ur = tmp / "user"
        udr = tmp / "user_de"
        (ur / "10" / "com.flow.app").mkdir(parents=True)
        (udr / "10" / "com.flow.app").mkdir(parents=True)
        (udr / "12" / "com.flow.monitor.ui").mkdir(parents=True)
        blk = m_upkg.group(0).replace("/data/user_de", str(udr)).replace("/data/user", str(ur))
        subprocess.run([sh_bin, "-c", f'export PATH="{mock_bin}:/system/bin"\n{blk}'], check=True)
        calls = pm_log.read_text(encoding="utf-8").splitlines()
        assert calls == [
            "uninstall --user 0 com.flow.app",
            "uninstall com.flow.app",
            "uninstall --user 10 com.flow.app",
            "uninstall --user 0 com.flow.monitor.ui",
            "uninstall com.flow.monitor.ui",
            "uninstall --user 12 com.flow.monitor.ui",
        ], f"Unexpected uninstall.sh pm calls: {calls}"

    print("PASS: test_companion_app_rename_and_signing_cert")


def test_normal_android_notifications_and_ui_copy() -> None:
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fns = [
        extract_sh_fn(ctl_src, name)
        for name in (
            "cmd_notify_saver",
            "cmd_notify_bypass",
            "cmd_notify_temp_warn",
            "cmd_notify_charge_alert",
        )
    ]
    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_notif_") as tmpdir:
        tmp = Path(tmpdir)
        log = tmp / "notifs.log"
        script = f"""#!/system/bin/sh
LANG_VAL="en"
get_conf() {{
    case "$1" in
        ui_lang) echo "$LANG_VAL" ;;
        charge_limit_stop) echo "80" ;;
        charge_temp_limit_c) echo "42" ;;
        *) echo "$2" ;;
    esac
}}
ensure_runtime_files() {{ :; }}
resolve_notif_click_target() {{ CLICK_PKG="com.flow.app"; CLICK_CLS="com.flow.app.MainActivity"; }}
post_ongoing_notif() {{ printf 'ONGOING|%s|%s\\n' "$1" "$2" >> "{log}"; }}
post_saver_notif() {{ printf 'SAVER|%s|%s\\n' "$1" "$2" >> "{log}"; }}
send_companion_alert() {{ printf 'ALERT:%s|%s|%s\\n' "$1" "$2" "$3" >> "{log}"; return 0; }}
{chr(10).join(fns)}

for L in en id; do
    LANG_VAL="$L"
    printf '===LANG:%s===\\n' "$L" >> "{log}"
    cmd_notify_charge_alert limit 80 0 80 >/dev/null
    cmd_notify_bypass limit 80 >/dev/null
    cmd_notify_bypass active 65 >/dev/null
    cmd_notify_bypass game 65 >/dev/null
    cmd_notify_charge_alert full 100 0 80 >/dev/null
    cmd_notify_temp_warn alert 44.5 52.0 43 >/dev/null
    cmd_notify_charge_alert thermal_guard 42.5 42 72 >/dev/null
    cmd_notify_saver daily 45 >/dev/null
    cmd_notify_saver extreme 45 >/dev/null
    cmd_notify_saver sleep 45 >/dev/null
done
"""
        subprocess.run([sh_bin, "-c", script], check=True)
        got = log.read_text(encoding="utf-8").splitlines()
        expected = [
            "===LANG:en===",
            "ALERT:charge_limit|Charging stopped at 80%|Battery reached 80%.",
            "ONGOING|Charging limit active|Stopped at 80%.",
            "ONGOING|Bypass charging|Using USB power (65%).",
            "ONGOING|Bypass charging|Active while gaming (65%).",
            "ALERT:charge_full|Battery full|100% charged.",
            "ALERT:temp_warn|Battery temperature high|Battery is at 44.5°C.",
            "ALERT:thermal_guard|Charging stopped|Battery is too warm (42.5°C).",
            "SAVER|Battery Saver is on|45% remaining.",
            "SAVER|Battery Saver is on|45% remaining.",
            "SAVER|Battery Saver is on|45% remaining.",
            "===LANG:id===",
            "ALERT:charge_limit|Pengisian berhenti di 80%|Baterai mencapai 80%.",
            "ONGOING|Batas pengisian aktif|Berhenti di 80%.",
            "ONGOING|Bypass charging|Menggunakan daya USB (65%).",
            "ONGOING|Bypass charging|Aktif saat bermain game (65%).",
            "ALERT:charge_full|Baterai penuh|Terisi 100%.",
            "ALERT:temp_warn|Suhu baterai tinggi|Suhu baterai 44.5°C.",
            "ALERT:thermal_guard|Pengisian berhenti|Suhu baterai terlalu panas (42.5°C).",
            "SAVER|Penghemat baterai aktif|Tersisa 45%.",
            "SAVER|Penghemat baterai aktif|Tersisa 45%.",
            "SAVER|Penghemat baterai aktif|Tersisa 45%.",
        ]
        assert got == expected, f"Notification copy mismatch!\nGOT: {got}\nEXP: {expected}"

    # Verify exact UI Charge Limit subtext, EN/ID placeholder parity, and zero stiff/AI copy
    i18n_src = WEBROOT_I18N_JS.read_text(encoding="utf-8")
    m_sec = re.search(r"en:\s*\{(.*?)\n    \},\s*\n\s*id:\s*\{(.*?)\n    \},\s*\n  \};", i18n_src, flags=re.DOTALL)
    assert m_sec
    def extract_kv(blk: str) -> dict:
        out = {}
        for ln in blk.splitlines():
            mm = re.match(r'^\s*"([^"]+)"\s*:\s*"((?:[^"\\]|\\.)*)"', ln)
            if mm:
                out[mm.group(1)] = mm.group(2)
        return out
    en_map, id_map = extract_kv(m_sec.group(1)), extract_kv(m_sec.group(2))
    assert en_map["chg.limit_h"] == "Stop charging at a set limit"
    assert id_map["chg.limit_h"] == "Hentikan pengisian di batas tertentu"
    assert 'data-i18n="chg.limit_h">Stop charging at a set limit<' in WEBROOT_HTML.read_text(encoding="utf-8")

    for k in en_map:
        pe = sorted(re.findall(r"\{[a-zA-Z0-9_]+\}", en_map[k]))
        pi = sorted(re.findall(r"\{[a-zA-Z0-9_]+\}", id_map[k]))
        assert pe == pi, f"i18n placeholder mismatch for {k!r}: EN={pe} vs ID={pi}"

    banned_phrases = (
        "protect battery health",
        "menjaga kesehatan baterai",
        "pengisian dijeda",
        "pengisi daya",
        "penjagaan ",
        "batas pengisian tercapai",
        "papan klip",
        "optimal performance",
        "intelligently manages",
        "smart protection",
        "pembersih cerdas",
        "pendamping otonom",
        "sakelar pengisian",
        "sakelar bypass",
        "nol bangun di latar",
        "greenify-style",
        "abusive background",
        "touch sensitivity (slop)",
        "galat sistem",
        "modem seluler",
        "lembut 1.5a",
    )
    for rel_path in (WEBROOT_I18N_JS, WEBROOT_HTML, FLOW_CTL):
        low = rel_path.read_text(encoding="utf-8").lower()
        for bp in banned_phrases:
            assert bp not in low, f"Found banned stiff/AI phrase {bp!r} in {rel_path.name}"

    app_js = WEBROOT_APP_JS.read_text(encoding="utf-8")
    for raw_toast in (
        'showToast(`${t("seg.scroll")}: ${v}`)',
        'showToast(`${t("seg.touch")}: ${v}`)',
        'showToast(`${t("seg.hib_mode")}: ${v}`)',
    ):
        assert raw_toast not in app_js, f"app.js must not toast raw internal enum key: {raw_toast}"
    assert "SCROLL_LABEL_KEYS" in app_js, "scroll-seg should display localized scroll preset labels"

    print("PASS: test_normal_android_notifications_and_ui_copy")


def test_empty_default_gamelist_and_solid_topbar() -> None:
    assert not (ROOT / "config" / "gamelist_default.txt").exists(), (
        "Hardcoded config/gamelist_default.txt must be deleted"
    )
    for rel in ("build_zip.py", "customize.sh", "bin/flow_ctl.sh"):
        assert "gamelist_default.txt" not in (ROOT / rel).read_text(encoding="utf-8"), (
            f"Leftover gamelist_default.txt reference in {rel}"
        )

    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fn_ensure = extract_sh_fn(ctl_src, "ensure_runtime_files")
    fn_lock = extract_sh_fn(ctl_src, "cfg_lock")
    fn_unlock = extract_sh_fn(ctl_src, "cfg_unlock")
    fn_prune = extract_sh_fn(ctl_src, "prune_uninstalled_lists")

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_glist_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        pkgs = ["com.mobile.legends", "com.example.kept"] + [f"com.pkg.a{i:02d}" for i in range(1, 24)]
        pm_lines = "\n".join(f"package:{p}" for p in pkgs)
        pm_mock = mock_bin / "pm"
        pm_mock.write_text(f"#!/system/bin/sh\ncat <<'EOF'\n{pm_lines}\nEOF\n", encoding="utf-8")
        os.chmod(pm_mock, 0o755)

        data_root = tmp / "data_root"
        data_dir = data_root / "data"
        run_dir = data_root / "run"
        rt_dir = tmp / "rt"
        mod_dir = tmp / "mod"
        (mod_dir / "config").mkdir(parents=True)
        (mod_dir / "config" / "default.conf").write_text("bypass_charging=0\n", encoding="utf-8")
        conf = data_root / "config.conf"
        glist = data_root / "gamelist.txt"
        hiblist = data_root / "hibernatelist.txt"

        # 1. Fresh ensure_runtime_files creates empty gamelist.txt (0 non-comment package lines)
        script_fresh = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
MODDIR="{mod_dir}"
DATA_ROOT="{data_root}"
DATA_DIR="{data_dir}"
RUN_DIR="{run_dir}"
RT_DIR="{rt_dir}"
CONF="{conf}"
GLIST="{glist}"
HIBLIST="{hiblist}"
{fn_ensure}
ensure_runtime_files
"""
        subprocess.run([sh_bin, "-c", script_fresh], check=True)
        assert glist.exists(), "ensure_runtime_files did not create gamelist.txt"
        non_comment = [
            ln.strip() for ln in glist.read_text(encoding="utf-8").splitlines()
            if ln.strip() and not ln.strip().startswith("#")
        ]
        assert non_comment == [], f"Fresh gamelist.txt must be empty, got {non_comment}"

        # 2. prune_uninstalled_lists prunes BOTH hibernatelist.txt and gamelist.txt (keeping :profile)
        glist.write_text(
            "# header\ncom.mobile.legends:competitive\ncom.roblox.client\ncom.garena.game.df:lite\n",
            encoding="utf-8",
        )
        hiblist.write_text(
            "# header\ncom.example.kept\ncom.uninstalled.app\n",
            encoding="utf-8",
        )
        script_prune = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
MODDIR="{mod_dir}"
DATA_ROOT="{data_root}"
DATA_DIR="{data_dir}"
RUN_DIR="{run_dir}"
RT_DIR="{rt_dir}"
CONF="{conf}"
GLIST="{glist}"
HIBLIST="{hiblist}"
{fn_ensure}
{fn_lock}
{fn_unlock}
{fn_prune}
prune_uninstalled_lists
"""
        subprocess.run([sh_bin, "-c", script_prune], check=True)
        assert glist.read_text(encoding="utf-8").splitlines() == [
            "# header",
            "com.mobile.legends:competitive",
        ], f"Unexpected pruned gamelist.txt: {glist.read_text(encoding='utf-8')!r}"
        assert hiblist.read_text(encoding="utf-8").splitlines() == [
            "# header",
            "com.example.kept",
        ], f"Unexpected pruned hibernatelist.txt: {hiblist.read_text(encoding='utf-8')!r}"

    # 3. Verify renderGames() filters out uninstalled ghost entries and counts only installed boosted apps
    app_js = WEBROOT_APP_JS.read_text(encoding="utf-8")
    m_rg = re.search(r"function renderGames\(\) \{.*?\n  \}", app_js, flags=re.DOTALL)
    assert m_rg, "Missing renderGames() in webroot/app.js"
    rg_body = m_rg.group(0)
    assert "if (appMetaInfo.size > 0)" in rg_body, "renderGames() must guard gameSet when appMetaInfo is populated"
    assert "const boostedCount = appMetaInfo.size > 0" in rg_body, (
        "renderGames() must compute boostedCount from installed apps only"
    )
    assert 'setText("gb-list-sub", t("gb.list_sub", { n: boostedCount }))' in rg_body

    # 4. Verify topbar --bar-bg is solid opaque in both dark and light themes
    css_src = WEBROOT_CSS.read_text(encoding="utf-8")
    bar_bgs = re.findall(r"--bar-bg:\s*([^;]+);", css_src)
    assert bar_bgs == ["#090A0D", "#F3F4F6"], f"Expected solid --bar-bg values, got {bar_bgs}"

    print("PASS: test_empty_default_gamelist_and_solid_topbar")


def test_dual_mode_adblock_dns_hosts_rollback_and_uninstall() -> None:
    def_conf = DEFAULT_CONF.read_text(encoding="utf-8")
    assert re.search(r"^adblock_enabled=0$", def_conf, flags=re.MULTILINE)
    assert re.search(r"^adblock_mode=dns$", def_conf, flags=re.MULTILINE)
    assert re.search(r"^adblock_dns_host=dns\.adguard-dns\.com$", def_conf, flags=re.MULTILINE)

    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fns = [
        extract_sh_fn(ctl_src, name)
        for name in (
            "json_esc",
            "is_uint_range",
            "norm_anim_scale",
            "cfg_lock",
            "cfg_unlock",
            "adblock_ensure_files",
            "adblock_build_hosts",
            "_adblock_mounts_file",
            "_adblock_is_mounted",
            "_adblock_susfs_run",
            "_adblock_has_susfs_redirect",
            "_adblock_file_ino",
            "_adblock_effective_mode",
            "_adblock_dns_host",
            "_adblock_dns_snapshot_once",
            "_adblock_dns_restore",
            "_adblock_dns_is_active",
            "_adblock_is_active",
            "_adblock_backend_name",
            "_adblock_stock_hosts_dump",
            "_adblock_write_live_inplace",
            "_adblock_umount_hosts",
            "_adblock_clear_umount_config",
            "_adblock_disable_locked",
            "_adblock_apply_locked",
            "cmd_adblock_apply",
            "cmd_adblock_update",
            "cmd_adblock_whitelist",
            "cmd_adblock_state",
            "cmd_set_conf",
            "cmd_import_config",
        )
    ]
    m_exp_cfg = re.search(
        r"^cmd_export_config\(\)\s*\{.*?\n\}\n(?=\ncmd_import_config\(\))",
        ctl_src,
        flags=re.MULTILINE | re.DOTALL,
    )
    assert m_exp_cfg, "Missing cmd_export_config in bin/flow_ctl.sh"
    fns.append(m_exp_cfg.group(0).rstrip())

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    fqdn_253 = ("a" * 60 + ".") * 4 + "b" * 9  # 61*4 + 9 = 253 chars
    fqdn_254 = fqdn_253 + "c"
    assert len(fqdn_253) == 253 and len(fqdn_254) == 254

    with tempfile.TemporaryDirectory(prefix="fe_v259_dual_adb_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        adb_dir = tmp / "adb"
        live_dir = tmp / "misc_net"
        live_dir.mkdir()
        rt_dir = tmp / "rt"
        rt_dir.mkdir()
        run_dir = tmp / "run"
        run_dir.mkdir()
        mod_dir = tmp / "mod"
        (mod_dir / "config").mkdir(parents=True)
        (mod_dir / "config" / "adblock_base.hosts").write_text(
            "0.0.0.0 ads.example.com\n0.0.0.0 track.example.com\n", encoding="utf-8"
        )
        fake_mounts = tmp / "mounts"
        fake_mounts.write_text("", encoding="utf-8")
        set_dir = tmp / "settings_db"
        set_dir.mkdir()
        set_log = tmp / "settings.log"
        set_fail = tmp / "settings_fail"
        susfs_log = tmp / "susfs.log"
        curl_feed = tmp / "feed.hosts"
        curl_feed.write_text(
            "\n".join(f"0.0.0.0 ad{i}.example.test" for i in range(1100)) + "\n",
            encoding="utf-8",
        )

        (mock_bin / "settings").write_text(
            f"""#!/system/bin/sh
op="$1"; ns="$2"; k="$3"; v="$4"
printf '%s %s %s %s\\n' "$op" "$ns" "$k" "$v" >> "{set_log}"
f="{set_dir}/${{ns}}_${{k}}"
if [ "$op" = "get" ]; then
    [ -f "$f" ] && cat "$f" || echo "null"
    exit 0
fi
fail_pat="$(cat "{set_fail}" 2>/dev/null || true)"
if [ -n "$fail_pat" ] && [ "$op" = "put" ] && [ "$k" = "$fail_pat" ]; then
    exit 1
fi
if [ "$op" = "put" ]; then
    printf '%s\\n' "$v" > "$f"
    exit 0
fi
if [ "$op" = "delete" ]; then
    rm -f "$f"
    exit 0
fi
exit 0
""",
            encoding="utf-8",
        )
        (mock_bin / "ksu_susfs").write_text(
            f"""#!/system/bin/sh
if [ "$1" = "show" ] && [ "$2" = "enabled_features" ]; then
    echo "CONFIG_KSU_SUSFS_OPEN_REDIRECT"
    exit 0
fi
printf 'SUSFS:%s\\n' "$*" >> "{susfs_log}"
exit 0
""",
            encoding="utf-8",
        )
        (mock_bin / "curl").write_text(
            f"""#!/system/bin/sh
out=""
while [ $# -gt 0 ]; do
    if [ "$1" = "-o" ]; then out="$2"; shift 2; else shift; fi
done
cp -f "{curl_feed}" "$out"
exit 0
""",
            encoding="utf-8",
        )
        for stub in ("chown", "chcon", "restorecon", "am", "ksud"):
            (mock_bin / stub).write_text("#!/system/bin/sh\nexit 0\n", encoding="utf-8")
        for tool in ("settings", "ksu_susfs", "curl", "chown", "chcon", "restorecon", "am", "ksud"):
            os.chmod(mock_bin / tool, 0o755)

        patched_fns = (
            "\n".join(fns)
            .replace('"/proc/1/mounts"', f'"{fake_mounts}"')
            .replace('"/proc/mounts"', f'"{fake_mounts}"')
            .replace('"/system/bin/curl"', f'"{mock_bin}/curl"')
        )
        conf = tmp / "config.conf"
        conf.write_text("adblock_enabled=0\n", encoding="utf-8")
        backup_out = tmp / "backup.json"

        script = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
MODDIR="{mod_dir}"
DATA_ROOT="{tmp}"
RUN_DIR="{run_dir}"
RT_DIR="{rt_dir}"
CONF="{conf}"
GLIST="{tmp}/gamelist.txt"
HIBLIST="{tmp}/hibernatelist.txt"
FW_RULES="{tmp}/fw.tsv"
AUTOSTART_LIST="{tmp}/auto.list"
ADB_DIR="{adb_dir}"
ADB_BASE="{adb_dir}/base.hosts"
ADB_WL="{adb_dir}/whitelist.txt"
ADB_HOSTS="{adb_dir}/hosts"
ADB_META="{adb_dir}/meta.txt"
ADB_DNS_SNAP="{adb_dir}/private_dns_snap.conf"
ADB_UMOUNT_MARK="{adb_dir}/umount_managed"
ADB_KUMOUNT_MARK="{rt_dir}/adblock_kumount.managed"
ADB_LIVE_DIR="{live_dir}"
ADB_LIVE_HOSTS="{live_dir}/hosts_cache"
ADB_SUSFS_MARK="{rt_dir}/adblock_susfs.active"
ADB_SUSFS_REG="{rt_dir}/adblock_susfs.registered"
BACKUP_DEFAULT="{backup_out}"
KCAL_AVAILABLE="0"
: > "$GLIST"; : > "$HIBLIST"
ensure_runtime_files() {{ mkdir -p "$RUN_DIR" "$RT_DIR" "$ADB_DIR"; }}
apply_rom_key() {{ echo "false"; return 0; }}
cmd_firewall_apply() {{ echo '{{"ok":true}}'; return 0; }}
cmd_restore_flow_kernel() {{ echo '{{"ok":true}}'; return 0; }}
is_hib_protected() {{ return 1; }}
is_debloat_protected() {{ return 1; }}
get_conf() {{ awk -F= -v k="$1" '$1==k{{v=substr($0,length(k)+2)}} END{{print (v!=""?v:"'"$2"'")}}' "$CONF" 2>/dev/null; }}
put_conf() {{
    awk -F= -v k="$1" -v v="$2" 'BEGIN{{f=0}} $1==k{{print k"="v; f=1; next}} {{print}} END{{if(!f) print k"="v}}' "$CONF" > "$CONF.tmp" && mv -f "$CONF.tmp" "$CONF"
}}
{patched_fns}

# 1. Legacy upgrade: adblock_enabled=1 with missing adblock_mode -> hosts
printf 'adblock_enabled=1\\n' > "$CONF"
printf 'LEG_MODE=%s\\n' "$(_adblock_effective_mode)"

# 2. Upgraded user 0->1 toggle with missing adblock_mode -> writes adblock_mode=dns & applies Private DNS
printf 'adblock_enabled=0\\n' > "$CONF"
printf 'opportunistic\\n' > "{set_dir}/global_private_dns_mode"
rm -f "{set_dir}/global_private_dns_specifier"
: > "{set_log}"
ON_DNS="$(cmd_set_conf adblock_enabled 1)"
ST_DNS="$(cmd_adblock_state)"
printf 'ON_DNS=%s\\nST_DNS=%s\\nCONF_MODE=%s\\n' "$ON_DNS" "$ST_DNS" "$(get_conf adblock_mode "")"
printf 'SNAP=%s\\n' "$(tr '\\n' '|' < "$ADB_DNS_SNAP")"
# Record order of put operations (specifier must come before mode!)
grep '^put ' "{set_log}" | tr '\\n' ';' > "{tmp}/dns_put_order"

# 3. cmd_adblock_update & cmd_adblock_whitelist while on dns mode MUST NOT switch mode or mount hosts
UPD_OUT="$(cmd_adblock_update)"
WL_OUT="$(cmd_adblock_whitelist add safe.example.com)"
ST_AFTER_WL="$(cmd_adblock_state)"
SUSFS_ON_DNS="no"
[ -e "{susfs_log}" ] && SUSFS_ON_DNS="yes"
printf 'UPD_OUT=%s\\nWL_OUT=%s\\nST_AFTER_WL=%s\\nSUSFS_ON_DNS=%s\\n' "$UPD_OUT" "$WL_OUT" "$ST_AFTER_WL" "$SUSFS_ON_DNS"

# 4. Invalid FQDN rejected; 253-char FQDN accepted; 254-char rejected; rollback on failure restores live host
BAD_FQDN1="$(cmd_set_conf adblock_dns_host "bad host.com")"
BAD_FQDN2="$(cmd_set_conf adblock_dns_host "singlelabel")"
BAD_FQDN3="$(cmd_set_conf adblock_dns_host "-lead.example.com")"
BAD_FQDN254="$(cmd_set_conf adblock_dns_host "{fqdn_254}")"
OK_FQDN253="$(cmd_set_conf adblock_dns_host "{fqdn_253}")"
# Now simulate private_dns_mode write failure while changing host -> must roll back config AND live specifier!
printf 'private_dns_mode' > "{set_fail}"
FAIL_HOST="$(cmd_set_conf adblock_dns_host "adblock.dns.mullvad.net")"
rm -f "{set_fail}"
LIVE_SPEC_AFTER_FAIL="$(cat "{set_dir}/global_private_dns_specifier" 2>/dev/null)"
CONF_HOST_AFTER_FAIL="$(get_conf adblock_dns_host "")"
printf 'BAD1=%s\\nBAD2=%s\\nBAD3=%s\\nBAD254=%s\\nOK253=%s\\nFAIL_HOST=%s\\nRB_SPEC=%s\\nRB_CONF=%s\\n' \
    "$BAD_FQDN1" "$BAD_FQDN2" "$BAD_FQDN3" "$BAD_FQDN254" "$OK_FQDN253" "$FAIL_HOST" "$LIVE_SPEC_AFTER_FAIL" "$CONF_HOST_AFTER_FAIL"

# 5. Live switch dns -> hosts -> dns
SW_HOSTS="$(cmd_set_conf adblock_mode hosts)"
ST_HOSTS="$(cmd_adblock_state)"
MODE_RESTORED="$(cat "{set_dir}/global_private_dns_mode" 2>/dev/null)"
SPEC_RESTORED="absent"
[ -f "{set_dir}/global_private_dns_specifier" ] && SPEC_RESTORED="present"
SW_DNS="$(cmd_set_conf adblock_mode dns)"
ST_DNS2="$(cmd_adblock_state)"
printf 'SW_HOSTS=%s\\nST_HOSTS=%s\\nMODE_RESTORED=%s\\nSPEC_RESTORED=%s\\nSW_DNS=%s\\nST_DNS2=%s\\n' \
    "$SW_HOSTS" "$ST_HOSTS" "$MODE_RESTORED" "$SPEC_RESTORED" "$SW_DNS" "$ST_DNS2"

# 6. Export/Import config preserves adblock_mode & adblock_dns_host
EXP_OUT="$(cmd_export_config "{backup_out}")"
printf 'adblock_enabled=0\\nadblock_mode=hosts\\nadblock_dns_host=adblock.dns.mullvad.net\\n' > "$CONF"
IMP_OUT="$(cmd_import_config "{backup_out}")"
printf 'EXP_OUT=%s\\nIMP_OUT=%s\\nIMP_MODE=%s\\nIMP_HOST=%s\\n' \
    "$EXP_OUT" "$IMP_OUT" "$(get_conf adblock_mode "")" "$(get_conf adblock_dns_host "")"
"""
        res = subprocess.run([sh_bin, "-c", script], capture_output=True, text=True, check=True)
        kv = dict(ln.split("=", 1) for ln in res.stdout.splitlines() if "=" in ln)

        assert kv["LEG_MODE"] == "hosts", f"Legacy enabled=1 missing mode must resolve to hosts, got {kv['LEG_MODE']}"
        assert json.loads(kv["ON_DNS"])["ok"] is True
        st_dns = json.loads(kv["ST_DNS"])
        assert st_dns["mode"] == "dns" and st_dns["backend"] == "private_dns" and st_dns["mounted"] is True
        assert st_dns["dns_host"] == "dns.adguard-dns.com"
        assert kv["CONF_MODE"] == "dns"
        assert kv["SNAP"] == "orig_mode=opportunistic|orig_spec=__NULL__|"

        put_order = (tmp / "dns_put_order").read_text(encoding="utf-8")
        assert put_order.startswith("put global private_dns_specifier dns.adguard-dns.com;put global private_dns_mode hostname;"), (
            f"private_dns_specifier must be written before private_dns_mode: {put_order!r}"
        )

        assert json.loads(kv["UPD_OUT"])["ok"] is True
        assert json.loads(kv["WL_OUT"])["ok"] is True
        st_wl = json.loads(kv["ST_AFTER_WL"])
        assert st_wl["mode"] == "dns" and st_wl["backend"] == "private_dns"
        assert kv["SUSFS_ON_DNS"] == "no", "adblock_update/whitelist while in dns mode must not invoke SUSFS/hosts!"
        assert susfs_log.exists(), "switching to hosts mode in step 5 must invoke SUSFS open_redirect!"

        for bad_k in ("BAD1", "BAD2", "BAD3", "BAD254"):
            assert json.loads(kv[bad_k]) == {"ok": False, "err": "invalid_value"}, f"{bad_k}: {kv[bad_k]}"
        assert json.loads(kv["OK253"])["ok"] is True
        assert json.loads(kv["FAIL_HOST"])["ok"] is False
        assert kv["RB_CONF"] == fqdn_253, "Failed host change must roll back config.conf"
        assert kv["RB_SPEC"] == fqdn_253, "Failed host change must roll back live private_dns_specifier"

        assert json.loads(kv["SW_HOSTS"])["ok"] is True
        st_h = json.loads(kv["ST_HOSTS"])
        assert st_h["mode"] == "hosts" and st_h["backend"] == "susfs_redirect" and st_h["mounted"] is True
        assert kv["MODE_RESTORED"] == "opportunistic" and kv["SPEC_RESTORED"] == "absent"
        assert json.loads(kv["SW_DNS"])["ok"] is True
        st_d2 = json.loads(kv["ST_DNS2"])
        assert st_d2["mode"] == "dns" and st_d2["backend"] == "private_dns" and st_d2["mounted"] is True

        assert json.loads(kv["EXP_OUT"])["ok"] is True
        assert json.loads(kv["IMP_OUT"])["ok"] is True
        assert kv["IMP_MODE"] == "dns" and kv["IMP_HOST"] == fqdn_253

    # 7. Execute uninstall.sh Private DNS restore block for both __NULL__ and custom values
    uninst_src = (ROOT / "uninstall.sh").read_text(encoding="utf-8")
    assert 'private_dns_snap.conf' in uninst_src
    m_updns = re.search(
        r'if \[ -r "\$SNAP_DIR/private_dns_snap\.conf" \]; then.*?\n    fi',
        uninst_src,
        flags=re.DOTALL,
    )
    assert m_updns, "Missing Private DNS restore block in uninstall.sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_updns_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        slog = tmp / "uninst_settings.log"
        (mock_bin / "settings").write_text(
            f'#!/system/bin/sh\nprintf "%s\\n" "$*" >> "{slog}"\nexit 0\n', encoding="utf-8"
        )
        os.chmod(mock_bin / "settings", 0o755)
        snap_dir = tmp / "snap"
        snap_dir.mkdir()

        # Case A: __NULL__ specifier + opportunistic mode
        (snap_dir / "private_dns_snap.conf").write_text("orig_mode=opportunistic\norig_spec=__NULL__\n", encoding="utf-8")
        subprocess.run(
            [sh_bin, "-c", f'export PATH="{mock_bin}:/system/bin"\nSNAP_DIR="{snap_dir}"\n{m_updns.group(0)}'],
            check=True,
        )
        # Case B: both __NULL__
        (snap_dir / "private_dns_snap.conf").write_text("orig_mode=__NULL__\norig_spec=__NULL__\n", encoding="utf-8")
        subprocess.run(
            [sh_bin, "-c", f'export PATH="{mock_bin}:/system/bin"\nSNAP_DIR="{snap_dir}"\n{m_updns.group(0)}'],
            check=True,
        )
        # Case C: custom hostname + specifier
        (snap_dir / "private_dns_snap.conf").write_text("orig_mode=hostname\norig_spec=one.one.one.one\n", encoding="utf-8")
        subprocess.run(
            [sh_bin, "-c", f'export PATH="{mock_bin}:/system/bin"\nSNAP_DIR="{snap_dir}"\n{m_updns.group(0)}'],
            check=True,
        )
        calls = slog.read_text(encoding="utf-8").splitlines()
        assert calls == [
            "put global private_dns_mode opportunistic",
            "delete global private_dns_specifier",
            "delete global private_dns_mode",
            "delete global private_dns_specifier",
            "put global private_dns_mode hostname",
            "put global private_dns_specifier one.one.one.one",
        ], f"Unexpected uninstall.sh Private DNS restore calls: {calls}"

    print("PASS: test_dual_mode_adblock_dns_hosts_rollback_and_uninstall")


def test_sync_app_meta_if_changed_and_zero_games() -> None:
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    assert 'sync_app_meta)       cmd_sync_app_meta "$2" ;;' in ctl_src
    fn_meta = extract_sh_fn(ctl_src, "cmd_sync_app_meta")

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_meta_") as tmpdir:
        tmp = Path(tmpdir)
        run_dir = tmp / "run"
        run_dir.mkdir()
        pkg_list = tmp / "packages.list"
        pkg_list.write_text("com.example.a 10001 0 /data/user/0/com.example.a default 3003\n", encoding="utf-8")
        app_log = tmp / "app_proc.log"
        fake_app = tmp / "fake_app_proc"
        fake_app.write_text(
            f"""#!/system/bin/sh
printf 'CALL:%s\\n' "$*" >> "{app_log}"
labels="$4"
printf '{{"com.example.a":"App A"}}' > "$labels"
: > "$(dirname "$labels")/game_pkgs.txt"
echo '{{"ok":true,"labels":1,"icons_rendered":0}}'
exit 0
""",
            encoding="utf-8",
        )
        os.chmod(fake_app, 0o755)
        patched_meta = fn_meta.replace("/data/system/packages.list", str(pkg_list))
        script = f"""#!/system/bin/sh
RUN_DIR="{run_dir}"
APP_LABELS_JSON="{run_dir}/app_labels.json"
GAME_PKGS_FILE="{run_dir}/game_pkgs.txt"
PKG_META_STAMP="{run_dir}/packages_meta.stamp"
APP_ICONS_DIR="{run_dir}/icons"
APP_PROC="{fake_app}"
STAGE_DEX="{tmp}/fake.dex"
ensure_runtime_files() {{ mkdir -p "$RUN_DIR"; }}
stage_notify_dex() {{ return 0; }}
{patched_meta}

# 1. Cold run with if_changed -> must run FlowAppMeta and create 0-byte game_pkgs.txt + stamp
R1="$(cmd_sync_app_meta if_changed)"
# 2. Second if_changed with unchanged packages.list AND 0-byte game_pkgs.txt -> MUST hit cache!
R2="$(cmd_sync_app_meta if_changed)"
# 3. Modify packages.list size -> if_changed MUST re-sync!
printf 'com.example.b 10002 0 /data/user/0/com.example.b default 3003\\n' >> "{pkg_list}"
R3="$(cmd_sync_app_meta if_changed)"
# 4. Unconditional sync_app_meta (no if_changed) -> MUST always run FlowAppMeta!
R4="$(cmd_sync_app_meta)"
printf 'R1=%s\\nR2=%s\\nR3=%s\\nR4=%s\\n' "$R1" "$R2" "$R3" "$R4"
"""
        res = subprocess.run([sh_bin, "-c", script], capture_output=True, text=True, check=True)
        kv = dict(ln.split("=", 1) for ln in res.stdout.splitlines() if "=" in ln)
        assert json.loads(kv["R1"])["ok"] is True and "cached" not in json.loads(kv["R1"])
        assert json.loads(kv["R2"]) == {"ok": True, "cached": True}, f"0-game device missed cache: {kv['R2']}"
        assert json.loads(kv["R3"])["ok"] is True and "cached" not in json.loads(kv["R3"])
        assert json.loads(kv["R4"])["ok"] is True and "cached" not in json.loads(kv["R4"])
        calls = app_log.read_text(encoding="utf-8").splitlines()
        assert len(calls) == 3, f"Expected exactly 3 FlowAppMeta spawns (cold, changed, forced), got {len(calls)}: {calls}"

    print("PASS: test_sync_app_meta_if_changed_and_zero_games")


def test_se8_apply_boot_skip_equal_and_dynamic_restore() -> None:
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fn_apply_boot = extract_sh_fn(ctl_src, "cmd_apply_boot")
    fn_restore = extract_sh_fn(ctl_src, "cmd_restore_flow_kernel")
    assert "write_kernel_target cpu_little_min 300000" not in fn_restore
    assert "put_conf cpu_little_min 300000" not in fn_restore

    m_kloop = re.search(
        r'kprof="\$\(get_conf kernel_profile flow_default\)".*?done\n    fi',
        fn_apply_boot,
        flags=re.DOTALL,
    )
    assert m_kloop, "Missing kernel_profile custom apply loop in cmd_apply_boot"

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_se8_") as tmpdir:
        tmp = Path(tmpdir)
        wlog = tmp / "writes.log"
        # 1. cmd_apply_boot skips kernel targets whose live value already equals config
        script1 = f"""#!/system/bin/sh
get_conf() {{
    case "$1" in
        kernel_profile) echo "custom" ;;
        cpu_little_gov) echo "schedutil" ;;
        cpu_little_min) echo "576000" ;;
        tcp_cc)         echo "bbr" ;;
        *)              echo "" ;;
    esac
}}
read_kernel_target_live() {{
    case "$1" in
        cpu_little_gov) echo "schedutil" ;;
        cpu_little_min) echo "768000" ;;
        tcp_cc)         echo "bbr" ;;
    esac
}}
write_kernel_target() {{ printf '%s=%s\\n' "$1" "$2" >> "{wlog}"; }}
{m_kloop.group(0)}
"""
        subprocess.run([sh_bin, "-c", script1], check=True)
        assert wlog.read_text(encoding="utf-8").splitlines() == ["cpu_little_min=576000"], (
            f"cmd_apply_boot wrote unchanged kernel targets: {wlog.read_text(encoding='utf-8')!r}"
        )

        # 2. cmd_restore_flow_kernel dynamically picks min freq (never hardcoded 300000) + fallback 576000
        little_dir = tmp / "policy0"
        little_dir.mkdir()
        (little_dir / "scaling_available_frequencies").write_text("576000 768000 1017600 1804800\n", encoding="utf-8")
        wlog2 = tmp / "restore_writes.log"
        clog2 = tmp / "restore_conf.log"
        script2 = f"""#!/system/bin/sh
STOCK_TUNING="{tmp}/no_stock_tuning"
IS_MIATOLL="1"
HAS_KGSL_KNOBS="0"
CPU_LITTLE_DIR="{little_dir}"
write_kernel_target() {{ printf '%s=%s\\n' "$1" "$2" >> "{wlog2}"; }}
put_conf() {{ printf '%s=%s\\n' "$1" "$2" >> "{clog2}"; }}
{fn_restore}
cmd_restore_flow_kernel >/dev/null
# Also test fallback when scaling_available_frequencies is unreadable
rm -f "{little_dir}/scaling_available_frequencies"
cmd_restore_flow_kernel >/dev/null
"""
        subprocess.run([sh_bin, "-c", script2], check=True)
        lmin_writes = [ln for ln in wlog2.read_text(encoding="utf-8").splitlines() if ln.startswith("cpu_little_min=")]
        lmin_confs = [ln for ln in clog2.read_text(encoding="utf-8").splitlines() if ln.startswith("cpu_little_min=")]
        assert lmin_writes == ["cpu_little_min=576000", "cpu_little_min=576000"], f"Unexpected restore writes: {lmin_writes}"
        assert lmin_confs == ["cpu_little_min=576000", "cpu_little_min=576000"], f"Unexpected restore confs: {lmin_confs}"

    print("PASS: test_se8_apply_boot_skip_equal_and_dynamic_restore")


def test_c_daemon_v259_optimizations_and_contracts() -> None:
    c_src = FLOW_ENGINED_C.read_text(encoding="utf-8")
    svc_src = SERVICE_SH.read_text(encoding="utf-8")

    # 1. Static structural contracts across DMN-1..DMN-7 & SE-2
    for needle in (
        "static int g_ipc_stop_pipe[2] = {-1, -1};",
        "pipe2(g_ipc_stop_pipe, O_NONBLOCK | O_CLOEXEC)",
        "timeout_ms = -1;",
        "static void pin_daemon_little_cpus(const HwCaps *hc)",
        "static void set_thread_bg_prio(void)",
        "static void scan_top_app_state(",
        "static void refresh_root_mgr_cache(int force)",
        "static void clear_health_state_file(void)",
        "if (ts->coarse_seq == ts->saved_seq) return;",
        "now - last_tel_save >= 900",
        "static int cgroup_events_is_frozen(",
        "static int is_pid_cgroup_frozen(uid_t uid, int pid)",
        "static void scan_running_user_pkgs_freeze(",
        "static int has_unfrozen_hib_target(void)",
        "static void run_hibernation_sweep(",
        "run_hibernation_sweep(&cfg, NULL, 1, NULL);",
        "run_hibernation_sweep(NULL, req_mode[0] ? req_mode : NULL, 0, resp);",
        "run_meta_sync_blocking(1);",
        "run_meta_sync_blocking(0);",
    ):
        assert needle in c_src, f"src/flow_engined.c missing required optimization symbol: {needle!r}"

    # Verify set_thread_bg_prio is called in all 4 background workers (not main loop)
    for worker_fn in (
        "meta_warmup_thread_fn",
        "disk_scan_worker",
        "f2fs_idle_gc_thread_fn",
        "sched_clean_thread_fn",
    ):
        m_w = re.search(rf"static void \*{worker_fn}\(void \*arg\)\s*\{{.*?\n\}}", c_src, flags=re.DOTALL)
        assert m_w and "set_thread_bg_prio();" in m_w.group(0), f"{worker_fn} missing set_thread_bg_prio()"

    # Verify service.sh checks /data/user/0/$COMP_PKG + cmp -s APK bytes before dumpsys and gates kill -HUP on _apk_installed
    assert 'if [ ! -d "/data/user/0/$COMP_PKG" ] || [ -z "$_inst_apk" ] || [ ! -r "$_inst_apk" ]; then' in svc_src
    assert 'cmp -s "$APK_SRC" "$_inst_apk" 2>/dev/null && _apk_same=1' in svc_src
    assert 'if [ "$_apk_installed" = "1" ]; then' in svc_src

    # 2. Extract and run compiled C assertions (FlowConfig, sanitize_adblock_dns_host, notify_steady_due, cgroup_events_is_frozen)
    m_cfg = re.search(r"typedef struct \{[^}]*char adblock_dns_host\[256\];[^}]*\} FlowConfig;", c_src, flags=re.DOTALL)
    assert m_cfg, "FlowConfig missing char adblock_dns_host[256]"
    m_init = re.search(r"static void init_default_config\(FlowConfig \*c\) \{.*?\n\}", c_src, flags=re.DOTALL)
    m_san = re.search(r"static void sanitize_adblock_dns_host\(.*?\n\}", c_src, flags=re.DOTALL)
    m_notif = re.search(r"static int notify_steady_due\(.*?\n\}", c_src, flags=re.DOTALL)
    m_cgev = re.search(r"static int cgroup_events_is_frozen\(.*?\n\}", c_src, flags=re.DOTALL)
    assert m_init and m_san and m_notif and m_cgev

    fqdn_253 = ("a" * 60 + ".") * 4 + "b" * 9
    fqdn_254 = fqdn_253 + "c"

    driver_c = f"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

{m_cfg.group(0)}

{m_init.group(0)}

{m_san.group(0)}

{m_notif.group(0)}

{m_cgev.group(0)}

int main(int argc, char **argv) {{
    FlowConfig cfg;
    init_default_config(&cfg);
    assert(strcmp(cfg.adblock_mode, "dns") == 0);
    assert(strcmp(cfg.adblock_dns_host, "dns.adguard-dns.com") == 0);
    assert(sizeof(cfg.adblock_dns_host) >= 254);

    char out[256];
    sanitize_adblock_dns_host("DNS.AdGuard-DNS.COM", out, sizeof(out));
    assert(strcmp(out, "dns.adguard-dns.com") == 0);
    sanitize_adblock_dns_host("{fqdn_253}", out, sizeof(out));
    assert(strcmp(out, "{fqdn_253}") == 0);
    sanitize_adblock_dns_host("{fqdn_254}", out, sizeof(out));
    assert(strcmp(out, "dns.adguard-dns.com") == 0);
    sanitize_adblock_dns_host("bad host.com", out, sizeof(out));
    assert(strcmp(out, "dns.adguard-dns.com") == 0);
    sanitize_adblock_dns_host("singlelabel", out, sizeof(out));
    assert(strcmp(out, "dns.adguard-dns.com") == 0);
    sanitize_adblock_dns_host("-lead.example.com", out, sizeof(out));
    assert(strcmp(out, "dns.adguard-dns.com") == 0);
    sanitize_adblock_dns_host("a.b-", out, sizeof(out));
    assert(strcmp(out, "dns.adguard-dns.com") == 0);

    /* notify_steady_due: zero 90s/120s ensure (never returns 2), >= 5% SoC delta triggers 1 */
    assert(notify_steady_due(80, -1, 0, 1000, 0) == 1);
    assert(notify_steady_due(80, 80, 0, 5000, 100) == 0);
    assert(notify_steady_due(80, 84, 1, 5000, 100) == 0);
    assert(notify_steady_due(76, 80, 0, 5000, 100) == 0);
    assert(notify_steady_due(75, 80, 0, 101, 100) == 1);
    assert(notify_steady_due(85, 80, 1, 101, 100) == 1);

    assert(argc == 4);
    assert(cgroup_events_is_frozen(argv[1]) == 1);
    assert(cgroup_events_is_frozen(argv[2]) == 0);
    assert(cgroup_events_is_frozen(argv[3]) == 0);

    printf("C_OPT_V259_OK\\n");
    return 0;
}}
"""
    clang_bin = "/data/data/com.termux/files/usr/bin/clang"
    if not os.path.exists(clang_bin):
        clang_bin = shutil.which("clang") or "clang"
    with tempfile.TemporaryDirectory(prefix="fe_v259_opt_") as tmpdir:
        tmp = Path(tmpdir)
        src_p = tmp / "test_opt.c"
        bin_p = tmp / "test_opt"
        ev1 = tmp / "ev_frozen"
        ev0 = tmp / "ev_unfrozen"
        ev1.write_text("populated 1\nfrozen 1\n", encoding="utf-8")
        ev0.write_text("populated 1\nfrozen 0\n", encoding="utf-8")
        src_p.write_text(driver_c, encoding="utf-8")
        subprocess.run([clang_bin, "-O2", "-Wall", "-Wextra", "-Werror", str(src_p), "-o", str(bin_p)], check=True)
        out = subprocess.run([str(bin_p), str(ev1), str(ev0), str(tmp / "missing")], capture_output=True, text=True, check=True)
        assert "C_OPT_V259_OK" in out.stdout

    print("PASS: test_c_daemon_v259_optimizations_and_contracts")


def test_ui_app_polish_anti_gpu_idea3_and_dual_adblock() -> None:
    ma_src = (ROOT / "app_src" / "java" / "com" / "flow" / "app" / "MainActivity.java").read_text(encoding="utf-8")
    for needle in (
        "ws.setSupportZoom(false);",
        "mWebView.onPause();",
        "mWebView.pauseTimers();",
        "mWebView.onResume();",
        "mWebView.resumeTimers();",
        "TRIM_MEMORY_UI_HIDDEN",
        "mWebView.clearCache(false);",
    ):
        assert needle in ma_src, f"MainActivity.java missing {needle!r}"

    html = WEBROOT_HTML.read_text(encoding="utf-8")
    parser = SimpleDomParser()
    parser.feed(html)
    assert "maximum-scale=1.0" in html and "user-scalable=no" in html, "Viewport must lock pinch-zoom"
    assert '<span class="ver-pill">v2.5.9</span>' in html, "Topbar ver-pill must be kept"
    for removed_id in ("btn-checks", "checks-grid", "hero-ver-badge"):
        assert removed_id not in parser.by_id, f"Removed UI element #{removed_id} still present in index.html"
    for req_id in (
        "adb-mode-seg", "adb-dns-pane", "adb-dns-preset-seg", "adb-dns-info",
        "adb-dns-custom-row", "inp-adb-dns", "btn-adb-dns-save", "adb-hosts-pane",
        "tel-scrub-readout", "tel-metric-seg", "tel-leg-pri-dot", "tel-leg-pri-lbl",
    ):
        assert req_id in parser.by_id, f"Missing expected UI element #{req_id} in index.html"

    css = WEBROOT_CSS.read_text(encoding="utf-8")
    assert "@keyframes pulseDot" not in css and "pulseDot" not in css, "pulseDot animation must be removed"
    assert "backdrop-filter" not in css, "backdrop-filter blur must be removed"
    assert "touch-action: pan-y;" in css, "canvas#tel-chart must declare touch-action: pan-y"

    app_js = WEBROOT_APP_JS.read_text(encoding="utf-8")
    assert "flow_engined • 1 Hz Live" not in app_js
    assert "renderIntegrityChecks" not in app_js
    assert 'setText("top-subtitle", t("topbar.sub_active"))' in app_js
    assert "health_checks: lastStateData?.health_checks" in app_js, "Copy Diagnostics must preserve health_checks"
    for needle in ("formatAndroidVer(", "buildHeroIdleDesc(", "dMsg = buildHeroIdleDesc();"):
        assert needle in app_js, f"app.js missing hero idle subtitle snippet {needle!r}"
    i18n_src = (ROOT / "webroot" / "i18n.js").read_text(encoding="utf-8")
    for dead_key in ("hero.profile_normal", "hero.profile_custom"):
        assert dead_key not in app_js and dead_key not in i18n_src, f"Dead hero profile key {dead_key!r} still present"

    m_ovcpu = re.search(r"function renderOverviewCpu\(.*?\n  \}", app_js, flags=re.DOTALL)
    assert m_ovcpu, "Missing renderOverviewCpu()"
    ov_body = m_ovcpu.group(0)
    assert 'if (!$("page-home")?.classList.contains("active")) return;' in ov_body
    assert ".innerHTML" not in ov_body, "renderOverviewCpu() must update DOM in-place without innerHTML rebuilds"

    m_draw = re.search(r"function drawChart\(\) \{.*?\n  \}", app_js, flags=re.DOTALL)
    assert m_draw, "Missing drawChart()"
    draw_body = m_draw.group(0)
    assert '!$("page-power")?.classList.contains("active") || !$("pwr-live")?.classList.contains("active")' in draw_body
    for needle in (
        "niceMaxZero(",
        "niceTempBounds(",
        "traceMonotonePath(",
        "roundRectTop(",
        "updateTelReadout(",
        "const bw = Math.max(1, telWinSec / bucketCount);",
        "Math.floor(endTs / bw) * bw + bw",
        "buildTelBuckets(pts, gridStart, gridEnd, bucketCount)",
        "lastB.t1 = endTs;",
        "const padT = isW ? 14 : 20;",
        'ctx.fillText("mA", padL - 5, 9);',
    ):
        assert needle in draw_body, f"drawChart() missing expected snippet {needle!r}"
    assert 'ctx.fillText("mA", padL - 5, padT - 2)' not in draw_body, "Old overlapping mA baseline still present"

    print("PASS: test_ui_app_polish_anti_gpu_idea3_and_dual_adblock")


def test_service_sh_same_version_apk_reinstall() -> None:
    svc_src = SERVICE_SH.read_text(encoding="utf-8")
    m_blk = re.search(
        r"        _need_install=0\n.*?        fi\n        if \[ \"\$_need_install\" = \"1\" \]; then",
        svc_src,
        flags=re.DOTALL,
    )
    assert m_blk, "Missing _need_install APK decision block in service.sh"
    decision_blk = m_blk.group(0).rsplit("\n        if [ \"$_need_install\" = \"1\" ]; then", 1)[0]

    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_svcapk_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        user_root = tmp / "user"
        (user_root / "0" / "com.flow.app").mkdir(parents=True)
        apk_src = tmp / "src.apk"
        apk_inst = tmp / "inst.apk"
        vc_file = tmp / "vc"
        ds_log = tmp / "dumpsys.log"

        (mock_bin / "pm").write_text(
            f'#!/system/bin/sh\nif [ "$1" = "path" ]; then echo "package:{apk_inst}"; exit 0; fi\nexit 0\n',
            encoding="utf-8",
        )
        (mock_bin / "dumpsys").write_text(
            f'#!/system/bin/sh\nprintf "CALL\\n" >> "{ds_log}"\necho "versionCode=$(cat "{vc_file}") minSdk=26"\n',
            encoding="utf-8",
        )
        os.chmod(mock_bin / "pm", 0o755)
        os.chmod(mock_bin / "dumpsys", 0o755)

        patched = decision_blk.replace("/data/user/0/$COMP_PKG", f"{user_root}/0/$COMP_PKG")
        run_case = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
COMP_PKG="com.flow.app"
APK_SRC="{apk_src}"
TARGET_VC=259
{patched}
printf '%s' "$_need_install"
"""

        # 1. Identical bytes, versionCode=259 -> skip install AND skip dumpsys
        apk_src.write_bytes(b"SAME_APK_BYTES")
        apk_inst.write_bytes(b"SAME_APK_BYTES")
        vc_file.write_text("259", encoding="utf-8")
        r1 = subprocess.run([sh_bin, "-c", run_case], capture_output=True, text=True, check=True)
        assert r1.stdout == "0", f"Expected skip for identical APK, got {r1.stdout!r}"
        assert not ds_log.exists(), "dumpsys must NOT be called when APK bytes match"

        # 2. Different bytes, same versionCode=259 -> reinstall
        apk_inst.write_bytes(b"OLD_259_APK_BYTES")
        vc_file.write_text("259", encoding="utf-8")
        r2 = subprocess.run([sh_bin, "-c", run_case], capture_output=True, text=True, check=True)
        assert r2.stdout == "1", f"Expected reinstall for changed same-version APK, got {r2.stdout!r}"

        # 3. Different bytes, older versionCode=258 -> reinstall
        vc_file.write_text("258", encoding="utf-8")
        r3 = subprocess.run([sh_bin, "-c", run_case], capture_output=True, text=True, check=True)
        assert r3.stdout == "1", f"Expected reinstall for older APK, got {r3.stdout!r}"

        # 4. Different bytes, newer versionCode=260 -> do NOT downgrade
        vc_file.write_text("260", encoding="utf-8")
        r4 = subprocess.run([sh_bin, "-c", run_case], capture_output=True, text=True, check=True)
        assert r4.stdout == "0", f"Expected no downgrade for newer APK (260), got {r4.stdout!r}"

    print("PASS: test_service_sh_same_version_apk_reinstall")


def test_game_net_wifi_low_latency_restore_and_loop_stdin_hygiene() -> None:
    # 1. Static repo-wide guard: no Binder/Android CLI or su/app_process call inside a
    #    redirected (`done < ...`) or piped (`| while`) while loop without </dev/null.
    sh_files = [
        ROOT / "service.sh",
        ROOT / "bin" / "flow_ctl.sh",
        ROOT / "customize.sh",
        ROOT / "post-fs-data.sh",
        ROOT / "action.sh",
        ROOT / "uninstall.sh",
    ]
    binder_re = re.compile(
        r"\b(cmd|settings|service|am|pm|dumpsys|wm|input|appops|content|sm|device_config|svc|su|app_process\d*)\b"
    )
    violations = []
    for sf in sh_files:
        lines = sf.read_text(encoding="utf-8").splitlines()
        stack = []
        for lineno, line in enumerate(lines, 1):
            stripped = line.lstrip()
            if stripped.startswith("#"):
                continue
            if re.match(r"^while\b", stripped) or re.search(r"[;&|]\s*while\b", stripped):
                stack.append([lineno, line, []])
            if stack:
                stack[-1][2].append((lineno, line))
            if re.match(r"^done\b", stripped) or re.search(r"[;&]\s*done\b", stripped):
                if not stack:
                    continue
                start_l, hdr, body = stack.pop()
                is_file_redir = "<" in stripped
                is_pipe = bool(re.search(r"\|\s*while\b", hdr))
                if not (is_file_redir or is_pipe):
                    continue
                for bln, btxt in body:
                    bs = btxt.lstrip()
                    if bs.startswith("#"):
                        continue
                    check_txt = bs
                    if bln == start_l and is_pipe:
                        check_txt = re.split(r"\|\s*while\b", bs, maxsplit=1)[1]
                    if binder_re.search(check_txt) and "</dev/null" not in check_txt and "< /dev/null" not in check_txt:
                        violations.append(f"{sf.name}:{bln} (loop L{start_l}-L{lineno}): {btxt.strip()}")
    assert not violations, "Binder/su call inside redirected/piped while loop without </dev/null:\n" + "\n".join(violations)

    # 2. Specific FE-G1 structural checks in bin/flow_ctl.sh and uninstall.sh
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fn_enter = extract_sh_fn(ctl_src, "cmd_game_net_enter")
    fn_exit = extract_sh_fn(ctl_src, "cmd_game_net_exit")
    fn_uint = extract_sh_fn(ctl_src, "is_uint_range")
    assert "cmd wifi force-low-latency-mode enabled </dev/null" in fn_enter, (
        "cmd_game_net_enter must isolate stdin with </dev/null"
    )
    assert "cmd wifi force-low-latency-mode disabled </dev/null" in fn_exit, (
        "cmd_game_net_exit must isolate stdin with </dev/null"
    )
    assert fn_exit.index('done < "$GAME_NET_SNAP"') < fn_exit.index("cmd wifi force-low-latency-mode disabled </dev/null"), (
        "cmd_game_net_exit must run wifi low-latency disable AFTER done < \"$GAME_NET_SNAP\""
    )

    uninst_src = (ROOT / "uninstall.sh").read_text(encoding="utf-8")
    m_uninst = re.search(
        r"if \[ -f /dev/\.flow_engine_rt/game_net_snap\.conf \]; then.*?\nfi",
        uninst_src,
        flags=re.DOTALL,
    )
    assert m_uninst, "Missing game_net_snap.conf restore block in uninstall.sh"
    uninst_blk = m_uninst.group(0)
    assert "cmd wifi force-low-latency-mode disabled </dev/null" in uninst_blk, (
        "uninstall.sh must isolate stdin with </dev/null when disabling wifi low-latency"
    )
    assert uninst_blk.index("done < /dev/.flow_engine_rt/game_net_snap.conf") < uninst_blk.index(
        "cmd wifi force-low-latency-mode disabled </dev/null"
    ), "uninstall.sh must run wifi low-latency disable AFTER done < game_net_snap.conf"
    assert uninst_blk.count("tc qdisc replace") == 4, (
        "uninstall.sh must include non-ecn tc qdisc replace fallback for both root and parent"
    )

    # 3. Runtime simulation under /system/bin/sh faithfully replicating Binder's fd-0 rejection
    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
    with tempfile.TemporaryDirectory(prefix="fe_v259_gamenet_") as tmpdir:
        tmp = Path(tmpdir)
        mock_bin = tmp / "bin"
        mock_bin.mkdir()
        rt_dir = tmp / "rt"
        rt_dir.mkdir()
        net_dir = tmp / "sys_net"
        (net_dir / "wlan0").mkdir(parents=True)
        irq_dir = tmp / "proc_irq"
        (irq_dir / "77").mkdir(parents=True)
        (irq_dir / "77" / "smp_affinity").write_text("ff\n", encoding="utf-8")
        proc_int = tmp / "interrupts"
        proc_int.write_text(" 77: 123 0 GICv3 WLAN_CE\n", encoding="utf-8")
        cmd_log = tmp / "cmd.log"
        tc_log = tmp / "tc.log"
        caller_stdin = tmp / "caller_stdin.txt"
        caller_stdin.write_text("regular_file_stdin\n", encoding="utf-8")

        cmd_mock = mock_bin / "cmd"
        cmd_mock.write_text(
            f"""#!/system/bin/sh
_fd0="$(readlink /proc/$$/fd/0 2>/dev/null)"
if [ "$_fd0" != "/dev/null" ]; then
    echo "Failed transaction (2147483646)" >&2
    exit 2
fi
printf '%s\\n' "$*" >> "{cmd_log}"
exit 0
""",
            encoding="utf-8",
        )
        tc_mock = mock_bin / "tc"
        tc_mock.write_text(
            f"""#!/system/bin/sh
printf '%s\\n' "$*" >> "{tc_log}"
if [ "$1" = "qdisc" ] && [ "$2" = "show" ]; then
    echo "qdisc fq_codel 0: root refcnt 2 limit 10240p flows 1024 quantum 1514 target 5ms interval 100ms"
fi
exit 0
""",
            encoding="utf-8",
        )
        for p in (cmd_mock, tc_mock):
            os.chmod(p, 0o755)

        def isolate_paths(s: str) -> str:
            return (
                s.replace("/system/bin/iptables", str(tmp / "no_ipt"))
                .replace("/system/bin/ip6tables", str(tmp / "no_ip6t"))
                .replace("/sys/class/net/", f"{net_dir}/")
                .replace("/proc/irq/", f"{irq_dir}/")
                .replace("/proc/interrupts", str(proc_int))
            )

        snap_path = rt_dir / "game_net_snap.conf"
        script_ctl = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
RT_DIR="{rt_dir}"
GAME_NET_SNAP="{snap_path}"
CPU_CORE_COUNT=8
{fn_uint}
{isolate_paths(fn_enter)}
{isolate_paths(fn_exit)}
OUT_ENTER="$(cmd_game_net_enter 10234 < "{caller_stdin}")"
printf 'ENTER=%s\\n' "$OUT_ENTER"
if grep -q '^WIFI_LL|1$' "$GAME_NET_SNAP"; then
    printf 'HAS_WIFI_LL=1\\n'
else
    printf 'HAS_WIFI_LL=0\\n'
fi
OUT_EXIT="$(cmd_game_net_exit < "{caller_stdin}")"
printf 'EXIT=%s\\n' "$OUT_EXIT"
if [ -e "$GAME_NET_SNAP" ]; then
    printf 'SNAP_LEFT=1\\n'
else
    printf 'SNAP_LEFT=0\\n'
fi
"""
        res = subprocess.run([sh_bin, "-c", script_ctl], capture_output=True, text=True, check=True)
        assert res.stderr == "", f"Unexpected stderr during game_net_enter/exit: {res.stderr!r}"
        kv = dict(ln.split("=", 1) for ln in res.stdout.splitlines() if "=" in ln)
        assert json.loads(kv["ENTER"]) == {"ok": True}
        assert kv["HAS_WIFI_LL"] == "1", "game_net_snap.conf must record WIFI_LL|1"
        assert json.loads(kv["EXIT"]) == {"ok": True}
        assert kv["SNAP_LEFT"] == "0", "game_net_snap.conf must be deleted after cmd_game_net_exit"
        cmd_calls = cmd_log.read_text(encoding="utf-8").splitlines() if cmd_log.exists() else []
        assert cmd_calls == [
            "wifi force-low-latency-mode enabled",
            "wifi force-low-latency-mode disabled",
        ], f"Unexpected cmd wifi call sequence: {cmd_calls}"
        assert (irq_dir / "77" / "smp_affinity").read_text(encoding="utf-8").strip() == "ff", (
            "IRQ smp_affinity must be restored after cmd_game_net_exit"
        )

        # Verify uninstall.sh restore block with the same strict /dev/null mock cmd
        cmd_log.unlink()
        (irq_dir / "77" / "smp_affinity").write_text("0f\n", encoding="utf-8")
        uninst_snap = rt_dir / "uninst_snap.conf"
        uninst_snap.write_text(
            "TC|wlan0|root|1514|5ms|100ms\nIRQ|77|ff\nWIFI_LL|1\n",
            encoding="utf-8",
        )
        uninst_script = f"""#!/system/bin/sh
export PATH="{mock_bin}:/system/bin:/data/data/com.termux/files/usr/bin"
{isolate_paths(uninst_blk).replace("/dev/.flow_engine_rt/game_net_snap.conf", str(uninst_snap))}
"""
        ures = subprocess.run([sh_bin, "-c", uninst_script], capture_output=True, text=True, check=True)
        assert ures.stderr == "", f"Unexpected stderr during uninstall game_net restore: {ures.stderr!r}"
        assert not uninst_snap.exists(), "uninstall.sh must remove game_net_snap.conf after restore"
        ucmds = cmd_log.read_text(encoding="utf-8").splitlines() if cmd_log.exists() else []
        assert ucmds == ["wifi force-low-latency-mode disabled"], (
            f"Unexpected uninstall cmd wifi sequence: {ucmds}"
        )
        assert (irq_dir / "77" / "smp_affinity").read_text(encoding="utf-8").strip() == "ff", (
            "uninstall.sh must restore IRQ smp_affinity"
        )

    print("PASS: test_game_net_wifi_low_latency_restore_and_loop_stdin_hygiene")


def test_susfs_hosts_inode_pin_and_reapply_fe_g2() -> None:
    # 1. Static checks in bin/flow_ctl.sh and src/flow_engined.c
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    fn_apply = extract_sh_fn(ctl_src, "_adblock_apply_locked")
    assert '"$_cur_ino" = "$_reg_ino"' not in fn_apply, (
        "_adblock_apply_locked must not skip add_open_redirect when _cur_ino == _reg_ino (FE-G2)"
    )
    assert "_adblock_susfs_run add_open_redirect /system/etc/hosts \"$ADB_LIVE_HOSTS\" 1" in fn_apply

    c_src = FLOW_ENGINED_C.read_text(encoding="utf-8")
    for needle in (
        '#define ADB_SUSFS_MARK_PATH "/dev/.flow_engine_rt/adblock_susfs.active"',
        '#define ADB_LIVE_HOSTS_PATH "/data/misc/net/hosts_cache"',
        '#define ADB_SYS_HOSTS_PATH "/system/etc/hosts"',
        "st.st_mtim.tv_nsec == c->mtime_nsec",
        "(unsigned long)st.st_ino == c->ino",
        "if (!mode_once && !g_test_ipc_mode) {\n            sync_adblock_susfs_pin(&cfg, &adblock_pin, ADB_SUSFS_MARK_PATH,",
        "sync_adblock_susfs_pin(&cfg, &adblock_pin, ADB_SUSFS_MARK_PATH,",
        "close_adblock_susfs_pin(&adblock_pin);",
        'strcmp(cmd, "adblock_apply") == 0',
        'strcmp(cmd, "adblock_update") == 0',
        'strcmp(cmd, "adblock_whitelist") == 0',
    ):
        assert needle in c_src, f"src/flow_engined.c missing FE-G2 piece: {needle!r}"
    assert "if (!mode_once && !g_test_ipc_mode && (first_pass || cfg_changed || force_rl))" not in c_src, (
        "sync_adblock_susfs_pin must not be gated on cfg_changed/first_pass (write-order race)"
    )

    # Verify handle_api_ctl wakes main loop on adblock_apply / adblock_update / adblock_whitelist
    m_ctl = re.search(r"static void handle_api_ctl\(.*?\n\}", c_src, flags=re.DOTALL)
    assert m_ctl, "Missing handle_api_ctl in flow_engined.c"
    m_wake = re.search(r"int need_wake\s*=\s*\((.*?)\);", m_ctl.group(0), flags=re.DOTALL)
    assert m_wake, "Missing need_wake in handle_api_ctl"
    for cmd_name in ('"adblock_apply"', '"adblock_update"', '"adblock_whitelist"'):
        assert cmd_name in m_wake.group(1), f"handle_api_ctl need_wake missing {cmd_name}"

    # 2. Compiled C unit test of AdblockSusfsPin / close_adblock_susfs_pin / sync_adblock_susfs_pin
    m_cfg_struct = re.search(r"typedef struct \{[^}]*int bypass_auto_off_unplug;[^}]*\} FlowConfig;", c_src, flags=re.DOTALL)
    m_init = re.search(r"static void init_default_config\(FlowConfig \*c\) \{.*?\n\}", c_src, flags=re.DOTALL)
    m_pin_struct = re.search(r"typedef struct \{\s*int target_fd;.*?\} AdblockSusfsPin;", c_src, flags=re.DOTALL)
    m_close = re.search(r"static void close_adblock_susfs_pin\(AdblockSusfsPin \*pin\) \{.*?\n\}", c_src, flags=re.DOTALL)
    m_sync = re.search(r"static int sync_adblock_susfs_pin\(.*?\n\}", c_src, flags=re.DOTALL)
    assert all((m_cfg_struct, m_init, m_pin_struct, m_close, m_sync)), "Failed to extract FE-G2 C definitions"

    driver_c = f"""
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

{m_cfg_struct.group(0)}
{m_init.group(0)}
{m_pin_struct.group(0)}
{m_close.group(0)}
{m_sync.group(0)}

static AdblockSusfsPin *g_pin_chk = NULL;
static int g_cb_calls = 0;
static int g_cb_saw_open_fds = 0;
static char g_last_target[256];
static char g_last_redir[256];

static int test_refresh_cb(const char *t, const char *r) {{
    g_cb_calls++;
    snprintf(g_last_target, sizeof(g_last_target), "%s", t);
    snprintf(g_last_redir, sizeof(g_last_redir), "%s", r);
    if (g_pin_chk && g_pin_chk->target_fd >= 0 && g_pin_chk->redir_fd >= 0) {{
        int tf = fcntl(g_pin_chk->target_fd, F_GETFD);
        int rf = fcntl(g_pin_chk->redir_fd, F_GETFD);
        if (tf >= 0 && (tf & FD_CLOEXEC) && rf >= 0 && (rf & FD_CLOEXEC)) {{
            g_cb_saw_open_fds++;
        }}
    }}
    return 0;
}}

int main(int argc, char **argv) {{
    assert(argc == 4);
    const char *mark_p = argv[1];
    const char *target_p = argv[2];
    const char *redir_p = argv[3];

    FlowConfig cfg;
    init_default_config(&cfg);
    AdblockSusfsPin pin = {{-1, -1, 0, 0}};
    g_pin_chk = &pin;

    // 1. adblock_enabled=0 -> no pin, no callback
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 0);
    assert(pin.target_fd == -1 && pin.redir_fd == -1 && g_cb_calls == 0);

    // 2. adblock_enabled=1, mode=dns -> no pin, no callback
    cfg.adblock_enabled = 1;
    snprintf(cfg.adblock_mode, sizeof(cfg.adblock_mode), "dns");
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 0);
    assert(pin.target_fd == -1 && pin.redir_fd == -1 && g_cb_calls == 0);

    // 3. mode=hosts, mark missing -> no pin, no callback
    snprintf(cfg.adblock_mode, sizeof(cfg.adblock_mode), "hosts");
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 0);
    assert(pin.target_fd == -1 && pin.redir_fd == -1 && g_cb_calls == 0);

    // 4. Mark present -> pins both fds with FD_CLOEXEC & invokes refresh_cb AFTER opening
    FILE *mf = fopen(mark_p, "w");
    assert(mf != NULL);
    fputs("1\\n", mf);
    fclose(mf);
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 1);
    assert(pin.target_fd >= 0 && pin.redir_fd >= 0);
    assert((fcntl(pin.target_fd, F_GETFD) & FD_CLOEXEC) != 0);
    assert((fcntl(pin.redir_fd, F_GETFD) & FD_CLOEXEC) != 0);
    assert(g_cb_calls == 1 && g_cb_saw_open_fds == 1);
    assert(strcmp(g_last_target, target_p) == 0 && strcmp(g_last_redir, redir_p) == 0);
    int old_tfd = pin.target_fd;
    int old_rfd = pin.redir_fd;
    ino_t old_ino = pin.redir_ino;

    // 5. Repeated sync with same inode -> keeps fds, no redundant callback
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 1);
    assert(pin.target_fd == old_tfd && pin.redir_fd == old_rfd && g_cb_calls == 1);

    // 6. Replace redir_path with new file (new inode) -> reopens fds, closes old, refreshes once more
    char new_redir[512];
    snprintf(new_redir, sizeof(new_redir), "%s.new", redir_p);
    FILE *nf = fopen(new_redir, "w");
    assert(nf != NULL);
    fputs("0.0.0.0 new.ad.test\\n", nf);
    fclose(nf);
    assert(rename(new_redir, redir_p) == 0);
    struct stat rst;
    assert(stat(redir_p, &rst) == 0);
    assert(rst.st_ino != old_ino);
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 1);
    assert(pin.target_fd >= 0 && pin.redir_fd >= 0);
    assert(pin.redir_ino == rst.st_ino);
    assert(g_cb_calls == 2 && g_cb_saw_open_fds == 2);
    int tfd_after_rep = pin.target_fd;
    int rfd_after_rep = pin.redir_fd;

    // 7a. Switch to dns -> releases both fds cleanly (no leak)
    snprintf(cfg.adblock_mode, sizeof(cfg.adblock_mode), "dns");
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 0);
    assert(pin.target_fd == -1 && pin.redir_fd == -1);
    errno = 0;
    assert(fcntl(tfd_after_rep, F_GETFD) == -1 && errno == EBADF);
    errno = 0;
    assert(fcntl(rfd_after_rep, F_GETFD) == -1 && errno == EBADF);

    // 7b. Re-enable hosts, then disable -> releases cleanly
    snprintf(cfg.adblock_mode, sizeof(cfg.adblock_mode), "hosts");
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 1);
    assert(g_cb_calls == 3 && g_cb_saw_open_fds == 3);
    int tfd_7b = pin.target_fd, rfd_7b = pin.redir_fd;
    cfg.adblock_enabled = 0;
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 0);
    assert(pin.target_fd == -1 && pin.redir_fd == -1);
    errno = 0;
    assert(fcntl(tfd_7b, F_GETFD) == -1 && errno == EBADF);
    errno = 0;
    assert(fcntl(rfd_7b, F_GETFD) == -1 && errno == EBADF);

    // 7c. Re-enable hosts, then remove mark -> releases cleanly
    cfg.adblock_enabled = 1;
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 1);
    assert(g_cb_calls == 4 && g_cb_saw_open_fds == 4);
    int tfd_7c = pin.target_fd, rfd_7c = pin.redir_fd;
    assert(unlink(mark_p) == 0);
    assert(sync_adblock_susfs_pin(&cfg, &pin, mark_p, target_p, redir_p, test_refresh_cb) == 0);
    assert(pin.target_fd == -1 && pin.redir_fd == -1);
    errno = 0;
    assert(fcntl(tfd_7c, F_GETFD) == -1 && errno == EBADF);
    errno = 0;
    assert(fcntl(rfd_7c, F_GETFD) == -1 && errno == EBADF);

    printf("C_FE_G2_PIN_OK\\n");
    return 0;
}}
"""
    clang_bin = "/data/data/com.termux/files/usr/bin/clang"
    if not os.path.exists(clang_bin):
        clang_bin = shutil.which("clang") or "clang"
    with tempfile.TemporaryDirectory(prefix="fe_v259_feg2_") as tmpdir:
        tmp = Path(tmpdir)
        target_f = tmp / "hosts"
        redir_f = tmp / "hosts_cache"
        mark_f = tmp / "adblock_susfs.active"
        target_f.write_text("127.0.0.1 localhost\n", encoding="utf-8")
        redir_f.write_text("0.0.0.0 ad.test\n", encoding="utf-8")
        src_p = tmp / "test_feg2.c"
        bin_p = tmp / "test_feg2"
        src_p.write_text(driver_c, encoding="utf-8")
        subprocess.run([clang_bin, "-O2", "-Wall", "-Wextra", "-Werror", str(src_p), "-o", str(bin_p)], check=True)
        out = subprocess.run([str(bin_p), str(mark_f), str(target_f), str(redir_f)], capture_output=True, text=True, check=True)
        assert "C_FE_G2_PIN_OK" in out.stdout

    print("PASS: test_susfs_hosts_inode_pin_and_reapply_fe_g2")


def test_final_gate_medium_fixes_dh1_dh2_dns_ipv4_and_polish() -> None:
    c_src = FLOW_ENGINED_C.read_text(encoding="utf-8")
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    app_js = WEBROOT_APP_JS.read_text(encoding="utf-8")
    readme = README_MD.read_text(encoding="utf-8")

    # 1. DH-2: bounded 15s am timeout, pthread workers (no bare fork), g_stop checks, detached auto-hib thread
    m_am = re.search(r"static int run_am_arg2\(.*?\n\}", c_src, flags=re.DOTALL)
    assert m_am, "Missing run_am_arg2 in flow_engined.c"
    assert m_am.group(0).count('run_exec_capture_timeout("/system/bin/am", argv, NULL, 15)') == 2, (
        "run_am_arg2 must bound both am calls with run_exec_capture_timeout(..., 15)"
    )
    m_hib = re.search(r"static void run_hibernation_sweep\(.*?\n\}", c_src, flags=re.DOTALL)
    assert m_hib, "Missing run_hibernation_sweep in flow_engined.c"
    hib_body = m_hib.group(0)
    assert "fork(" not in hib_body, "run_hibernation_sweep must not call bare fork() without exec() (DH-2)"
    for needle in ("pthread_create(", "pthread_join(", "!g_stop"):
        assert needle in hib_body, f"run_hibernation_sweep missing {needle!r}"
    m_ahib = re.search(r"static void \*auto_hib_thread_fn\(void \*arg\)\s*\{.*?\n\}", c_src, flags=re.DOTALL)
    assert m_ahib, "Missing auto_hib_thread_fn in flow_engined.c"
    assert "set_thread_bg_prio();" in m_ahib.group(0)
    assert "run_hibernation_sweep(&cfg, NULL, 1, NULL);" in m_ahib.group(0)
    assert "pthread_create(&hth, &hattr, auto_hib_thread_fn, hcfg)" in c_src

    # 2. UI-3 / SH-3 / C: Private DNS bare-IPv4 / all-numeric-TLD rejection across all 3 layers
    reject_hosts = ("1.1.1.1", "8.8.8.8", "94.140.14.14", "127.0.0.1", "foo.123")
    accept_hosts = ("1dot1dot1dot1.cloudflare-dns.com", "dns9.quad9.net", "p2.freedns.controld.com", "example.xn--p1ai")

    # 2a. C sanitize_adblock_dns_host
    m_san = re.search(r"static void sanitize_adblock_dns_host\(.*?\n\}", c_src, flags=re.DOTALL)
    assert m_san, "Missing sanitize_adblock_dns_host in flow_engined.c"
    c_checks = []
    for h in reject_hosts:
        c_checks.append(f'sanitize_adblock_dns_host("{h}", out, sizeof(out)); assert(strcmp(out, "dns.adguard-dns.com") == 0);')
    for h in accept_hosts:
        c_checks.append(f'sanitize_adblock_dns_host("{h}", out, sizeof(out)); assert(strcmp(out, "{h}") == 0);')

    # 2b. DH-1 FD-anchored TOCTOU symlink safety (compiled C unit test)
    m_rem_at = re.search(r"static int remove_at_recursive\(.*?\n\}", c_src, flags=re.DOTALL)
    m_rem = re.search(r"static int remove_recursive\(.*?\n\}", c_src, flags=re.DOTALL)
    m_clr_at = re.search(r"static int clear_dir_contents_at\(.*?\n\}", c_src, flags=re.DOTALL)
    m_clr = re.search(r"static int clear_dir_contents_native\(.*?\n\}", c_src, flags=re.DOTALL)
    assert all((m_rem_at, m_rem, m_clr_at, m_clr)), "Missing DH-1 FD-anchored cleanup helpers"
    for fn_txt in (m_rem_at.group(0), m_clr_at.group(0), m_clr.group(0)):
        assert "O_NOFOLLOW" in fn_txt and "O_DIRECTORY" in fn_txt and "fdopendir" in fn_txt
    assert "fstatat(" in m_rem_at.group(0) and "AT_SYMLINK_NOFOLLOW" in m_rem_at.group(0)
    assert "unlinkat(" in m_rem_at.group(0) and "AT_REMOVEDIR" in m_rem_at.group(0)

    driver_c = f"""
#define _GNU_SOURCE
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

{m_san.group(0)}
{m_rem_at.group(0)}
{m_rem.group(0)}
{m_clr_at.group(0)}
{m_clr.group(0)}

static void write_sized(const char *p, size_t n) {{
    FILE *f = fopen(p, "wb");
    assert(f != NULL);
    for (size_t i = 0; i < n; i++) fputc('x', f);
    assert(fclose(f) == 0);
}}

int main(int argc, char **argv) {{
    char out[256];
    {" ".join(c_checks)}

    assert(argc == 2);
    const char *base = argv[1];
    char victim[512], secret[512], pkg_a[512], cache_a[512], f1[512], sub[512], f2[512], evil[512];
    char pkg_b[512], cache_b[512], sym_c[512];
    snprintf(victim, sizeof(victim), "%s/victim", base);
    snprintf(secret, sizeof(secret), "%s/victim/secret.txt", base);
    snprintf(pkg_a, sizeof(pkg_a), "%s/pkg_a", base);
    snprintf(cache_a, sizeof(cache_a), "%s/pkg_a/cache", base);
    snprintf(f1, sizeof(f1), "%s/pkg_a/cache/one.bin", base);
    snprintf(sub, sizeof(sub), "%s/pkg_a/cache/sub", base);
    snprintf(f2, sizeof(f2), "%s/pkg_a/cache/sub/two.bin", base);
    snprintf(evil, sizeof(evil), "%s/pkg_a/cache/evil_link", base);
    snprintf(pkg_b, sizeof(pkg_b), "%s/pkg_b", base);
    snprintf(cache_b, sizeof(cache_b), "%s/pkg_b/cache", base);
    snprintf(sym_c, sizeof(sym_c), "%s/sym_c", base);

    assert(mkdir(victim, 0755) == 0);
    write_sized(secret, 42);

    // Case A: normal cache dir containing file (100 B), nested dir file (200 B), AND symlink -> victim
    assert(mkdir(pkg_a, 0755) == 0);
    assert(mkdir(cache_a, 0755) == 0);
    write_sized(f1, 100);
    assert(mkdir(sub, 0755) == 0);
    write_sized(f2, 200);
    assert(symlink(victim, evil) == 0);

    int afd_a = open(pkg_a, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    assert(afd_a >= 0);
    unsigned long long freed = 0ULL;
    int errs = 0;
    assert(clear_dir_contents_at(afd_a, "cache", &freed, &errs) == 1);
    close(afd_a);
    assert(errs == 0 && freed == 300ULL);
    assert(access(f1, F_OK) != 0 && access(sub, F_OK) != 0 && access(evil, F_OK) != 0);
    assert(access(secret, F_OK) == 0);

    // Case B: pkg_b/cache ITSELF is a symlink -> victim (must refuse & leave victim intact)
    assert(mkdir(pkg_b, 0755) == 0);
    assert(symlink(victim, cache_b) == 0);
    int afd_b = open(pkg_b, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    assert(afd_b >= 0);
    freed = 0ULL; errs = 0;
    assert(clear_dir_contents_at(afd_b, "cache", &freed, &errs) == 0);
    close(afd_b);
    assert(access(secret, F_OK) == 0);

    // Case C: remove_recursive on symlink -> victim unlinks only the symlink
    assert(symlink(victim, sym_c) == 0);
    assert(remove_recursive(sym_c, 0) == 0);
    struct stat lst;
    assert(lstat(sym_c, &lst) != 0);
    assert(access(secret, F_OK) == 0);

    // Case D: clear_dir_contents_native on symlink -> victim refuses & leaves victim intact
    freed = 0ULL; errs = 0;
    assert(clear_dir_contents_native(cache_b, &freed, &errs) == 0);
    assert(access(secret, F_OK) == 0);

    printf("C_FINAL_GATE_OK\\n");
    return 0;
}}
"""
    clang_bin = "/data/data/com.termux/files/usr/bin/clang"
    if not os.path.exists(clang_bin):
        clang_bin = shutil.which("clang") or "clang"
    with tempfile.TemporaryDirectory(prefix="fe_v259_fg_") as tmpdir:
        tmp = Path(tmpdir)
        src_p = tmp / "test_fg.c"
        bin_p = tmp / "test_fg"
        work_d = tmp / "work"
        work_d.mkdir()
        src_p.write_text(driver_c, encoding="utf-8")
        subprocess.run([clang_bin, "-O2", "-Wall", "-Wextra", "-Werror", str(src_p), "-o", str(bin_p)], check=True)
        out = subprocess.run([str(bin_p), str(work_d)], capture_output=True, text=True, check=True)
        assert "C_FINAL_GATE_OK" in out.stdout

        # 2c. Shell validation in bin/flow_ctl.sh (_adblock_dns_host, cmd_set_conf, cmd_import_config)
        assert ctl_src.count(r"\.[a-z0-9-]*[a-z][a-z0-9-]*$") == 3, (
            "All 3 adblock_dns_host validators in bin/flow_ctl.sh must enforce alpha TLD check"
        )
        fn_dns = extract_sh_fn(ctl_src, "_adblock_dns_host")
        fn_set = extract_sh_fn(ctl_src, "cmd_set_conf")
        sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"
        conf_f = tmp / "cfg.conf"
        conf_f.write_text("adblock_enabled=0\nadblock_mode=dns\nadblock_dns_host=dns.adguard-dns.com\n", encoding="utf-8")
        sh_script = f"""#!/system/bin/sh
CONF="{conf_f}"
get_conf() {{ awk -F= -v k="$1" '$1==k{{v=substr($0,length(k)+2)}} END{{print (v!=""?v:"'"$2"'")}}' "$CONF" 2>/dev/null; }}
put_conf() {{
    awk -F= -v k="$1" -v v="$2" 'BEGIN{{f=0}} $1==k{{print k"="v; f=1; next}} {{print}} END{{if(!f) print k"="v}}' "$CONF" > "$CONF.tmp" && mv -f "$CONF.tmp" "$CONF"
}}
ensure_runtime_files() {{ :; }}
apply_rom_key() {{ echo "false"; }}
{fn_dns}
{fn_set}
for h in {" ".join(reject_hosts)}; do
    out="$(cmd_set_conf adblock_dns_host "$h")"
    printf 'SET_REJ_%s=%s\\n' "$h" "$out"
    printf 'adblock_dns_host=%s\\n' "$h" > "$CONF"
    if _adblock_dns_host >/dev/null 2>&1; then
        printf 'HLP_REJ_%s=FAIL\\n' "$h"
    else
        printf 'HLP_REJ_%s=OK\\n' "$h"
    fi
done
for h in {" ".join(accept_hosts)}; do
    out="$(cmd_set_conf adblock_dns_host "$h")"
    printf 'SET_ACC_%s=%s\\n' "$h" "$out"
done
"""
        sres = subprocess.run([sh_bin, "-c", sh_script], capture_output=True, text=True, check=True)
        kv = dict(ln.split("=", 1) for ln in sres.stdout.splitlines() if "=" in ln)
        for h in reject_hosts:
            assert json.loads(kv[f"SET_REJ_{h}"]) == {"ok": False, "err": "invalid_value"}, f"SH rejected failed for {h}"
            assert kv[f"HLP_REJ_{h}"] == "OK", f"_adblock_dns_host accepted {h}"
        for h in accept_hosts:
            assert json.loads(kv[f"SET_ACC_{h}"])["ok"] is True, f"SH accept failed for {h}"

    # 2d. WebUI JS validator
    m_re1 = re.search(r"const ADB_FQDN_RE = /([^/]+)/;", app_js)
    m_re2 = re.search(r"const ADB_TLD_ALPHA_RE = /([^/]+)/;", app_js)
    assert m_re1 and m_re2, "Missing ADB_FQDN_RE or ADB_TLD_ALPHA_RE in webroot/app.js"
    assert "ADB_FQDN_RE.test(s) && ADB_TLD_ALPHA_RE.test(s)" in app_js, "isValidDnsHost must check ADB_TLD_ALPHA_RE"
    fqdn_py = re.compile(m_re1.group(1))
    tld_py = re.compile(m_re2.group(1))
    for h in reject_hosts:
        assert not (fqdn_py.search(h) and tld_py.search(h)), f"JS regex accepted invalid host {h}"
    for h in accept_hosts:
        assert fqdn_py.search(h) and tld_py.search(h), f"JS regex rejected valid host {h}"

    # 3. Polish checks: RT_DIR perms / umask 022, pageshow / clearTimeout(liveTimer), README docs
    assert re.search(r"^umask 022$", ctl_src, flags=re.MULTILINE), "bin/flow_ctl.sh must set umask 022"
    assert 'chmod 0755 "$RT_DIR" 2>/dev/null || true' in ctl_src, "ensure_runtime_files must chmod 0755 $RT_DIR"
    assert "ensure_dir(RT_DIR, 0755);\n    chmod(RT_DIR, 0755);" in c_src, "flow_engined.c must chmod(RT_DIR, 0755)"
    assert "if (e.persisted && !document.hidden) onAppForegrounded();" in app_js, "pageshow must guard e.persisted"
    assert "clearTimeout(liveTimer);\n    liveTimer = setTimeout(liveTick, intervalMs);" in app_js
    for needle in ("Private DNS", "Export Error Log", "private_dns_snap.conf"):
        assert needle in readme, f"README.md missing updated v2.5.9 detail: {needle!r}"

    print("PASS: test_final_gate_medium_fixes_dh1_dh2_dns_ipv4_and_polish")


def test_round2_final_gate_fixes_r2d1_r2d2_r2s1_r2s3b_r2u2() -> None:
    c_src = FLOW_ENGINED_C.read_text(encoding="utf-8")
    ctl_src = FLOW_CTL.read_text(encoding="utf-8")
    app_js = WEBROOT_APP_JS.read_text(encoding="utf-8")

    # 1. Static checks for R2D-2, R2U-2, and dead legacy system/ removal
    assert c_src.count("open_trusted_root_with_fallback(\n            scan_roots[") == 2, (
        "Both clear_one_pkg_cache_dirs and native_clear_app_cache must use open_trusted_root_with_fallback"
    )
    assert not (ROOT / "system").exists(), "Dead legacy system/ overlay directory must not exist in workspace"

    m_bypass_blk = re.search(
        r"const bypassOk = caps\.bypass_supported !== false;.*?tile-bypass",
        app_js,
        flags=re.DOTALL,
    )
    assert m_bypass_blk, "Missing !bypassOk disable block in webroot/app.js"
    bypass_blk = m_bypass_blk.group(0)
    for req_id in (
        '"chk-bypass"', '"chk-auto-bypass"', '"chk-bypass-notify"', '"chk-bypass-autooff"',
        '"btn-test-bypass"', '"btn-toggle-bypass"',
        '"chk-chg-limit"', '"rng-lim-stop"', '"rng-lim-res"', '"btn-full-once"', '"chk-chg-lim-notif"',
        '"chk-tguard"', '"rng-tguard"',
        '.rng-step-btn[data-rng="${rid}"]',
    ):
        assert req_id in bypass_blk, f"!bypassOk block missing {req_id} (R2U-2)"
    for keep_enabled in ('"chk-chg-full-notif"', '"chk-twarn"', '"rng-twarn"'):
        assert keep_enabled not in bypass_blk, f"!bypassOk block must NOT disable {keep_enabled}"

    # 2. Compiled C test for R2D-2 (/data/user/0 -> /data/data ELOOP fallback) & R2D-1 (ENOENT/partial continuation)
    m_rem_at = re.search(r"static int remove_at_recursive\(.*?\n\}", c_src, flags=re.DOTALL)
    m_rem = re.search(r"static int remove_recursive\(.*?\n\}", c_src, flags=re.DOTALL)
    m_clr_at = re.search(r"static int clear_dir_contents_at\(.*?\n\}", c_src, flags=re.DOTALL)
    m_clr = re.search(r"static int clear_dir_contents_native\(.*?\n\}", c_src, flags=re.DOTALL)
    m_otrf = re.search(r"static int open_trusted_root_with_fallback\(.*?\n\}", c_src, flags=re.DOTALL)
    assert all((m_rem_at, m_rem, m_clr_at, m_clr, m_otrf)), "Missing R2D-1/R2D-2 C functions"

    driver_c = f"""
#define _GNU_SOURCE
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

{m_rem_at.group(0)}
{m_rem.group(0)}
{m_clr_at.group(0)}
{m_clr.group(0)}
{m_otrf.group(0)}

static void write_sized(const char *p, size_t n) {{
    FILE *f = fopen(p, "wb");
    assert(f != NULL);
    for (size_t i = 0; i < n; i++) fputc('z', f);
    assert(fclose(f) == 0);
}}

int main(int argc, char **argv) {{
    assert(argc == 2);
    const char *base = argv[1];
    char real_data[512], u0_link[512], pkg_d[512], cache_d[512], item_f[512];
    char sub_d[512], locked_d[512], locked_f[512], sib_a[512], sib_z[512];
    snprintf(real_data, sizeof(real_data), "%s/real_data", base);
    snprintf(u0_link, sizeof(u0_link), "%s/user0_link", base);
    snprintf(pkg_d, sizeof(pkg_d), "%s/real_data/com.demo.app", base);
    snprintf(cache_d, sizeof(cache_d), "%s/real_data/com.demo.app/cache", base);
    snprintf(item_f, sizeof(item_f), "%s/real_data/com.demo.app/cache/item.bin", base);
    snprintf(sub_d, sizeof(sub_d), "%s/partial_test", base);
    snprintf(locked_d, sizeof(locked_d), "%s/partial_test/locked", base);
    snprintf(locked_f, sizeof(locked_f), "%s/partial_test/locked/c.bin", base);
    snprintf(sib_a, sizeof(sib_a), "%s/partial_test/a.bin", base);
    snprintf(sib_z, sizeof(sib_z), "%s/partial_test/z_after.bin", base);

    // R2D-2: symlink primary with fallback opens fallback cleanly with FD_CLOEXEC; NULL fallback rejects ELOOP
    assert(mkdir(real_data, 0755) == 0);
    assert(mkdir(pkg_d, 0755) == 0);
    assert(mkdir(cache_d, 0755) == 0);
    write_sized(item_f, 150);
    assert(symlink(real_data, u0_link) == 0);

    errno = 0;
    int bad_fd = open_trusted_root_with_fallback(u0_link, NULL);
    assert(bad_fd < 0 && (errno == ELOOP || errno == ENOTDIR));

    int rfd = open_trusted_root_with_fallback(u0_link, real_data);
    assert(rfd >= 0);
    assert((fcntl(rfd, F_GETFD) & FD_CLOEXEC) != 0);
    int afd = openat(rfd, "com.demo.app", O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    close(rfd);
    assert(afd >= 0);
    unsigned long long freed = 0ULL;
    int errs = 0;
    assert(clear_dir_contents_at(afd, "cache", &freed, &errs) == 1);
    close(afd);
    assert(freed == 150ULL && errs == 0);
    assert(access(item_f, F_OK) != 0);

    // R2D-1a: ENOENT returns 0 cleanly
    int bfd = open(base, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    assert(bfd >= 0);
    assert(remove_at_recursive(bfd, "does_not_exist.tmp", 0, &freed) == 0);
    close(bfd);

    // R2D-1b: non-ENOENT error inside child dir does NOT abort sibling deletion or discard freed_b
    assert(mkdir(sub_d, 0755) == 0);
    assert(mkdir(locked_d, 0755) == 0);
    write_sized(sib_a, 120);
    write_sized(locked_f, 180);
    write_sized(sib_z, 200);
    if (geteuid() != 0) {{
        assert(chmod(locked_d, 0555) == 0);
        freed = 0ULL;
        errs = 0;
        bfd = open(base, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        assert(bfd >= 0);
        int rrc = remove_at_recursive(bfd, "partial_test", 0, &freed);
        close(bfd);
        assert(rrc == -1);
        assert(access(sib_a, F_OK) != 0 && access(sib_z, F_OK) != 0);
        assert(freed >= 320ULL);
        assert(chmod(locked_d, 0755) == 0);
        assert(clear_dir_contents_native(sub_d, &freed, &errs) == 1);
        assert(errs == 0 && access(locked_f, F_OK) != 0);
    }}
    assert(remove_recursive(sub_d, 0) == 0 || errno == ENOENT);

    printf("C_ROUND2_OK\\n");
    return 0;
}}
"""
    clang_bin = "/data/data/com.termux/files/usr/bin/clang"
    if not os.path.exists(clang_bin):
        clang_bin = shutil.which("clang") or "clang"
    sh_bin = "/system/bin/sh" if os.path.exists("/system/bin/sh") else "sh"

    with tempfile.TemporaryDirectory(prefix="fe_v259_r2_") as tmpdir:
        tmp = Path(tmpdir)
        src_p = tmp / "test_r2.c"
        bin_p = tmp / "test_r2"
        work_d = tmp / "work"
        work_d.mkdir()
        src_p.write_text(driver_c, encoding="utf-8")
        subprocess.run([clang_bin, "-O2", "-Wall", "-Wextra", "-Werror", str(src_p), "-o", str(bin_p)], check=True)
        out = subprocess.run([str(bin_p), str(work_d)], capture_output=True, text=True, check=True)
        assert "C_ROUND2_OK" in out.stdout

        # 3. R2S-1: is_uint_range supports up to 9 digits (Work/Dual/Clone UIDs >= 100000) and rejects bad values
        fn_uint = extract_sh_fn(ctl_src, "is_uint_range")
        u_script = f"""#!/system/bin/sh
{fn_uint}
is_uint_range "0" 0 10 && echo "A0=OK" || echo "A0=FAIL"
for u in 10234 99999 1010362 99910362 999999999; do
    is_uint_range "$u" 10000 999999999 && echo "ACC_$u=OK" || echo "ACC_$u=FAIL"
done
for u in "" "00" "012345" "-1" "1000000000" "1010362a"; do
    is_uint_range "$u" 10000 999999999 && echo "REJ_$u=FAIL" || echo "REJ_$u=OK"
done
NLVAL="$(printf '1010362\\n10000')"
is_uint_range "$NLVAL" 10000 999999999 && echo "REJ_NL=FAIL" || echo "REJ_NL=OK"
"""
        ures = subprocess.run([sh_bin, "-c", u_script], capture_output=True, text=True, check=True)
        ukv = dict(ln.split("=", 1) for ln in ures.stdout.splitlines() if "=" in ln)
        assert ukv["A0"] == "OK"
        for u in ("10234", "99999", "1010362", "99910362", "999999999"):
            assert ukv[f"ACC_{u}"] == "OK", f"is_uint_range rejected valid UID {u}"
        for u in ("", "00", "012345", "-1", "1000000000", "1010362a"):
            assert ukv[f"REJ_{u}"] == "OK", f"is_uint_range accepted invalid UID {u!r}"
        assert ukv["REJ_NL"] == "OK", "is_uint_range accepted newline UID"

        # 4. R2S-3(b): cmd_import_config preserves adblock_mode=hosts for legacy v2.5.8 backups with adblock_enabled=1
        fn_imp = extract_sh_fn(ctl_src, "cmd_import_config").replace(
            "/storage/emulated/0/*|/sdcard/*)",
            f"/storage/emulated/0/*|/sdcard/*|{tmp}/*)",
        )
        fn_lock = extract_sh_fn(ctl_src, "cfg_lock")
        fn_unlock = extract_sh_fn(ctl_src, "cfg_unlock")
        conf_f = tmp / "config.conf"
        b_leg_on = tmp / "legacy_on.json"
        b_v259_dns = tmp / "v259_dns.json"
        b_leg_off = tmp / "legacy_off.json"
        b_leg_on.write_text(json.dumps({"flow_engine_backup": True, "config": {"adblock_enabled": "1"}, "adblock_whitelist": ["safe.example.com"]}), encoding="utf-8")
        b_v259_dns.write_text(json.dumps({"flow_engine_backup": True, "config": {"adblock_enabled": "1", "adblock_mode": "dns"}}), encoding="utf-8")
        b_leg_off.write_text(json.dumps({"flow_engine_backup": True, "config": {"adblock_enabled": "0"}}), encoding="utf-8")

        imp_script = f"""#!/system/bin/sh
DATA_ROOT="{tmp}"
RUN_DIR="{tmp}/run"
CONF="{conf_f}"
GLIST="{tmp}/gamelist.txt"
HIBLIST="{tmp}/hibernatelist.txt"
FW_RULES="{tmp}/fw.tsv"
AUTOSTART_LIST="{tmp}/auto.list"
ADB_DIR="{tmp}/adb"
ADB_WL="{tmp}/adb/whitelist.txt"
mkdir -p "$RUN_DIR" "$ADB_DIR"
: > "$GLIST"; : > "$HIBLIST"
ensure_runtime_files() {{ mkdir -p "$RUN_DIR" "$ADB_DIR"; }}
adblock_ensure_files() {{ mkdir -p "$ADB_DIR"; : > "$ADB_WL"; }}
apply_rom_key() {{ echo "false"; }}
is_hib_protected() {{ return 1; }}
is_debloat_protected() {{ return 1; }}
cmd_restore_flow_kernel() {{ :; }}
cmd_firewall_apply() {{ :; }}
cmd_adblock_apply() {{ :; }}
{fn_lock}
{fn_unlock}
{fn_imp}
get_k() {{ awk -F= -v k="$1" '$1==k{{v=$2}} END{{print v}}' "$CONF"; }}

printf 'adblock_enabled=0\\nadblock_mode=dns\\n' > "$CONF"
OUT1="$(cmd_import_config "{b_leg_on}")"
printf 'CASE1=%s|%s|%s\\n' "$OUT1" "$(get_k adblock_enabled)" "$(get_k adblock_mode)"

printf 'adblock_enabled=0\\nadblock_mode=dns\\n' > "$CONF"
OUT2="$(cmd_import_config "{b_v259_dns}")"
printf 'CASE2=%s|%s|%s\\n' "$OUT2" "$(get_k adblock_enabled)" "$(get_k adblock_mode)"

printf 'adblock_enabled=0\\nadblock_mode=dns\\n' > "$CONF"
OUT3="$(cmd_import_config "{b_leg_off}")"
printf 'CASE3=%s|%s|%s\\n' "$OUT3" "$(get_k adblock_enabled)" "$(get_k adblock_mode)"
"""
        ires = subprocess.run([sh_bin, "-c", imp_script], capture_output=True, text=True, check=True)
        ikv = dict(ln.split("=", 1) for ln in ires.stdout.splitlines() if "=" in ln)
        o1, e1, m1 = ikv["CASE1"].split("|")
        o2, e2, m2 = ikv["CASE2"].split("|")
        o3, e3, m3 = ikv["CASE3"].split("|")
        assert json.loads(o1)["ok"] is True and e1 == "1" and m1 == "hosts", f"CASE1 legacy on failed: {ikv['CASE1']}"
        assert json.loads(o2)["ok"] is True and e2 == "1" and m2 == "dns", f"CASE2 explicit dns failed: {ikv['CASE2']}"
        assert json.loads(o3)["ok"] is True and e3 == "0" and m3 == "dns", f"CASE3 legacy off failed: {ikv['CASE3']}"

    print("PASS: test_round2_final_gate_fixes_r2d1_r2d2_r2s1_r2s3b_r2u2")


def main() -> int:
    test_c_default_bypass_auto_off_unplug_and_ctl_whitelist()
    test_pm_user0_isolation_and_clone_cleanup()
    test_service_sh_same_version_apk_reinstall()
    test_export_error_log_and_sanitization()
    test_webui_structure_charging_4cards_gamebooster_and_update_banner()
    test_docs_version_parity_and_zip_artifact()
    test_fabricated_overlays_and_zero_system_mount()
    test_banking_safe_adblock_susfs_and_fallback()
    test_companion_app_rename_and_signing_cert()
    test_normal_android_notifications_and_ui_copy()
    test_empty_default_gamelist_and_solid_topbar()
    test_dual_mode_adblock_dns_hosts_rollback_and_uninstall()
    test_sync_app_meta_if_changed_and_zero_games()
    test_se8_apply_boot_skip_equal_and_dynamic_restore()
    test_c_daemon_v259_optimizations_and_contracts()
    test_ui_app_polish_anti_gpu_idea3_and_dual_adblock()
    test_game_net_wifi_low_latency_restore_and_loop_stdin_hygiene()
    test_susfs_hosts_inode_pin_and_reapply_fe_g2()
    test_final_gate_medium_fixes_dh1_dh2_dns_ipv4_and_polish()
    test_round2_final_gate_fixes_r2d1_r2d2_r2s1_r2s3b_r2u2()
    print("ALL_V259_REGRESSION_TESTS_PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
