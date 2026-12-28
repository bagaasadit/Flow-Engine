(function () {
  "use strict";

  const i18n = window.FlowI18n || {
    t: (k) => k,
    setLang: () => "en",
    getLang: () => "en",
    applyDom: () => {},
  };
  const t = i18n.t;

  const HAS_NATIVE = !!(window.FlowNative && typeof window.FlowNative.callApi === "function");
  const HAS_KSU = !!(window.ksu && typeof window.ksu.exec === "function");
  const MOD_CTL = "/data/adb/modules/flow_engine/bin/flow_ctl.sh";
  const UPD_CTL = "/data/adb/modules_update/flow_engine/bin/flow_ctl.sh";
  const KSU_RUN_CTL = `_ctl="${MOD_CTL}"; [ -f "${UPD_CTL}" ] && _ctl="${UPD_CTL}"; sh "$_ctl"`;
  const RT_DIR = "/dev/.flow_engine_rt";
  const LEGACY_DATA = "/data/adb/flow_engine/data";
  const CACHE_KEY_INIT = "fe_init_cache_v2";
  const CACHE_KEY_THEME = "fe_theme_v2";
  const APP_VERSION_STR = "v2.5.9";
  const APP_VERSION_CODE = 259;
  const UPDATE_JSON_URL = "https://raw.githubusercontent.com/bagaasadit/Flow-Engine/main/update.json";
  const UPDATE_CHANGELOG_FALLBACK_URL = "https://raw.githubusercontent.com/bagaasadit/Flow-Engine/main/CHANGELOG.md";
  const UPDATE_RELEASES_URL = "https://github.com/bagaasadit/Flow-Engine/releases";
  const UPDATE_CACHE_KEY = "fe_upd_cache_v1";
  const UPDATE_DISMISS_KEY = "fe_upd_dismissed_vc_v1";
  const UPDATE_AUTO_KEY = "fe_upd_auto_v1";
  const UPDATE_CACHE_TTL_MS = 12 * 3600 * 1000;
  const UPDATE_FETCH_TIMEOUT_MS = 4500;
  const THEME_COLORS = {
    dark: {
      grid: "rgba(255,255,255,0.075)",
      axis: "#8E95A2",
      guide: "rgba(255,255,255,0.34)",
      ok: "#34D399",
      warn: "#F59E0B",
      danger: "#F87171",
      surf: "#1A1D24",
      tipBg: "#0F1218",
      tipBorder: "rgba(255,255,255,0.16)",
      tipTxt: "#F3F4F6",
      barDim: 0.24,
    },
    light: {
      grid: "rgba(9,9,11,0.075)",
      axis: "#6B7280",
      guide: "rgba(9,9,11,0.30)",
      ok: "#059669",
      warn: "#D97706",
      danger: "#DC2626",
      surf: "#F8FAFC",
      tipBg: "#18181B",
      tipBorder: "rgba(9,9,11,0.12)",
      tipTxt: "#FFFFFF",
      barDim: 0.20,
    },
  };
  const ADB_DNS_PRESETS = new Set([
    "dns.adguard-dns.com",
    "adblock.dns.mullvad.net",
    "p2.freedns.controld.com",
  ]);
  const ADB_FQDN_RE = /^[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?(?:\.[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?)+$/;
  const ADB_TLD_ALPHA_RE = /\.[a-z0-9-]*[a-z][a-z0-9-]*$/;
  const APP_COLLATOR = (typeof Intl !== "undefined" && Intl.Collator)
    ? new Intl.Collator(undefined, { numeric: true, sensitivity: "base" })
    : { compare: (a, b) => String(a || "").localeCompare(String(b || "")) };

  let alive = true;
  let isInteracting = false;
  let tuningPopulated = false;
  let kcalDirty = false;
  let fullOnceActive = false;
  let lastStateData = null;
  let lastLiveData = null;
  let lastTelData = null;
  let lastBattDetails = null;
  let telMode = "dis";
  let telModeAutoInit = false;
  let lastUsbOnline = null;
  let telWinSec = 600;
  let telMetric = "w";
  let telScrubFrac = null;
  let telChartGeom = null;
  let appsMetaLoaded = false;
  let appMetaPromise = null;
  let allAppsList = [];
  let gameStateCache = null;
  let hibStateCache = null;
  let dozeCache = null;
  let memDataCache = null;
  let storBreakCache = null;

  let histFilter = "all";
  let drainSort = "mah";
  let appDrainItems = [];
  let appSummary = {};
  let gbFilter = "all";
  let hibFilter = "all";
  let dozeFilter = "user";
  let memFilter = "all";
  let memSort = "ram";
  let memExpandedPid = null;
  let storMode = "browse";
  let cxHomeTab = "local";
  let cxPath = "home";
  let cxCategory = null;
  let cxRoot = "/storage/emulated/0";
  let cxActiveRoot = "/storage/emulated/0";
  let cxGrid = false;
  let cxSort = "name";
  let cxSortDir = "asc";
  let cxItemsCache = [];
  let cxListTruncated = false;
  let cxListTotal = 0;
  let cxReqSeq = 0;
  let cxSelected = new Map();
  let cxClip = null;
  let anSub = "storage";
  let anVolRoot = "/storage/emulated/0";
  let anPath = "/storage/emulated/0";
  let anAppsCache = null;
  let anReqSeq = 0;
  let cleanScanCache = null;
  let clnScanErr = false;
  let cleanInFlight = false;
  let cleanScanSeq = 0;
  let openFileInFlight = false;
  let fxOpInFlight = false;
  let refreshCxInFlight = false;
  let lastVisStateRefreshTs = 0;
  const clnOpen = { cache: true, corpses: false, system: false, dup: false, unused: false };
  const clnDeselected = { cache: new Set(), corpses: new Set(), system: new Set() };
  const clnDupSelected = new Set();
  let guardFwCache = null;
  let guardAdbCache = null;
  let guardAcCache = null;
  let adbCustomOpen = false;
  let guardFwFilter = "all";
  let guardAcFilter = "user";
  let currentSaApp = null;
  let currentMgDetail = null;
  let mgReqSeq = 0;
  let prevHealthSamples = -1;
  let curTheme = "dark";
  let cpuWaveSamples = new Array(24).fill(0);
  let cpuWaveTheme = null;
  let cpuWaveColors = {
    top: "rgba(255,255,255,0.18)",
    bot: "rgba(255,255,255,0.02)",
    stroke: "rgba(255,255,255,0.46)",
  };
  let cpuWaveNodes = null;
  let cpuCoreNodes = [];
  let fwListCollapsed = false;
  let acListCollapsed = false;
  try {
    fwListCollapsed = localStorage.getItem("fe_fw_col") === "1";
    acListCollapsed = localStorage.getItem("fe_ac_col") === "1";
  } catch (e) {}
  let liveInFlight = false;
  let refreshInFlight = false;
  let uiLangBootSynced = false;
  let latestUpdateInfo = null;
  let updateCheckInFlight = false;
  let updateCheckPromise = null;
  let updateCheckPendingManual = false;
  let updateClSeq = 0;
  const updateChangelogCache = new Map();
  let lastUpdateCheckMode = null;

  const appMeta = new Map();
  const KNOWN_PKG_LABELS = {
    "com.whatsapp": "WhatsApp",
    "com.whatsapp.w4b": "WhatsApp Business",
    "nu.gpu.nagram": "Nagram",
    "org.telegram.messenger": "Telegram",
    "com.google.android.youtube": "YouTube",
    "com.instagram.android": "Instagram",
    "com.termux": "Termux",
    "com.spotify.music": "Spotify",
    "com.shopee.id": "Shopee",
    "com.tokopedia.tkpd": "Tokopedia",
    "com.ss.android.ugc.trill": "TikTok",
    "com.facebook.katana": "Facebook",
    "com.facebook.orca": "Messenger",
    "com.twitter.android": "X (Twitter)",
    "com.mobile.legends": "Mobile Legends",
    "com.HoYoverse.GenshinImpact": "Genshin Impact",
    "com.tencent.ig": "PUBG Mobile",
    "com.google.android.gms": "Google Play Services",
    "com.android.vending": "Google Play Store",
    "com.android.chrome": "Chrome",
    "com.android.systemui": "System UI",
    "org.futo.inputmethod.latin.playstore": "FUTO Keyboard",
  };
  const SYSTEM_UID_KEYS = new Set([
    "android.system", "com.android.phone", "android.wifi", "audioserver", "root", "adb.shell",
    "screen", "wifi", "mobile", "bluetooth", "idle", "kernel_sys", "system_server", "unaccounted",
  ]);

  function $(id) { return document.getElementById(id); }
  function setText(id, val) {
    const el = $(id);
    if (el) el.textContent = (val === undefined || val === null) ? "--" : String(val);
  }
  function escHtml(s) {
    return String(s ?? "")
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;")
      .replace(/'/g, "&#39;");
  }

  let toastTimer = null;
  function showToast(msg) {
    const el = $("toast");
    if (!el || !alive) return;
    el.textContent = String(msg || "");
    el.classList.add("show");
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => el.classList.remove("show"), 2000);
  }

  function setActiveSeg(containerId, attr, val) {
    const wrap = $(containerId);
    if (!wrap) return;
    wrap.querySelectorAll("button").forEach((b) => {
      b.classList.toggle("active", b.getAttribute(attr) === String(val));
    });
  }

  function normAnimScale(v) {
    const n = Number.parseFloat(v);
    if (!Number.isFinite(n)) return "1.0";
    const cent = Math.min(150, Math.max(0, Math.round(n * 100)));
    const oi = Math.floor(cent / 100);
    const of = cent % 100;
    if (of === 0) return `${oi}.0`;
    if (of % 10 === 0) return `${oi}.${of / 10}`;
    return `${oi}.${String(of).padStart(2, "0")}`;
  }

  function fmtAnimLabel(normStr) {
    return normStr === "0.0" ? t("sys.anim_off") : `${Number(normStr).toFixed(2)}x`;
  }

  function updateRangeVisual(el) {
    if (!el) return;
    const min = Number(el.min || 0);
    const max = Number(el.max || 100);
    const val = Number(el.value || min);
    const pct = (max > min) ? Math.max(0, Math.min(100, ((val - min) / (max - min)) * 100)) : 0;
    el.style.setProperty("--rng-pct", pct.toFixed(1) + "%");
  }

  function syncAnimUi(rawVal) {
    const norm = normAnimScale(rawVal);
    const cent = Math.round(Number(norm) * 100);
    setActiveSeg("anim-seg", "data-an", norm);
    const rng = $("rng-anim");
    if (rng) {
      rng.value = String(cent);
      updateRangeVisual(rng);
    }
    setText("lbl-anim", fmtAnimLabel(norm));
  }

  function setCollapse(id, open) {
    const el = $(id);
    if (el) el.classList.toggle("open", !!open);
  }

  /* ---- Formatting Helpers ---- */
  function fmtDur(sec) {
    sec = Math.max(0, Math.round(Number(sec || 0)));
    const h = Math.floor(sec / 3600);
    const m = Math.floor((sec % 3600) / 60);
    const s = sec % 60;
    if (h > 0) return `${h}${t("unit.h")} ${m}${t("unit.m")}`;
    if (m > 0) return `${m}${t("unit.m")} ${s}${t("unit.s")}`;
    return `${s}${t("unit.s")}`;
  }

  function fmtDurShort(sec) {
    sec = Math.max(0, Math.round(Number(sec || 0)));
    const h = Math.floor(sec / 3600);
    const m = Math.floor((sec % 3600) / 60);
    if (h > 0) return `${h}${t("unit.h")} ${m}${t("unit.m")}`;
    return `${m}${t("unit.m")}`;
  }

  function fmtBytes(b) {
    b = Number(b || 0);
    if (b >= 1073741824) return (b / 1073741824).toFixed(2) + " GB";
    if (b >= 1048576) return (b / 1048576).toFixed(1) + " MB";
    if (b >= 1024) return Math.round(b / 1024) + " KB";
    return Math.round(b) + " B";
  }

  function fmtRate(v) {
    const n = Number(v);
    if (!isFinite(n) || n < 0) return "--";
    return n.toFixed(2) + t("unit.pct_hr");
  }

  function fmtDateShort(ts) {
    const n = Number(ts || 0);
    if (!n) return "";
    const d = new Date(n * 1000);
    return d.toLocaleDateString(undefined, { month: "short", day: "numeric" }) + " " +
      d.toLocaleTimeString(undefined, { hour: "2-digit", minute: "2-digit", hour12: false });
  }

  function pkgHueClass(pkg) {
    const s = String(pkg || "");
    let h = 0;
    for (let i = 0; i < s.length; i++) h = ((h * 31) + s.charCodeAt(i)) | 0;
    return "hue-" + (Math.abs(h) % 6);
  }

  function nicePkgLabel(pkg) {
    if (!pkg) return t("common.unknown");
    if (SYSTEM_UID_KEYS.has(pkg)) return t(`sysuid.${pkg}`);
    const parts = String(pkg).split(",").map((s) => s.trim()).filter(Boolean);
    const first = parts[0] || String(pkg);
    if (SYSTEM_UID_KEYS.has(first)) {
      const base = t(`sysuid.${first}`);
      return parts.length > 1 ? `${base} (+${parts.length - 1})` : base;
    }
    const meta = appMeta.get(first);
    let label = (meta && meta.label && meta.label !== first) ? meta.label : (KNOWN_PKG_LABELS[first] || null);
    if (!label) {
      const segs = first.split(".");
      const tail = segs[segs.length - 1];
      const pick = (tail === "android" || tail === "app" || tail === "ui") && segs.length >= 2
        ? segs[segs.length - 2] : tail;
      label = pick.replace(/[_-]+/g, " ").replace(/\b\w/g, (c) => c.toUpperCase());
    }
    if (parts.length > 1 && !label.includes("(+")) {
      label += ` (+${parts.length - 1})`;
    }
    return label;
  }

  const SYS_COG_SVG = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1Z"/></svg>';

  function renderAppAvatarHtml(pkg) {
    const raw = String(pkg || "").split(",")[0].trim();
    const lbl = nicePkgLabel(pkg);
    const initial = escHtml((lbl || "?").charAt(0).toUpperCase());
    if (!raw || SYSTEM_UID_KEYS.has(raw) || !raw.includes(".")) {
      return `<div class="app-avatar sys-proc" aria-hidden="true">${SYS_COG_SVG}</div>`;
    }
    const hue = pkgHueClass(raw);
    const safePkg = /^[A-Za-z0-9._-]+$/.test(raw) ? encodeURIComponent(raw) : "";
    if (safePkg && HAS_NATIVE) {
      return `<img class="app-icon" src="https://flow-icon.local/icon/${safePkg}.png" alt="" loading="lazy" decoding="async" data-fallback-init="${initial}" data-fallback-hue="${hue}">`;
    }
    if (safePkg && HAS_KSU) {
      return `<img class="app-icon" src="ksu://icon/${safePkg}" alt="" loading="lazy" decoding="async" data-fallback-init="${initial}" data-fallback-hue="${hue}">`;
    }
    return `<div class="app-avatar ${hue}" aria-hidden="true">${initial}</div>`;
  }

  /* ---- Dual-Transport Bridge: Companion App 127.0.0.1 HTTP + KSU WebUI Fallback ---- */
  let cbSeq = 1;
  const pendingCbs = new Map();
  let ksuQueue = Promise.resolve();

  window.__flowNativeResolve = function (cbId, b64) {
    const fn = pendingCbs.get(cbId);
    if (!fn) return;
    pendingCbs.delete(cbId);
    try {
      const binStr = atob(b64);
      const bytes = new Uint8Array(binStr.length);
      for (let i = 0; i < binStr.length; i++) bytes[i] = binStr.charCodeAt(i);
      const text = (typeof TextDecoder !== "undefined")
        ? new TextDecoder("utf-8").decode(bytes)
        : decodeURIComponent(escape(binStr));
      fn(JSON.parse(text));
    } catch (e) {
      fn({ ok: false, err: "parse_error" });
    }
  };

  function nativeCall(method, path, bodyObj) {
    return new Promise((resolve) => {
      if (!alive || !HAS_NATIVE) {
        resolve({ ok: false, err: "no_native" });
        return;
      }
      const cleanPath = String(path || "").split("?")[0];
      let timeoutMs = 25000;
      if (cleanPath.startsWith("/api/clean/") || cleanPath === "/api/ctl") timeoutMs = 130000;
      else if (cleanPath === "/api/files/op") timeoutMs = 100000;
      else if (
        cleanPath.startsWith("/api/storage/") ||
        cleanPath.startsWith("/api/files/") ||
        cleanPath === "/api/app/meta" ||
        cleanPath.startsWith("/api/appctrl/") ||
        cleanPath.startsWith("/api/firewall/") ||
        cleanPath.startsWith("/api/adblock/") ||
        cleanPath === "/api/apps" ||
        cleanPath === "/api/battery_details" ||
        cleanPath.startsWith("/api/mem") ||
        cleanPath.startsWith("/api/hib") ||
        cleanPath.startsWith("/api/game") ||
        cleanPath.startsWith("/api/doze")
      ) timeoutMs = 50000;
      const id = "cb_" + (cbSeq++);
      const timer = setTimeout(() => {
        if (pendingCbs.has(id)) {
          pendingCbs.delete(id);
          resolve({ ok: false, err: "timeout" });
        }
      }, timeoutMs);
      pendingCbs.set(id, (res) => {
        clearTimeout(timer);
        resolve(res);
      });
      const bodyStr = bodyObj ? JSON.stringify(bodyObj) : "";
      try {
        window.FlowNative.callApi(id, method, path, bodyStr);
      } catch (e) {
        clearTimeout(timer);
        pendingCbs.delete(id);
        resolve({ ok: false, err: "bridge_error" });
      }
    });
  }

  function ksuRawExec(cmd, timeoutMs = 12000) {
    return new Promise((resolve) => {
      if (!alive || !HAS_KSU) { resolve({ errno: 1, stdout: "" }); return; }
      const cb = "__fex_" + (cbSeq++);
      const timer = setTimeout(() => {
        try { delete window[cb]; } catch (e) {}
        resolve({ errno: 124, stdout: "" });
      }, timeoutMs);
      window[cb] = (errno, stdout, stderr) => {
        clearTimeout(timer);
        try { delete window[cb]; } catch (e) {}
        resolve({ errno: errno | 0, stdout: stdout || "", stderr: stderr || "" });
      };
      try {
        window.ksu.exec(cmd, "{}", cb);
      } catch (e) {
        clearTimeout(timer);
        resolve({ errno: 1, stdout: "" });
      }
    });
  }

  function ksuQueuedExec(cmd, timeoutMs = 15000) {
    const p = ksuQueue.then(() => ksuRawExec(cmd, timeoutMs));
    ksuQueue = p.catch(() => {});
    return p;
  }

  function shArg(s) {
    return "'" + String(s ?? "").replace(/'/g, "'\"'\"'") + "'";
  }

  async function ksuFallbackApi(method, path, bodyObj) {
    if (!HAS_KSU) return { ok: false, err: "no_backend" };
    const cleanPath = path.split("?")[0];
    if (method === "GET") {
      if (cleanPath === "/api/live") {
        const r = await ksuRawExec(`mkdir -p ${RT_DIR} && touch ${RT_DIR}/webui_open && (cat ${RT_DIR}/live.json 2>/dev/null || cat ${LEGACY_DATA}/live.json 2>/dev/null || echo "{}")`, 4000);
        try { return JSON.parse(r.stdout || "{}"); } catch (e) { return {}; }
      }
      if (cleanPath === "/api/state") {
        const r = await ksuQueuedExec(`mkdir -p ${RT_DIR} && touch ${RT_DIR}/webui_open && (cat ${RT_DIR}/state.json 2>/dev/null || ${KSU_RUN_CTL} status)`, 10000);
        try { return JSON.parse(r.stdout || "{}"); } catch (e) { return { ok: false }; }
      }
      if (cleanPath === "/api/telemetry") {
        const r = await ksuRawExec(`cat ${RT_DIR}/telemetry.json 2>/dev/null || cat ${LEGACY_DATA}/telemetry.json 2>/dev/null || echo "{}"`, 4000);
        try { return JSON.parse(r.stdout || "{}"); } catch (e) { return {}; }
      }
      const map = {
        "/api/apps": "list_apps",
        "/api/game/state": "game_state",
        "/api/hib/state": "hibernate_state",
        "/api/doze/whitelist": "doze_whitelist",
        "/api/battery_details": "battery_details",
        "/api/firewall/state": "firewall_state",
        "/api/adblock/state": "adblock_state",
        "/api/appctrl/state": "appctrl_state",
      };
      if (map[cleanPath]) {
        const r = await ksuQueuedExec(`${KSU_RUN_CTL} ${map[cleanPath]}`, 20000);
        try { return JSON.parse(r.stdout || "{}"); } catch (e) { return { ok: false }; }
      }
      if (cleanPath === "/api/appctrl/detail") {
        const m = /[?&]pkg=([^&]+)/.exec(path);
        const pkg = m ? decodeURIComponent(m[1]) : "";
        const r = await ksuQueuedExec(`${KSU_RUN_CTL} appctrl_detail ${shArg(pkg)}`, 12000);
        try { return JSON.parse(r.stdout || "{}"); } catch (e) { return { ok: false }; }
      }
      if (cleanPath === "/api/app/meta") {
        const lblPath = "/data/adb/flow_engine/run/app_labels.json";
        const force = path.includes("force=1");
        const cmd = force
          ? `${KSU_RUN_CTL} sync_app_meta >/dev/null 2>&1; cat ${lblPath} 2>/dev/null || echo "{}"`
          : `[ -s ${lblPath} ] || ${KSU_RUN_CTL} sync_app_meta >/dev/null 2>&1; cat ${lblPath} 2>/dev/null || echo "{}"`;
        const r = await ksuQueuedExec(cmd, 25000);
        try {
          const parsed = JSON.parse(r.stdout || "{}");
          if (parsed && typeof parsed === "object" && !Array.isArray(parsed)) {
            if (parsed.labels && typeof parsed.labels === "object") return { ok: true, labels: parsed.labels };
            return { ok: true, labels: parsed };
          }
        } catch (e) {}
        return { ok: false, err: "meta_unavailable", labels: {} };
      }
      if (cleanPath === "/api/memory") {
        return { ok: false, err: "companion_only" };
      }
      return { ok: false, err: "companion_only" };
    }

    if (cleanPath === "/api/ctl" && bodyObj && bodyObj.cmd) {
      const args = [bodyObj.cmd].concat(bodyObj.args || []).map(shArg).join(" ");
      const ctlTmo = (bodyObj.cmd === "maintenance" || bodyObj.cmd === "adblock_update") ? 120000 : 95000;
      const r = await ksuQueuedExec(`${KSU_RUN_CTL} ${args}`, ctlTmo);
      try {
        const parsed = JSON.parse(r.stdout || "{}");
        return parsed;
      } catch (e) {
        return { ok: false, err: r.errno === 0 ? "bad_json" : `exit_${r.errno}` };
      }
    }
    if (cleanPath === "/api/hib/now") {
      const mode = (bodyObj && bodyObj.mode) ? bodyObj.mode : "auto";
      const r = await ksuQueuedExec(`${KSU_RUN_CTL} hibernate_now ${shArg(mode)}`, 25000);
      try { return JSON.parse(r.stdout || "{}"); } catch (e) { return { ok: r.errno === 0 }; }
    }
    if (cleanPath === "/api/memory/action" && bodyObj) {
      if (bodyObj.action === "force_stop" && bodyObj.pkg) {
        const r = await ksuQueuedExec(`am force-stop ${shArg(bodyObj.pkg)}`, 6000);
        return { ok: r.errno === 0, action: "force_stop", pkg: bodyObj.pkg };
      }
      if ((bodyObj.action === "freeze" || bodyObj.action === "unfreeze") && bodyObj.pkg) {
        const r = await ksuQueuedExec(`${KSU_RUN_CTL} freeze_toggle ${shArg(bodyObj.pkg)} ${shArg(bodyObj.action)}`, 8000);
        try { return JSON.parse(r.stdout || "{}"); } catch (e) { return { ok: r.errno === 0 }; }
      }
      if (bodyObj.action === "trim") {
        await ksuQueuedExec("sync; echo 1 > /proc/sys/vm/drop_caches", 4000);
        return { ok: true, action: "trim", freed_mb: 0 };
      }
    }
    return { ok: false, err: "companion_only" };
  }

  async function apiGet(path) {
    if (HAS_NATIVE) return await nativeCall("GET", path, null);
    return await ksuFallbackApi("GET", path, null);
  }

  async function apiPost(path, bodyObj) {
    if (HAS_NATIVE) return await nativeCall("POST", path, bodyObj || {});
    return await ksuFallbackApi("POST", path, bodyObj || {});
  }

  async function ctl(cmd, ...args) {
    const r = await apiPost("/api/ctl", { cmd, args: args.map(String) });
    return r;
  }

  function nativeOpenFile(filePath, mimeType = "") {
    return new Promise((resolve) => {
      if (!alive || !HAS_NATIVE || typeof window.FlowNative.openFile !== "function") {
        resolve({ ok: false, err: "no_native" });
        return;
      }
      const id = "cb_" + (cbSeq++);
      const timer = setTimeout(() => {
        if (pendingCbs.has(id)) {
          pendingCbs.delete(id);
          resolve({ ok: false, err: "timeout" });
        }
      }, 65000);
      pendingCbs.set(id, (res) => {
        clearTimeout(timer);
        resolve(res);
      });
      try {
        window.FlowNative.openFile(id, filePath, mimeType);
      } catch (e) {
        clearTimeout(timer);
        pendingCbs.delete(id);
        resolve({ ok: false, err: "bridge_error" });
      }
    });
  }

  async function saveConf(key, val) {
    const r = await ctl("set_conf", key, val);
    if (!r || !r.ok) {
      showToast(t("toast.save_failed"));
    } else if (lastStateData && lastStateData.ok && lastStateData.config) {
      lastStateData.config[key] = r.value !== undefined ? r.value : val;
      try { localStorage.setItem(CACHE_KEY_INIT, JSON.stringify(lastStateData)); } catch (e) {}
    }
    return r;
  }

  /* ---- App Metadata Hydration (Companion IPC & KSU WebUI) ---- */
  function hydrateKsuLabels(includeSystem = false) {
    if (appsMetaLoaded || !HAS_KSU || typeof window.ksu.listPackages !== "function") return;
    try {
      const pkgs = JSON.parse(window.ksu.listPackages(includeSystem ? "all" : "user") || "[]");
      if (Array.isArray(pkgs) && pkgs.length && typeof window.ksu.getPackagesInfo === "function") {
        for (let i = 0; i < pkgs.length; i += 40) {
          const infos = JSON.parse(window.ksu.getPackagesInfo(JSON.stringify(pkgs.slice(i, i + 40))) || "[]");
          infos.forEach((inf) => {
            if (inf && inf.packageName && inf.appLabel && inf.appLabel !== inf.packageName) {
              appMeta.set(inf.packageName, { label: inf.appLabel });
            }
          });
        }
        appsMetaLoaded = true;
      }
    } catch (e) {}
  }

  function refreshVisibleAppLists() {
    syncOverviewAndToggles();
    if (lastLiveData) {
      const perf = lastLiveData.perf || {};
      if (perf.game_active) renderLive(lastLiveData);
    }
    if (lastBattDetails && $("page-power")?.classList.contains("active")) renderBatteryDetails(lastBattDetails);
    else if (appDrainItems.length) renderAppDrainList();
    if (gameStateCache || allAppsList.length) renderGames();
    if (hibStateCache || allAppsList.length) renderHibApps();
    if (dozeCache) renderDozeApps();
    if (memDataCache && !$("view-memory")?.classList.contains("hidden")) renderMemProcs();
    if (!$("view-storage")?.classList.contains("hidden")) {
      renderStorageBreakdown(storBreakCache);
      renderCxExplorer();
      if (anAppsCache) renderAnalyzeApps();
      if (cleanScanCache) renderCleanTab();
    }
    if ($("page-system")?.classList.contains("active") && $("sys-guard")?.classList.contains("active")) {
      if (guardAdbCache) renderAdblockCard();
      if (guardFwCache) renderFirewallList();
      if (guardAcCache) renderAppCtrlList();
    }
  }

  async function loadAppMeta(force = false) {
    hydrateKsuLabels(true);
    if (!force && appMetaPromise) return appMetaPromise;
    if (!force && appMeta.size >= 20) return true;
    appMetaPromise = (async () => {
      try {
        const res = await apiGet("/api/app/meta" + (force ? "?force=1" : ""));
        if (res && res.labels && typeof res.labels === "object") {
          let added = 0;
          for (const pkg in res.labels) {
            if (Object.prototype.hasOwnProperty.call(res.labels, pkg)) {
              const lbl = String(res.labels[pkg] || "").trim();
              if (lbl && lbl !== pkg) {
                appMeta.set(pkg, { label: lbl });
                added++;
              }
            }
          }
          if (added > 0) refreshVisibleAppLists();
          return true;
        }
      } catch (e) {}
      return false;
    })();
    try {
      return await appMetaPromise;
    } finally {
      appMetaPromise = null;
    }
  }

  /* ---- Theme & Language ---- */
  function getEffectiveTheme() {
    if (curTheme === "light" || curTheme === "dark") return curTheme;
    try {
      if (window.matchMedia && window.matchMedia("(prefers-color-scheme: light)").matches) return "light";
    } catch (e) {}
    return "dark";
  }

  function syncThemeButton(eff) {
    const ico = $("theme-ico");
    if (ico) {
      ico.innerHTML = eff === "dark"
        ? '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M4.93 19.07l1.41-1.41M17.66 6.34l1.41-1.41"/>'
        : '<path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/>';
    }
  }

  function applyTheme(mode) {
    curTheme = (mode === "light" || mode === "dark") ? mode : "auto";
    try { localStorage.setItem(CACHE_KEY_THEME, curTheme); } catch (e) {}
    const eff = getEffectiveTheme();
    document.body.classList.toggle("theme-light", eff === "light");
    setActiveSeg("theme-seg", "data-th", curTheme);
    syncThemeButton(eff);
    if (HAS_NATIVE && typeof window.FlowNative.setThemeColors === "function") {
      try { window.FlowNative.setThemeColors(eff === "light"); } catch (e) {}
    }
    requestAnimationFrame(() => {
      drawChart();
      if (lastLiveData?.perf) renderOverviewCpu(lastLiveData.perf, false);
    });
  }

  function refreshLocalizedStateLabels(d) {
    if (!d || !d.ok) return;
    const caps = d.capabilities || {};
    const cfg = d.config || {};
    const kb = $("hero-kernel-badge");
    if (kb) {
      const kv = String(d.kernel_version || "");
      kb.textContent = kv.includes("Flow-X") ? t("hero.flow_x_synced") : (d.is_flow_kernel ? t("hero.flow_kernel_synced") : t("hero.compat_mode"));
      kb.className = d.is_flow_kernel ? "pill ok" : "pill warn";
    }
    setText("ab-bypass", caps.bypass_supported ? (caps.bypass_method || t("ab.supported")) : t("ab.unsupported"));
    setText("ab-daemon", d.daemon_pid > 0 ? t("ab.active", { pid: d.daemon_pid }) : t("ab.pending"));
    setText("ab-root", HAS_NATIVE ? t("ab.local_ipc") : (caps.root_mgr_label || "WebUI"));
    setText("bypass-modal-node", caps.bypass_supported ? t("ab.node_prefix", { node: caps.bypass_method }) : t("ab.not_supported"));
    if ($("bypass-unsupported-note")) {
      $("bypass-unsupported-note").textContent = t("bypass.unsupported_note");
    }
    const kernProf = cfg.kernel_profile || "flow_default";
    setText("kern-prof-sub", t("kern.profile_sub", { prof: kernProf }));
    setText("lbl-p0-cluster", caps.little_label || t("kern.little"));
    setText("lbl-p6-cluster", caps.big_label || t("kern.big"));
    setText("lbl-gpu-cluster", caps.gpu_label || t("kern.gpu"));
  }

  function applyLang(lang, announce = false) {
    const chosen = i18n.setLang(lang);
    setActiveSeg("lang-seg", "data-lang", chosen);
    const activeSortBtn = $("drain-sort-menu")?.querySelector("button.active");
    if (activeSortBtn) setText("drain-sort-lbl", activeSortBtn.textContent);
    updateSaverDesc();
    updateGbDesc();
    if (lastStateData) {
      refreshLocalizedStateLabels(lastStateData);
      renderSessionHistory(lastStateData);
    }
    if (lastLiveData) renderLive(lastLiveData);
    else syncOverviewAndToggles();
    syncTelMetricUi();
    if (lastTelData) drawChart();
    if (lastBattDetails) renderBatteryDetails(lastBattDetails);
    syncGuardCollapseButtons();
    if (gameStateCache || allAppsList.length) renderGames();
    if (hibStateCache || allAppsList.length) renderHibApps();
    if (dozeCache) renderDozeApps();
    if (storBreakCache) renderStorageBreakdown(storBreakCache);
    if (!$("view-storage")?.classList.contains("hidden")) renderCxExplorer();
    if (cleanScanCache) renderCleanTab();
    if (guardAdbCache || lastStateData) renderAdblockCard();
    if (guardFwCache) renderFirewallList();
    if (guardAcCache) renderAppCtrlList();
    if (memDataCache && !$("view-memory")?.classList.contains("hidden")) renderMemProcs();
    renderUpdateBanner();
    renderUpdateSettingsStatus();
    if (latestUpdateInfo && !$("update-changelog-modal")?.classList.contains("hidden")) {
      setText("upd-cl-title", t("upd.changelog_ver", { ver: latestUpdateInfo.version }));
    }
    if (announce) {
      saveConf("ui_lang", chosen);
      showToast(t("toast.lang_changed"));
    }
  }

  function saveLastRoute(tabId, subId) {
    try {
      sessionStorage.setItem("fe_last_route", JSON.stringify({
        tab: tabId,
        sub: subId || "",
        ts: Date.now(),
      }));
    } catch (e) {}
  }

  /* ---- Navigation & Android Back/Intent Hooks ---- */
  function navigateTo(tabId, subId, scrollElId) {
    // Close any modals/fullscreen views first
    ["settings-modal", "bypass-modal", "app-modal", "fx-modal", "modal-stor-app", "modal-guard-app", "update-changelog-modal", "update-action-modal"].forEach((id) => $(id)?.classList.add("hidden"));
    $("view-memory")?.classList.add("hidden");
    $("view-storage")?.classList.add("hidden");

    document.querySelectorAll(".nav-btn").forEach((b) => {
      b.classList.toggle("active", b.getAttribute("data-tab") === tabId);
    });
    document.querySelectorAll(".tab-page").forEach((p) => {
      p.classList.toggle("active", p.id === tabId);
    });
    const page = $(tabId);
    if (subId && page) {
      const bar = page.querySelector(".subtab-bar");
      if (bar) {
        bar.querySelectorAll("button").forEach((b) => {
          b.classList.toggle("active", b.getAttribute("data-sub") === subId);
        });
      }
      page.querySelectorAll(".sub-page").forEach((sp) => {
        sp.classList.toggle("active", sp.id === subId);
      });
    }
    const effSub = subId || getActiveSubId(tabId);
    saveLastRoute(tabId, effSub);
    onTabOrSubActivated(tabId, effSub);
    if (scrollElId && $(scrollElId)) {
      setTimeout(() => $(scrollElId)?.scrollIntoView({ behavior: "smooth", block: "start" }), 80);
    } else {
      window.scrollTo({ top: 0, behavior: "instant" });
    }
  }

  function getActiveTabId() {
    const el = document.querySelector(".tab-page.active");
    return el ? el.id : "page-home";
  }

  function getActiveSubId(tabId) {
    const page = $(tabId);
    const sub = page ? page.querySelector(".sub-page.active") : null;
    return sub ? sub.id : "";
  }

  function onTabOrSubActivated(tabId, subId) {
    if (tabId === "page-home") {
      if (lastLiveData?.perf) renderOverviewCpu(lastLiveData.perf, false);
    } else if (tabId === "page-power") {
      if (subId === "pwr-live" || !subId) loadAndRenderTelemetry();
      if (subId === "pwr-drain") loadBatteryDetails();
    } else if (tabId === "page-perf") {
      if (subId === "perf-gb" || !subId) loadGameSection();
    } else if (tabId === "page-system") {
      if (subId === "sys-hib" || !subId) loadHibSection();
      if (subId === "sys-doze") loadDozeSection();
      if (subId === "sys-guard") loadGuardSection();
    }
  }

  window.__flowNavigate = function (route) {
    if (!route) return;
    const parts = String(route).split(":");
    const tabMap = { home: "page-home", power: "page-power", perf: "page-perf", system: "page-system" };
    const tabId = tabMap[parts[0]] || (parts[0].startsWith("page-") ? parts[0] : "page-home");
    const subId = parts[1] || "";
    navigateTo(tabId, subId);
  };

  function handleStorageBack() {
    const storV = $("view-storage");
    if (!storV || storV.classList.contains("hidden")) return false;
    if (storMode === "browse") {
      if (cxSelected.size > 0) {
        cxSelected.clear();
        renderCxExplorer();
        return true;
      }
      if (cxPath !== "home") {
        stepCxUp();
        return true;
      }
    } else if (storMode === "analyze" && anSub === "storage" && anPath !== anVolRoot) {
      stepAnalyzeUp();
      return true;
    } else if (storMode !== "browse") {
      setStorMode("browse");
      return true;
    }
    storV.classList.add("hidden");
    return true;
  }

  window.__flowHandleBack = function () {
    for (const sid of ["drain-sort-menu", "cx-sort-menu"]) {
      const sm = $(sid);
      if (sm && !sm.classList.contains("hidden")) {
        sm.classList.add("hidden");
        return "handled";
      }
    }
    for (const mid of ["update-action-modal", "update-changelog-modal", "modal-guard-app", "modal-stor-app", "fx-modal", "app-modal", "bypass-modal", "settings-modal"]) {
      const m = $(mid);
      if (m && !m.classList.contains("hidden")) {
        if (mid === "fx-modal" && fxOpInFlight) return "handled";
        m.classList.add("hidden");
        return "handled";
      }
    }
    const memV = $("view-memory");
    if (memV && !memV.classList.contains("hidden")) {
      memV.classList.add("hidden");
      return "handled";
    }
    if (handleStorageBack()) return "handled";
    if (getActiveTabId() !== "page-home") {
      navigateTo("page-home");
      return "handled";
    }
    return "exit";
  };

  /* ---- Live Rendering ---- */
  function tempClass(val, isCpu) {
    if (!isFinite(val) || val <= 0) return "";
    if (isCpu) return val >= 65 ? "hot" : (val >= 50 ? "warm" : "");
    return val >= 42 ? "hot" : (val >= 38.5 ? "warm" : "");
  }

  function applyThermalChip(valEl, dotEl, val, isCpu) {
    if (!valEl || !dotEl) return;
    const ok = isFinite(val) && val > 0 && val < 150;
    valEl.textContent = ok ? (val.toFixed(1) + "°C") : "--°C";
    valEl.classList.remove("warm", "hot");
    dotEl.classList.remove("warm", "hot");
    if (ok) {
      const cls = tempClass(val, isCpu);
      if (cls) {
        valEl.classList.add(cls);
        dotEl.classList.add(cls);
      }
    }
  }

  function syncOverviewAndToggles() {
    const cfg = (lastStateData && lastStateData.config) || {};
    const perf = (lastLiveData && lastLiveData.perf) || {};
    const batt = (lastLiveData && lastLiveData.battery) || {};

    const hibOn = !!Number(cfg.hibernator_enabled);
    const bpOn = !!Number(cfg.bypass_charging);
    const svOn = !!Number(cfg.battery_saver_enabled) || !!perf.saver_active;
    const gbOn = !!Number(cfg.game_booster_enabled);

    $("tile-hib")?.classList.toggle("is-active", hibOn);
    setText("badge-hib", t(hibOn ? "tile.on" : "tile.off"));
    const hibCnt = hibStateCache && Array.isArray(hibStateCache.apps) ? hibStateCache.apps.length : Number(perf.hib_listed || 0);
    const hibDel = Number(cfg.hibernator_delay_min || 3);
    setText("sub-hib", t(hibOn ? "bento.hib_auto" : "bento.hib_man", { min: hibDel, n: hibCnt }));

    const bpHolding = batt.charge_state === "bypass";
    $("tile-bypass")?.classList.toggle("is-active", bpOn || bpHolding);
    setText("badge-bypass", t((bpOn || bpHolding) ? "tile.on" : "tile.off"));
    const usbType = lastLiveData?.usb_type ? String(lastLiveData.usb_type).replace(/_/g, " ") : "USB";
    setText("sub-bypass", bpHolding ? t("bento.bp_active") : (bpOn ? t("bento.bp_armed") : (lastLiveData?.usb_online ? t("bento.bp_ready", { usb: usbType }) : t("bento.bp_standby"))));

    $("tile-saver")?.classList.toggle("is-active", svOn);
    setText("badge-saver", t(svOn ? "tile.on" : "tile.off"));
    const svLvl = perf.saver_active ? (perf.saver_level || "daily") : (cfg.battery_saver_level || "daily");
    setText("sub-saver", perf.sleep_active ? t("bento.sv_sleep") : (svOn ? t(svLvl === "extreme" ? "bento.sv_ext" : "bento.sv_daily") : t("bento.sv_idle")));

    $("tile-game")?.classList.toggle("is-active", gbOn);
    setText("badge-game", t(gbOn ? "tile.on" : "tile.off"));
    const gbLvl = cfg.game_mode_level === "max" ? "competitive" : (cfg.game_mode_level || "balanced_plus");
    const gbShort = t(gbLvl === "competitive" ? "gb.prof_pro" : (gbLvl === "lite" ? "gb.prof_lite" : "gb.prof_bal"));
    setText("sub-game", perf.game_active ? t("bento.gb_boosting", { app: nicePkgLabel(perf.game_pkg) }) : (gbOn ? t("bento.gb_ready", { prof: gbShort }) : t("bento.gb_off")));
  }

  function buildCpuWavePath(coords) {
    if (!coords.length) return "";
    let d = `M${coords[0][0].toFixed(1)},${coords[0][1].toFixed(1)}`;
    for (let i = 1; i < coords.length; i++) {
      const p0 = coords[i - 1], p1 = coords[i];
      const cx = ((p0[0] + p1[0]) / 2).toFixed(1);
      d += ` C${cx},${p0[1].toFixed(1)} ${cx},${p1[1].toFixed(1)} ${p1[0].toFixed(1)},${p1[1].toFixed(1)}`;
    }
    return d;
  }

  function ensureCpuWaveSvg(svgEl) {
    if (cpuWaveNodes && cpuWaveNodes.svg === svgEl) return cpuWaveNodes;
    const ns = "http://www.w3.org/2000/svg";
    svgEl.textContent = "";
    const defs = document.createElementNS(ns, "defs");
    const grad = document.createElementNS(ns, "linearGradient");
    grad.setAttribute("id", "ovCpuGrad");
    grad.setAttribute("x1", "0");
    grad.setAttribute("y1", "0");
    grad.setAttribute("x2", "0");
    grad.setAttribute("y2", "1");
    const stopTop = document.createElementNS(ns, "stop");
    stopTop.setAttribute("offset", "0%");
    const stopBot = document.createElementNS(ns, "stop");
    stopBot.setAttribute("offset", "100%");
    grad.appendChild(stopTop);
    grad.appendChild(stopBot);
    defs.appendChild(grad);
    const areaPath = document.createElementNS(ns, "path");
    areaPath.setAttribute("fill", "url(#ovCpuGrad)");
    const linePath = document.createElementNS(ns, "path");
    linePath.setAttribute("fill", "none");
    linePath.setAttribute("stroke-width", "1.6");
    linePath.setAttribute("stroke-linecap", "round");
    linePath.setAttribute("stroke-linejoin", "round");
    svgEl.appendChild(defs);
    svgEl.appendChild(areaPath);
    svgEl.appendChild(linePath);
    cpuWaveNodes = { svg: svgEl, stopTop, stopBot, areaPath, linePath };
    cpuWaveTheme = null;
    return cpuWaveNodes;
  }

  function renderOverviewCpu(perf, pushSample = true) {
    const p = perf || {};
    if (pushSample) {
      const loadPct = Math.max(0, Math.min(100, Number(p.cpu_load_pct ?? 0)));
      const firstEmpty = cpuWaveSamples.every((v) => v === 0);
      if (firstEmpty && loadPct > 0) {
        cpuWaveSamples = new Array(24).fill(loadPct);
      } else {
        cpuWaveSamples.shift();
        cpuWaveSamples.push(loadPct);
      }
    }

    if (!$("page-home")?.classList.contains("active")) return;

    const lastVal = cpuWaveSamples[cpuWaveSamples.length - 1];
    const pctEl = $("ov-cpu-pct");
    const pctTxt = `${lastVal}%`;
    if (pctEl && pctEl.textContent !== pctTxt) pctEl.textContent = pctTxt;
    const dev = lastStateData?.capabilities?.device || "";
    const topo = p.cpu_topo || "6+2";
    const topoTxt = dev ? `${dev} • ${topo}` : topo;
    const topoEl = $("ov-cpu-topo");
    if (topoEl && topoEl.textContent !== topoTxt) topoEl.textContent = topoTxt;
    const ctemp = Number(p.cpu_temp_c || 0);
    const tempTxt = ctemp > 0 ? `${ctemp.toFixed(1)}°C` : "--°C";
    const tempEl = $("ov-cpu-temp");
    if (tempEl && tempEl.textContent !== tempTxt) tempEl.textContent = tempTxt;

    const svgEl = $("ov-cpu-wave-svg");
    if (svgEl) {
      const nodes = ensureCpuWaveSvg(svgEl);
      const eff = getEffectiveTheme();
      if (cpuWaveTheme !== eff) {
        cpuWaveTheme = eff;
        const cs = getComputedStyle(document.body);
        cpuWaveColors = {
          top: cs.getPropertyValue("--cpu-wave-top").trim() || "rgba(255,255,255,0.18)",
          bot: cs.getPropertyValue("--cpu-wave-bot").trim() || "rgba(255,255,255,0.02)",
          stroke: cs.getPropertyValue("--cpu-wave-stroke").trim() || "rgba(255,255,255,0.46)",
        };
        nodes.stopTop.setAttribute("stop-color", cpuWaveColors.top);
        nodes.stopBot.setAttribute("stop-color", cpuWaveColors.bot);
        nodes.linePath.setAttribute("stroke", cpuWaveColors.stroke);
      }
      const W = 360, H = 90;
      const coords = cpuWaveSamples.map((v, i) => [
        (i / (cpuWaveSamples.length - 1)) * W,
        H - 6 - (Math.min(100, Math.max(3, v)) / 100) * (H - 12),
      ]);
      const pathD = buildCpuWavePath(coords);
      const areaD = `${pathD} L${W},${H} L0,${H} Z`;
      nodes.areaPath.setAttribute("d", areaD);
      nodes.linePath.setAttribute("d", pathD);
    }

    const coresEl = $("ov-cpu-cores");
    if (coresEl && Array.isArray(p.cpu_cores_mhz) && p.cpu_cores_mhz.length) {
      const n = p.cpu_cores_mhz.length;
      if (cpuCoreNodes.length !== n) {
        const frag = document.createDocumentFragment();
        cpuCoreNodes = [];
        for (let i = 0; i < n; i++) {
          const cell = document.createElement("div");
          cell.className = "core-cell";
          const idEl = document.createElement("span");
          idEl.className = "core-id";
          const freqEl = document.createElement("span");
          freqEl.className = "core-freq";
          cell.appendChild(idEl);
          cell.appendChild(freqEl);
          frag.appendChild(cell);
          cpuCoreNodes.push({ cell, idEl, freqEl });
        }
        coresEl.textContent = "";
        coresEl.appendChild(frag);
      }
      const bigMask = Number(p.cpu_big_mask ?? 0xC0);
      for (let idx = 0; idx < n; idx++) {
        const mhz = Number(p.cpu_cores_mhz[idx] || 0);
        const isBig = (bigMask & (1 << idx)) !== 0;
        const isHot = mhz >= 2000;
        const lbl = (isBig ? "B" : "C") + idx;
        const freqTxt = mhz > 0 ? `${mhz} MHz` : "OFF";
        const node = cpuCoreNodes[idx];
        node.cell.classList.toggle("big", isBig);
        node.cell.classList.toggle("hot", isHot);
        if (node.idEl.textContent !== lbl) node.idEl.textContent = lbl;
        if (node.freqEl.textContent !== freqTxt) node.freqEl.textContent = freqTxt;
      }
    }
  }

  function formatAndroidVer(sdk) {
    const n = Number(sdk || 0);
    const map = { 30: "11", 31: "12", 32: "12L", 33: "13", 34: "14", 35: "15", 36: "16", 37: "17" };
    if (map[n]) return `Android ${map[n]}`;
    return n > 0 ? `SDK ${n}` : "";
  }

  function buildHeroIdleDesc() {
    const st = lastStateData || {};
    const parts = [];
    const dev = String(st.device || st.capabilities?.device || "").trim();
    if (dev) parts.push(dev);
    const andVer = formatAndroidVer(st.sdk_int);
    if (andVer) parts.push(andVer);
    return parts.join(" • ");
  }

  function renderLive(live) {
    if (!live || !alive) return;
    lastLiveData = live;

    const batt = live.battery || {};
    const cyc = live.cycle || {};
    const perf = live.perf || {};
    const mem = live.memory || {};
    const stor = live.storage || {};

    const curUsb = !!live.usb_online;
    const usbTransition = telModeAutoInit && (curUsb !== lastUsbOnline);
    if (!telModeAutoInit || usbTransition) {
      telModeAutoInit = true;
      lastUsbOnline = curUsb;
      telMode = curUsb ? "chg" : "dis";
      telScrubFrac = null;
      setActiveSeg("tel-mode-seg", "data-telmode", telMode);
      if (lastTelData) {
        lastTelData.usb_online = curUsb;
        renderTelemetry(lastTelData);
      }
      if (usbTransition) {
        loadAndRenderTelemetry();
        apiGet("/api/state").then((st) => { if (st && st.ok) applyState(st); }).catch(() => {});
      }
    }

    const daemonDescEl = $("hero-daemon-desc");
    if (live.daemon_pid > 0) {
      setText("top-subtitle", t("topbar.sub_active"));
      let dMsg = "";
      if (perf.game_active) {
        dMsg = t("hero.daemon_game", { app: nicePkgLabel(perf.game_pkg) });
      } else if (perf.sleep_active) {
        dMsg = t("hero.daemon_sleep");
      } else if (perf.saver_active) {
        const sLbl = t(perf.saver_level === "extreme" ? "saver.extreme" : "saver.daily");
        dMsg = t(perf.doze_forced ? "hero.daemon_saver_doze" : "hero.daemon_saver", { lvl: sLbl });
      } else {
        dMsg = buildHeroIdleDesc();
      }
      if (daemonDescEl) {
        if (dMsg) {
          daemonDescEl.textContent = dMsg;
          daemonDescEl.classList.remove("hidden");
        } else {
          daemonDescEl.textContent = "";
          daemonDescEl.classList.add("hidden");
        }
      }
    } else {
      setText("top-subtitle", t("topbar.sub_waiting"));
      if (daemonDescEl) {
        daemonDescEl.textContent = t("hero.daemon_pending");
        daemonDescEl.classList.remove("hidden");
      }
    }

    const modePill = $("hero-mode-pill");
    if (modePill) {
      if (perf.game_active) {
        const tStage = Number(perf.game_thermal_stage || 0);
        let txt = tStage > 0 ? t("mode.game_boost_therm", { s: tStage }) : t("mode.game_boost");
        if (perf.game_thermal_unlock_active) txt += " • Thermal Unlock";
        if (perf.game_net_boost_active) txt += " • Net";
        modePill.textContent = txt;
        modePill.className = perf.game_thermal_failsafe ? "pill warn" : "pill accent";
      } else if (perf.sleep_active) {
        modePill.textContent = t("mode.auto_sleep");
        modePill.className = "pill accent";
      } else if (perf.saver_active) {
        modePill.textContent = t(perf.saver_level === "extreme" ? "mode.extreme_saver" : "mode.daily_saver");
        modePill.className = "pill ok";
      } else if (batt.charge_state === "bypass") {
        modePill.textContent = t("mode.bypass_active");
        modePill.className = "pill accent";
      } else {
        modePill.className = "pill accent hidden";
      }
    }

    const ma = Number(batt.current_ma || 0);
    const maStr = `${ma > 0 ? "+" : ""}${ma} mA`;
    const subStr = `${Number(batt.power_w || 0).toFixed(2)} W • ${Number(batt.voltage_mv || 0).toLocaleString()} mV`;
    setText("hero-soc-val", `${batt.capacity ?? "--"}%`);
    const csMap = {
      charging: "chgstate.charging",
      bypass: "chgstate.bypass",
      thermal_cooldown: "chgstate.thermal_cooldown",
      limit_reached: "chgstate.limit_reached",
      discharging: "chgstate.discharging",
    };
    const stateTxt = (live.usb_online && live.usb_type && live.usb_type !== "None" && batt.charge_state === "charging")
      ? live.usb_type.replace(/_/g, " ")
      : t(csMap[batt.charge_state] || "chgstate.discharging");
    setText("hero-soc-state", stateTxt);
    setText("hero-live-ma", maStr);
    setText("hero-live-sub", subStr);

    const etaSec = Number(batt.eta_sec ?? -1);
    const etaTgt = Number(batt.eta_target ?? -1);
    const heroEta = $("hero-soc-eta");
    const telEta = $("tel-eta-pill");
    if (etaSec > 0) {
      const durStr = etaSec >= 60 ? fmtDurShort(etaSec) : `<1${t("unit.m")}`;
      const eTxt = etaTgt > 0 ? t("eta.to_pct", { dur: durStr, pct: etaTgt }) : t("eta.left", { dur: durStr });
      if (heroEta) { heroEta.textContent = eTxt; heroEta.classList.remove("hidden"); }
      if (telEta) { telEta.textContent = eTxt; telEta.classList.remove("hidden"); }
    } else {
      heroEta?.classList.add("hidden");
      if (telEta) {
        telEta.textContent = HAS_NATIVE ? t("hero.live_rate") : "Live";
        telEta.classList.toggle("hidden", !live.usb_online);
      }
    }

    const tb = Number(batt.temp_c || 0);
    const tc = Number(perf.cpu_temp_c || 0);
    const ts = Number(perf.skin_temp_c || 0);
    applyThermalChip($("val-temp-batt"), $("dot-batt"), tb, false);
    applyThermalChip($("val-temp-cpu"), $("dot-cpu"), tc, true);
    applyThermalChip($("val-temp-skin"), $("dot-skin"), ts, false);
    renderOverviewCpu(perf);

    // Overview RAM & Storage cards
    const mt = Number(mem.mem_total_mb || 0);
    const maMb = Number(mem.mem_avail_mb || 0);
    const stTot = Number(mem.swap_total_mb || 0);
    const stFre = Number(mem.swap_free_mb || 0);
    if (mt > 0) {
      const pct = Math.min(100, Math.max(0, Math.round(((mt - maMb) / mt) * 100)));
      setText("ram-pct", `${pct}%`);
      setText("ram-val", `${maMb.toLocaleString()} MB`);
      setText("ram-sub", stTot > 0 ? t("ram.zram_free", { gb: (stFre / 1024).toFixed(2) }) : t("ram.used_sub", { mb: (mt - maMb).toLocaleString() }));
      if ($("ram-bar")) $("ram-bar").style.width = `${pct}%`;
    }
    if (Number(stor.total_gb || 0) > 0) {
      setText("ov-stor-pct", `${stor.used_pct}%`);
      setText("ov-stor-free", `${Number(stor.free_gb).toFixed(1)} GB`);
      setText("ov-stor-sub", `${Number(stor.used_gb).toFixed(1)} / ${Number(stor.total_gb).toFixed(1)} GB`);
      if ($("ov-stor-bar")) $("ov-stor-bar").style.width = `${stor.used_pct}%`;
    }

    // Power > Live readouts + chart live append
    setText("tel-ma", maStr);
    setText("tel-sub", subStr);
    setText("tel-tbatt", tb > 0 ? `${tb.toFixed(1)}°C` : "--°C");
    setText("tel-tcpu", tc > 0 ? `${tc.toFixed(1)}°C` : "--°C");
    setText("tel-tskin", ts > 0 ? `${ts.toFixed(1)}°C` : "--°C");
    setText("tel-usb-lbl", stateTxt);

    if (lastTelData) {
      const streamKey = live.usb_online ? "chg" : "dis";
      lastTelData.usb_online = !!live.usb_online;
      const stObj = lastTelData[streamKey];
      if (stObj && Array.isArray(stObj.fine)) {
        const nowTs = Number(live.ts || Math.floor(Date.now() / 1000));
        const lastPt = stObj.fine[stObj.fine.length - 1];
        if (!lastPt || nowTs > lastPt[0]) {
          const sameSignMa = live.usb_online ? (ma > 0 ? ma : 0) : (ma < 0 ? -ma : 0);
          stObj.fine.push([nowTs, sameSignMa, Math.round(Number(batt.power_w || 0) * 100), Math.round(tb * 10)]);
          if (stObj.fine.length > 720) stObj.fine.shift();
          stObj.end_ts = nowTs;
          lastTelData.ts = nowTs;
          if ($("page-power")?.classList.contains("active") && $("pwr-live")?.classList.contains("active") && telMode === streamKey) {
            renderTelemetry(lastTelData);
          }
        }
      }
    }

    // Cycle Stats + Proportional Bar
    const sotSec = Number(cyc.sot_sec || 0);
    const offSec = Number(cyc.screen_off_sec || 0);
    const deepSec = Math.min(offSec, Number(cyc.deep_sleep_sec || 0));
    const awakeSec = Math.max(0, offSec - deepSec);
    const totCycSec = Math.max(1, sotSec + deepSec + awakeSec);
    const hasCycData = (sotSec + offSec) > 0;
    setText("cyc-hero-sot", fmtDur(sotSec));
    setText("cyc-elapsed", fmtDur(sotSec + offSec));
    setText("cyc-deep-pct", offSec > 5 ? `${Number(cyc.deep_sleep_pct || 0).toFixed(1)}%` : "--%");
    const stSoc = Number(cyc.start_soc || 0);
    setText("cyc-sub", stSoc > 0 ? t("cyc.sub_soc", { soc: stSoc }) : t("cyc.sub"));
    setText("cyc-start-pill", stSoc > 0 ? `${stSoc}% → ${batt.capacity ?? "--"}%` : `${batt.capacity ?? "--"}%`);
    if ($("cyc-bar-sot")) $("cyc-bar-sot").style.width = hasCycData ? `${((sotSec / totCycSec) * 100).toFixed(1)}%` : "0%";
    if ($("cyc-bar-deep")) $("cyc-bar-deep").style.width = hasCycData ? `${((deepSec / totCycSec) * 100).toFixed(1)}%` : "0%";
    if ($("cyc-bar-awake")) $("cyc-bar-awake").style.width = hasCycData ? `${((awakeSec / totCycSec) * 100).toFixed(1)}%` : "0%";
    setText("cyc-leg-sot", t("cyc.leg_sot", { dur: fmtDur(sotSec) }));
    setText("cyc-leg-deep", t("cyc.leg_deep", { dur: fmtDur(deepSec) }));
    setText("cyc-leg-awake", t("cyc.leg_awake", { dur: fmtDur(awakeSec) }));

    setText("cyc-sot", fmtDur(sotSec));
    setText("cyc-sot-rate", fmtRate(cyc.sot_pct_hr));
    setText("cyc-off", fmtDur(offSec));
    setText("cyc-off-rate", fmtRate(cyc.off_pct_hr));
    setText("cyc-sleep", fmtDur(cyc.deep_sleep_sec || 0));
    const dsRate = Number(cyc.deep_sleep_pct_hr ?? -1);
    setText("cyc-sleep-rate", dsRate >= 0 ? fmtRate(dsRate) : ((cyc.screen_off_sec || 0) > 10 ? `${Number(cyc.deep_sleep_pct || 0).toFixed(1)}%` : "--"));
    setText("cyc-sotma", Number(cyc.avg_sot_ma || 0) > 0 ? `${cyc.avg_sot_ma} mA` : "--");
    setText("cyc-offma", Number(cyc.avg_off_ma || 0) > 0 ? `${cyc.avg_off_ma} mA` : "--");
    setText("cyc-peak", Number(cyc.peak_temp_c || 0) > 0 ? `${Number(cyc.peak_temp_c).toFixed(1)}°C` : "--");

    // Charging Bypass Meter
    const bpStateTxt = batt.charge_state === "bypass"
      ? t(perf.game_active ? "bp.state_game" : "bp.state_true")
      : (batt.charge_state === "limit_reached"
        ? t("bp.state_lim")
        : (batt.charge_state === "thermal_cooldown"
          ? t("bp.state_therm")
          : t(live.usb_online ? "bp.state_chg" : "bp.state_unplug")));
    setText("chg-bypass-state", bpStateTxt);
    setText("chg-bypass-ma", maStr);

    fullOnceActive = !!batt.full_once;
    const fullBtn = $("btn-full-once");
    if (fullBtn) {
      fullBtn.classList.toggle("active-ok", fullOnceActive);
      fullBtn.textContent = t(fullOnceActive ? "chg.full_once_cancel" : "chg.full_once");
    }

    // Saver & Sleep status pills
    const svPill = $("saver-status-pill");
    if (svPill) {
      if (perf.game_active) { svPill.textContent = t("toast.game_paused"); svPill.className = "pill accent"; }
      else if (perf.saver_active) { svPill.textContent = t(perf.saver_level === "extreme" ? "toast.extreme_on" : "toast.daily_on"); svPill.className = "pill ok"; }
      else svPill.className = "pill ok hidden";
    }
    const slPill = $("sleep-status-pill");
    if (slPill) {
      slPill.textContent = t("mode.auto_sleep");
      slPill.classList.toggle("hidden", !perf.sleep_active);
    }

    // Performance > Kernel Live Clocks
    setText("live-p0-mhz", perf.cpu_little_mhz ? `${Number(perf.cpu_little_mhz).toLocaleString()} MHz` : "--");
    setText("live-p6-mhz", perf.cpu_big_mhz ? `${Number(perf.cpu_big_mhz).toLocaleString()} MHz` : "--");
    setText("live-gpu-mhz", perf.gpu_mhz ? `${perf.gpu_mhz} MHz • ${perf.gpu_busy_pct || 0}%` : "--");

    // Battery Health summary
    const hSamples = Number(batt.health_samples || 0);
    if (prevHealthSamples < 0) prevHealthSamples = hSamples;
    else if (hSamples > prevHealthSamples) {
      prevHealthSamples = hSamples;
      loadBatteryDetails(true);
    }
    const rhPct = Number(batt.real_health_pct || 0);
    const rhMah = Number(batt.real_health_mah || 0);
    const dMah = Number(batt.design_mah || 5020);
    const minDsoc = Number(batt.health_min_dsoc || 35);
    if (hSamples > 0 && rhMah > 0) {
      setText("real-health-pct", `${rhPct.toFixed(1)}%`);
      if (batt.health_active) {
        const ds = Math.max(0, Number(batt.health_sess_peak || 0) - Number(batt.health_sess_start || 0));
        const progTxt = ds >= minDsoc
          ? t("bh.live_ready", { s: batt.health_sess_start || 0, e: batt.health_sess_peak || 0, d: ds })
          : t("bh.live_prog", { s: batt.health_sess_start || 0, e: batt.health_sess_peak || 0, d: ds, min: minDsoc });
        setText("real-health-mah", `${Math.round(rhMah).toLocaleString()} mAh (${hSamples}x) • ${progTxt}`);
      } else {
        setText("real-health-mah", `${Math.round(rhMah).toLocaleString()} / ${dMah.toLocaleString()} mAh (${hSamples}x)`);
      }
    } else if (batt.health_active) {
      const ds = Math.max(0, Number(batt.health_sess_peak || 0) - Number(batt.health_sess_start || 0));
      setText("real-health-pct", t("bh.calibrating"));
      const progTxt = ds >= minDsoc
        ? t("bh.live_ready", { s: batt.health_sess_start || 0, e: batt.health_sess_peak || 0, d: ds })
        : t("bh.live_prog", { s: batt.health_sess_start || 0, e: batt.health_sess_peak || 0, d: ds, min: minDsoc });
      setText("real-health-mah", `${progTxt} • ${t("bh.live_mah", { mah: Math.round(batt.health_sess_mah || 0) })}`);
    } else {
      setText("real-health-pct", `${Number(batt.chip_health_pct || 100).toFixed(1)}%`);
      setText("real-health-mah", t("bh.need_session", { mah: Number(batt.chip_full_mah || dMah).toLocaleString(), min: minDsoc }));
    }
    setText("chip-health-val", `${Number(batt.chip_full_mah || 0).toLocaleString()} mAh`);
    const cycN = Number(batt.cycle_count || 0);
    const cycPfx = cycN > 0 ? t("bh.cycles_suffix", { cyc: cycN }) : "";
    setText("chip-cycle-val", `${cycPfx}${Number(batt.chip_health_pct || 100).toFixed(1)}%`);

    syncOverviewAndToggles();
  }

  /* ---- Full State Hydration ---- */
  function fillSelect(sel, items, selectedVal, fmt) {
    if (!sel) return;
    sel.innerHTML = "";
    items.forEach((v) => {
      const opt = document.createElement("option");
      opt.value = String(v);
      opt.textContent = fmt ? fmt(v) : String(v);
      if (String(v) === String(selectedVal)) opt.selected = true;
      sel.appendChild(opt);
    });
    sel.dataset.lastVal = sel.value || "";
  }

  function updateSaverDesc() {
    const seg = $("saver-lvl-seg");
    const activeBtn = seg ? seg.querySelector("button.active") : null;
    const lvl = activeBtn ? activeBtn.getAttribute("data-slvl") : "daily";
    setText("saver-desc", t(lvl === "extreme" ? "saver.desc_extreme" : "saver.desc_daily"));
  }

  function updateGbDesc() {
    const seg = $("gb-prof-seg");
    const activeBtn = seg ? seg.querySelector("button.active") : null;
    const p = activeBtn ? activeBtn.getAttribute("data-gb") : "balanced_plus";
    const keyMap = {
      lite: "gb.desc_lite",
      balanced_plus: "gb.desc_bal",
      competitive: "gb.desc_pro",
    };
    setText("gb-desc", t(keyMap[p] || "gb.desc_bal"));
  }

  function renderSessionHistory(d) {
    const box = $("hist-list");
    if (!box || !d) return;
    setActiveSeg("hist-filter-seg", "data-hf", histFilter);
    const chg = Array.isArray(d.charge_history) ? d.charge_history : [];
    const dis = Array.isArray(d.cycle_history) ? d.cycle_history : [];
    const rows = [];
    if (histFilter === "all" || histFilter === "chg") {
      chg.forEach((c) => rows.push({ kind: "chg", sortTs: Number(c.end_ts || c.start_ts || 0), d: c }));
    }
    if (histFilter === "all" || histFilter === "dis") {
      dis.forEach((c) => rows.push({ kind: "dis", sortTs: Number(c.ts || c.start_ts || 0), d: c }));
    }
    rows.sort((a, b) => b.sortTs - a.sortTs);
    if (!rows.length) {
      const ek = histFilter === "chg" ? "chist.empty_chg" : (histFilter === "dis" ? "chist.empty_dis" : "chist.empty_all");
      box.innerHTML = `<div class="empty-note">${escHtml(t(ek))}</div>`;
      return;
    }
    box.innerHTML = rows.slice(0, 30).map((it) => {
      const c = it.d;
      if (it.kind === "chg") {
        const dsoc = Math.max(0, Number(c.end_soc || 0) - Number(c.start_soc || 0));
        const usbTag = c.usb_type && c.usb_type !== "None" && c.usb_type !== "-" ? ` • ${c.usb_type.replace(/_/g, " ")}` : "";
        const endTag = c.end_tag && c.end_tag !== "-" ? ` (${c.end_tag})` : "";
        const tempTxt = Number(c.peak_temp_c || 0) > 0 ? ` • ${Number(c.peak_temp_c).toFixed(1)}°C` : "";
        return `<div class="detail-row">
          <div class="row-txt">
            <div class="row-title"><span class="hist-badge chg">${escHtml(t("chist.badge_chg"))}</span><span class="row-title-txt">${escHtml(fmtDateShort(c.end_ts || c.start_ts))} • ${c.start_soc}% → ${c.end_soc}% (+${dsoc}%)${escHtml(usbTag)}${escHtml(endTag)}</span></div>
            <div class="row-sub tnum">${escHtml(t("hist.item_chg", { dur: fmtDur(c.dur_sec), mah: Math.round(c.mah_gained || 0), w: Number(c.avg_w || 0).toFixed(1), pw: Number(c.peak_w || 0).toFixed(1) }))}${escHtml(tempTxt)}</div>
          </div>
          <span class="pill ok tnum">${Math.round(c.avg_ma || 0)} mA</span>
        </div>`;
      }
      const disExtras = [];
      if (Number(c.used_mah || 0) > 0) disExtras.push(`-${Math.round(c.used_mah)} mAh`);
      if (Number(c.sot_pct_hr ?? -1) >= 0) disExtras.push(fmtRate(c.sot_pct_hr));
      if (Number(c.peak_temp_c || 0) > 0) disExtras.push(t("chist.peak", { temp: Number(c.peak_temp_c).toFixed(1) }));
      const disExtraStr = disExtras.length ? ` • ${disExtras.join(" • ")}` : "";
      return `<div class="detail-row">
        <div class="row-txt">
          <div class="row-title"><span class="hist-badge dis">${escHtml(t("chist.badge_dis"))}</span><span class="row-title-txt">${escHtml(fmtDateShort(c.ts || c.start_ts))} • ${c.start_soc}% → ${c.end_soc}%</span></div>
          <div class="row-sub tnum">${escHtml(t("hist.item_dis", { sot: fmtDur(c.sot_sec), off: fmtDur(c.screen_off_sec), sleep: Number(c.deep_sleep_pct || 0).toFixed(1) }))}${escHtml(disExtraStr)}</div>
        </div>
        <span class="pill accent tnum">${Math.round(c.avg_sot_ma || 0)} mA</span>
      </div>`;
    }).join("");
  }

  function applyState(d, fromCache = false) {
    if (!d || !d.ok || !alive) return;
    lastStateData = d;
    if (!fromCache) {
      try { localStorage.setItem(CACHE_KEY_INIT, JSON.stringify(d)); } catch (e) {}
    }

    const caps = d.capabilities || {};
    const cfg = d.config || {};
    const tun = d.tuning || {};
    const rom = d.rom_live || {};

    if (!fromCache && !uiLangBootSynced) {
      uiLangBootSynced = true;
      let storedLang = null;
      try { storedLang = localStorage.getItem("fe_lang"); } catch (e) {}
      if (!storedLang && (cfg.ui_lang === "id" || cfg.ui_lang === "en") && cfg.ui_lang !== i18n.getLang()) {
        i18n.setLang(cfg.ui_lang);
        setActiveSeg("lang-seg", "data-lang", cfg.ui_lang);
      }
    }

    setText("hero-kver", d.kernel_version || "--");

    // About & Settings Sheet info
    setText("ab-device", d.device || "--");
    setText("ab-android", `SDK ${d.sdk_int || "--"}`);
    setText("ab-kernel", d.kernel_version || "--");
    setText("ab-ver", d.version || APP_VERSION_STR);

    // Capabilities UI visibility
    const bypassOk = caps.bypass_supported !== false;
    if ($("card-chg-speed")) $("card-chg-speed").classList.toggle("hidden", caps.cur_limit_supported === false);
    if ($("bypass-unsupported-note")) {
      $("bypass-unsupported-note").textContent = t("bypass.unsupported_note");
      $("bypass-unsupported-note").classList.toggle("hidden", bypassOk);
    }
    $("gb-auto-bypass-unavail")?.classList.toggle("hidden", bypassOk);
    [
      "chk-bypass", "chk-auto-bypass", "chk-bypass-notify", "chk-bypass-autooff",
      "btn-test-bypass", "btn-toggle-bypass",
      "chk-chg-limit", "rng-lim-stop", "rng-lim-res", "btn-full-once", "chk-chg-lim-notif",
      "chk-tguard", "rng-tguard",
    ].forEach((id) => {
      if ($(id)) $(id).disabled = !bypassOk;
    });
    ["rng-lim-stop", "rng-lim-res", "rng-tguard"].forEach((rid) => {
      document.querySelectorAll(`.rng-step-btn[data-rng="${rid}"]`).forEach((b) => {
        b.disabled = !bypassOk;
      });
    });
    if ($("tile-bypass")) $("tile-bypass").classList.toggle("disabled", !bypassOk);
    const stockMaxMa = Number(caps.stock_charge_max_ma || 0);
    const btnMax = $("chg-speed-seg")?.querySelector('button[data-cma="0"]');
    if (btnMax) {
      btnMax.textContent = stockMaxMa > 0
        ? `${t("chg.speed_max")} ${(stockMaxMa / 1000).toFixed(1)}A`
        : t("chg.speed_max");
    }
    $("chg-speed-seg")?.querySelectorAll("button[data-cma]").forEach((b) => {
      b.classList.remove("hidden");
    });

    const kcalOk = caps.kcal_available !== false;
    const kcalSubBtn = document.querySelector('[data-sub="perf-kcal"]');
    if (kcalSubBtn) kcalSubBtn.classList.toggle("hidden", !kcalOk);
    if ($("perf-kcal")) {
      $("perf-kcal").classList.toggle("hidden", !kcalOk);
      if (!kcalOk && $("perf-kcal").classList.contains("active")) {
        document.querySelector('[data-sub="perf-kernel"]')?.click();
      }
    }

    $("box-cpu-big")?.classList.toggle("hidden", caps.has_big_cluster === false);
    $("box-gpu")?.classList.toggle("hidden", caps.gpu_available === false);
    $("col-io-wrap")?.classList.toggle("hidden", caps.io_available === false);
    $("row-scroll-rro")?.classList.toggle("hidden", caps.rro_available === false);
    $("row-touch-rro")?.classList.toggle("hidden", caps.rro_available === false);
    if ($("chk-gb-thermal")) {
      $("chk-gb-thermal").disabled = (caps.thermal_unlock_supported === false);
    }
    if ($("row-f2fs-gc")) {
      $("row-f2fs-gc").classList.toggle("hidden", caps.f2fs_available === false);
    }
    if ($("chk-f2fs-idle-gc")) {
      $("chk-f2fs-idle-gc").disabled = (caps.f2fs_available === false);
    }
    $("gb-therm-warn")?.classList.toggle("hidden", Number(cfg.game_thermal_unlock ?? 0) !== 1);

    refreshLocalizedStateLabels(d);

    // Bind config controls cleanly
    const chkMap = [
      ["chk-bypass", !!Number(cfg.bypass_charging)],
      ["chk-auto-bypass", !!Number(cfg.auto_bypass_game)],
      ["chk-bypass-notify", !!Number(cfg.bypass_notify)],
      ["chk-chg-full-notif", Number(cfg.charge_full_notify ?? 1) !== 0],
      ["chk-chg-lim-notif", Number(cfg.charge_limit_notify ?? 1) !== 0],
      ["chk-bypass-autooff", Number(cfg.bypass_auto_off_unplug ?? 1) !== 0],
      ["chk-chg-limit", !!Number(cfg.charge_limit_enabled)],
      ["chk-tguard", !!Number(cfg.charge_temp_limit_enabled)],
      ["chk-twarn", !!Number(cfg.temp_warn_enabled)],
      ["chk-saver", !!Number(cfg.battery_saver_enabled)],
      ["chk-auto-saver", !!Number(cfg.battery_saver_auto_enabled)],
      ["chk-agg-doze", !!Number(cfg.battery_saver_agg_doze)],
      ["chk-sleep", !!Number(cfg.auto_sleep_enabled)],
      ["chk-sleep-radios", !!Number(cfg.auto_sleep_radios)],
      ["chk-gb", !!Number(cfg.game_booster_enabled)],
      ["chk-gb-dnd", !!Number(cfg.game_auto_dnd)],
      ["chk-gb-bright", !!Number(cfg.game_lock_brightness)],
      ["chk-gb-net", Number(cfg.game_net_boost ?? 1) !== 0],
      ["chk-gb-thermal", Number(cfg.game_thermal_unlock ?? 0) === 1],
      ["chk-hib", !!Number(cfg.hibernator_enabled)],
      ["chk-hib-media", !!Number(cfg.hibernator_skip_media)],
      ["chk-mob-off", Number(cfg.mobile_data_always_on) === 0],
      ["chk-blur-off", Number(cfg.disable_blurs) === 1],
      ["chk-bgr", Number(cfg.auto_restrict_bg) === 1],
      ["chk-freezer", Number(cfg.app_freezer) === 1],
      ["chk-clean-sched", Number(cfg.clean_sched_enabled) === 1],
      ["chk-f2fs-idle-gc", Number(cfg.f2fs_idle_gc_enabled ?? 0) === 1],
      ["chk-firewall", Number(cfg.firewall_enabled) === 1],
      ["chk-adblock", Number(cfg.adblock_enabled) === 1],
    ];
    chkMap.forEach(([id, v]) => {
      const el = $(id);
      if (el) el.checked = v;
    });

    setCollapse("col-saver", Number(cfg.battery_saver_enabled) === 1);
    setCollapse("col-auto-saver", Number(cfg.battery_saver_auto_enabled) === 1);
    setCollapse("col-sleep", Number(cfg.auto_sleep_enabled) === 1);
    setCollapse("col-chg-limit", Number(cfg.charge_limit_enabled) === 1);
    setCollapse("col-tguard", Number(cfg.charge_temp_limit_enabled) === 1);
    setCollapse("col-twarn", Number(cfg.temp_warn_enabled) === 1);
    setCollapse("col-gb", Number(cfg.game_booster_enabled) === 1);
    setCollapse("col-hib", Number(cfg.hibernator_enabled) === 1);
    setCollapse("col-clean-sched", Number(cfg.clean_sched_enabled) === 1);

    if (!isInteracting) {
      const rngMap = [
        ["rng-lim-stop", "lbl-lim-stop", cfg.charge_limit_stop ?? 80, "%"],
        ["rng-lim-res", "lbl-lim-res", cfg.charge_limit_resume ?? 70, "%"],
        ["rng-tguard", "lbl-tguard", cfg.charge_temp_limit_c ?? 42, "°C"],
        ["rng-twarn", "lbl-twarn", cfg.temp_warn_c ?? 43, "°C"],
        ["rng-saver-pct", "lbl-saver-pct", cfg.battery_saver_auto_pct ?? 20, "%"],
      ];
      rngMap.forEach(([rid, lid, val, unit]) => {
        const el = $(rid);
        if (el) {
          el.value = val;
          updateRangeVisual(el);
        }
        setText(lid, `${val}${unit}`);
      });
      if ($("inp-sleep-start") && cfg.auto_sleep_start) $("inp-sleep-start").value = cfg.auto_sleep_start;
      if ($("inp-sleep-end") && cfg.auto_sleep_end) $("inp-sleep-end").value = cfg.auto_sleep_end;
    }

    setActiveSeg("chg-speed-seg", "data-cma", cfg.charge_current_limit_ma ?? 0);
    setActiveSeg("saver-lvl-seg", "data-slvl", cfg.battery_saver_level || "daily");
    updateSaverDesc();

    const gbLvl = cfg.game_mode_level === "max" ? "competitive" : (cfg.game_mode_level || "balanced_plus");
    setActiveSeg("gb-prof-seg", "data-gb", gbLvl);
    updateGbDesc();

    setActiveSeg("hib-mode-seg", "data-hmode", cfg.hibernator_mode || "deep");
    setActiveSeg("hib-delay-seg", "data-hd", cfg.hibernator_delay_min || 3);
    setActiveSeg("scroll-seg", "data-sc", rom.scroll_live || cfg.scroll_mode || "stock");
    setActiveSeg("touch-seg", "data-tc", rom.touch_live || cfg.touch_slop_mode || "stock");
    if (!isInteracting) {
      syncAnimUi(cfg.anim_scale ?? "1.0");
    }
    setActiveSeg("cln-days-seg", "data-cdays", cfg.clean_sched_days ?? 7);

    // Kernel Tuning dropdowns
    if (!tuningPopulated || d._forceTuning) {
      if (!fromCache) tuningPopulated = true;
      const fmtKhz = (k) => `${Math.round(Number(k) / 1000)} MHz`;
      const gdiv = Number(caps.gpu_freq_div || 1000000);
      const fmtGpu = (g) => `${Math.round(Number(g) / gdiv)} MHz`;

      const p0 = tun.cpu_little || {};
      const p0Govs = String(p0.avail_govs || "").split(/\s+/).filter(Boolean);
      const p0Freqs = String(p0.avail_freqs || "").split(/\s+/).filter(Boolean);
      fillSelect($("sel-p0-gov"), p0Govs, p0.gov);
      fillSelect($("sel-p0-min"), p0Freqs, p0.min, fmtKhz);
      fillSelect($("sel-p0-max"), p0Freqs, p0.max, fmtKhz);
      if (p0Freqs.length) setText("p0-range-sub", `${fmtKhz(p0Freqs[0])} – ${fmtKhz(p0Freqs[p0Freqs.length - 1])}`);

      const p6 = tun.cpu_big || {};
      const p6Govs = String(p6.avail_govs || "").split(/\s+/).filter(Boolean);
      const p6Freqs = String(p6.avail_freqs || "").split(/\s+/).filter(Boolean);
      fillSelect($("sel-p6-gov"), p6Govs, p6.gov);
      fillSelect($("sel-p6-min"), p6Freqs, p6.min, fmtKhz);
      fillSelect($("sel-p6-max"), p6Freqs, p6.max, fmtKhz);
      if (p6Freqs.length) setText("p6-range-sub", `${fmtKhz(p6Freqs[0])} – ${fmtKhz(p6Freqs[p6Freqs.length - 1])}`);

      const gp = tun.gpu || {};
      const gGovs = String(gp.avail_govs || "").split(/\s+/).filter(Boolean);
      const gFreqs = String(gp.avail_freqs || "").split(/\s+/).filter(Boolean).sort((a, b) => Number(a) - Number(b));
      fillSelect($("sel-gpu-gov"), gGovs, gp.gov);
      fillSelect($("sel-gpu-min"), gFreqs, gp.min, fmtGpu);
      fillSelect($("sel-gpu-max"), gFreqs, gp.max, fmtGpu);
      if (gFreqs.length) setText("gpu-range-sub", `${fmtGpu(gFreqs[0])} – ${fmtGpu(gFreqs[gFreqs.length - 1])}`);

      fillSelect($("sel-io"), String(tun.io_avail || "").split(/\s+/).filter(Boolean), tun.io_cur);
      fillSelect($("sel-tcp"), String(tun.tcp_avail || "").split(/\s+/).filter(Boolean), tun.tcp_cur);
    }

    // KCAL
    const kcal = d.kcal || {};
    if (!kcalDirty) {
      setActiveSeg("kcal-preset-seg", "data-kp", cfg.kcal_preset || "stock");
      const kVals = [
        ["rng-kr", "lbl-kr", kcal.r ?? 256],
        ["rng-kg", "lbl-kg", kcal.g ?? 256],
        ["rng-kb", "lbl-kb", kcal.b ?? 256],
        ["rng-ksat", "lbl-ksat", kcal.sat ?? 255],
        ["rng-kcont", "lbl-kcont", kcal.cont ?? 255],
        ["rng-kval", "lbl-kval", kcal.val ?? 255],
      ];
      kVals.forEach(([ri, li, val]) => {
        const el = $(ri);
        if (el) {
          el.value = val;
          updateRangeVisual(el);
        }
        setText(li, val);
      });
    }

    renderSessionHistory(d);
    renderAdblockCard();
    if (d.live) {
      renderLive({ ...d.live, memory: d.memory || d.live.memory, storage: d.storage || d.live.storage });
    }
  }

  /* ---- Telemetry Graph (Idea 3: Rounded Bar + Smooth Temp Line + Touch Scrub) ---- */
  function fmtTelTime(ts) {
    const d = new Date(ts * 1000);
    return d.toLocaleTimeString(undefined, { hour: "2-digit", minute: "2-digit", hour12: false });
  }

  function fmtTelSec(ts) {
    const d = new Date(ts * 1000);
    return d.toLocaleTimeString(undefined, { hour: "2-digit", minute: "2-digit", second: "2-digit", hour12: false });
  }

  function niceMaxZero(rawMax, isWatt) {
    const v = Math.max(isWatt ? 1.0 : 100, rawMax * 1.08);
    if (isWatt) {
      const steps = [1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 25, 30, 35, 40];
      for (let i = 0; i < steps.length; i++) {
        if (v <= steps[i]) return steps[i];
      }
      return Math.ceil(v / 10) * 10;
    }
    const steps = [200, 400, 500, 600, 800, 1000, 1200, 1500, 2000, 2500, 3000, 4000, 5000, 6000, 7000];
    for (let i = 0; i < steps.length; i++) {
      if (v <= steps[i]) return steps[i];
    }
    return Math.ceil(v / 1000) * 1000;
  }

  function niceTempBounds(vals) {
    if (!vals.length) return [25, 45];
    let mn = vals[0], mx = vals[0];
    for (let i = 1; i < vals.length; i++) {
      if (vals[i] < mn) mn = vals[i];
      if (vals[i] > mx) mx = vals[i];
    }
    let lo = Math.floor((mn - 1.2) / 2) * 2;
    let hi = Math.ceil((mx + 1.2) / 2) * 2;
    if (hi - lo < 6) {
      lo -= 2;
      hi += 2;
    }
    return [lo, hi];
  }

  function computeMonotoneTangents(xs, ys) {
    const n = xs.length;
    const m = new Array(n).fill(0);
    if (n < 2) return m;
    const dx = new Array(n - 1);
    const dy = new Array(n - 1);
    const sl = new Array(n - 1);
    for (let i = 0; i < n - 1; i++) {
      dx[i] = Math.max(1e-6, xs[i + 1] - xs[i]);
      dy[i] = ys[i + 1] - ys[i];
      sl[i] = dy[i] / dx[i];
    }
    m[0] = sl[0];
    m[n - 1] = sl[n - 2];
    for (let i = 1; i < n - 1; i++) {
      m[i] = (sl[i - 1] * sl[i] <= 0) ? 0 : (sl[i - 1] + sl[i]) / 2;
    }
    for (let i = 0; i < n - 1; i++) {
      if (Math.abs(sl[i]) < 1e-9) {
        m[i] = 0;
        m[i + 1] = 0;
      } else {
        const a = m[i] / sl[i];
        const b = m[i + 1] / sl[i];
        const h = Math.hypot(a, b);
        if (h > 3) {
          const tau = 3 / h;
          m[i] = tau * a * sl[i];
          m[i + 1] = tau * b * sl[i];
        }
      }
    }
    return m;
  }

  function traceMonotonePath(ctx, coords) {
    if (!coords.length) return;
    if (coords.length === 1) {
      ctx.moveTo(coords[0][0], coords[0][1]);
      return;
    }
    const xs = coords.map((c) => c[0]);
    const ys = coords.map((c) => c[1]);
    const tang = computeMonotoneTangents(xs, ys);
    ctx.moveTo(xs[0], ys[0]);
    for (let i = 0; i < xs.length - 1; i++) {
      const h = xs[i + 1] - xs[i];
      const cp1x = xs[i] + h / 3;
      const cp1y = ys[i] + (tang[i] * h) / 3;
      const cp2x = xs[i + 1] - h / 3;
      const cp2y = ys[i + 1] - (tang[i + 1] * h) / 3;
      ctx.bezierCurveTo(cp1x, cp1y, cp2x, cp2y, xs[i + 1], ys[i + 1]);
    }
  }

  function roundRectTop(ctx, x, y, w, h, r) {
    const rr = Math.min(r, w / 2, h);
    if (h <= 0.5) return;
    ctx.beginPath();
    ctx.moveTo(x, y + h);
    ctx.lineTo(x, y + rr);
    ctx.quadraticCurveTo(x, y, x + rr, y);
    ctx.lineTo(x + w - rr, y);
    ctx.quadraticCurveTo(x + w, y, x + w, y + rr);
    ctx.lineTo(x + w, y + h);
    ctx.closePath();
  }

  function drawRoundRect(ctx, x, y, w, h, r) {
    ctx.beginPath();
    ctx.moveTo(x + r, y);
    ctx.lineTo(x + w - r, y);
    ctx.quadraticCurveTo(x + w, y, x + w, y + r);
    ctx.lineTo(x + w, y + h - r);
    ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h);
    ctx.lineTo(x + r, y + h);
    ctx.quadraticCurveTo(x, y + h, x, y + h - r);
    ctx.lineTo(x, y + r);
    ctx.quadraticCurveTo(x, y, x + r, y);
    ctx.closePath();
  }

  function drawTelTooltip(ctx, anchorX, anchorY, line1, line2, plotL, plotR, plotTop, pal) {
    ctx.font = "700 10px -apple-system, BlinkMacSystemFont, Roboto, sans-serif";
    const w1 = ctx.measureText(line1).width;
    ctx.font = "600 9.5px -apple-system, BlinkMacSystemFont, Roboto, sans-serif";
    const w2 = line2 ? ctx.measureText(line2).width : 0;
    const bw = Math.max(w1, w2) + 16;
    const bh = line2 ? 32 : 20;
    let bx = anchorX - bw / 2;
    if (bx < plotL) bx = plotL;
    if (bx + bw > plotR) bx = plotR - bw;
    let by = anchorY - bh - 10;
    if (by < plotTop) by = plotTop + 2;

    ctx.save();
    drawRoundRect(ctx, bx, by, bw, bh, 8);
    ctx.fillStyle = pal.tipBg;
    ctx.fill();
    ctx.strokeStyle = pal.tipBorder;
    ctx.lineWidth = 1;
    ctx.stroke();

    ctx.textAlign = "center";
    ctx.fillStyle = pal.tipTxt;
    ctx.font = "700 10px -apple-system, BlinkMacSystemFont, Roboto, sans-serif";
    ctx.fillText(line1, bx + bw / 2, by + 13);
    if (line2) {
      ctx.fillStyle = pal.axis;
      ctx.font = "600 9.5px -apple-system, BlinkMacSystemFont, Roboto, sans-serif";
      ctx.fillText(line2, bx + bw / 2, by + 25);
    }
    ctx.restore();
  }

  function buildTelBuckets(pts, startTs, endTs, count) {
    const span = Math.max(1, endTs - startTs);
    const bw = span / count;
    const buckets = [];
    for (let i = 0; i < count; i++) {
      const b0 = startTs + i * bw;
      const b1 = b0 + bw;
      buckets.push({ ts: (b0 + b1) / 2, t0: b0, t1: b1, hasData: false, count: 0, ma: 0, w: 0, t: 0 });
    }
    for (let i = 0; i < pts.length; i++) {
      const p = pts[i];
      let idx = Math.floor((p.ts - startTs) / bw);
      if (idx < 0) idx = 0;
      if (idx >= count) idx = count - 1;
      const b = buckets[idx];
      b.hasData = true;
      b.count++;
      b.ma += p.ma;
      b.w += p.w;
      b.t += p.t;
    }
    for (let i = 0; i < count; i++) {
      const b = buckets[i];
      if (b.count > 0) {
        b.ma /= b.count;
        b.w /= b.count;
        b.t /= b.count;
      }
    }
    return buckets;
  }

  function syncTelMetricUi() {
    const isW = telMetric === "w";
    setActiveSeg("tel-metric-seg", "data-tmet", telMetric);
    const dot = $("tel-leg-pri-dot");
    if (dot) dot.className = "leg-dot " + (isW ? "leg-pwr" : "leg-cur");
    setText("tel-leg-pri-lbl", t(isW ? "tel.leg_w" : "tel.leg_ma"));
    if (telScrubFrac === null) updateTelReadout(null);
  }

  function updateTelReadout(bucket) {
    const el = $("tel-scrub-readout");
    if (!el) return;
    if (!bucket) {
      el.innerHTML = `<span class="tel-scrub-hint">${escHtml(t("tel.scrub_hint"))}</span>`;
      return;
    }
    const sg = telMode === "dis" ? "-" : "+";
    const isW = telMetric === "w";
    const cls = isW ? "r-val-p" : "r-val-i";
    const priStr = isW ? `${bucket.w.toFixed(2)} W` : `${sg}${Math.round(bucket.ma).toLocaleString()} mA`;
    const secStr = isW ? `${sg}${Math.round(bucket.ma).toLocaleString()} mA` : `${bucket.w.toFixed(2)} W`;
    const timeStr = telWinSec <= 60
      ? `${fmtTelSec(bucket.t0)}–${fmtTelSec(bucket.t1)}`
      : `${fmtTelTime(bucket.t0)}–${fmtTelTime(bucket.t1)}`;
    el.innerHTML =
      `<span><strong>${escHtml(timeStr)}</strong></span>` +
      `<span><span class="${cls}">${escHtml(priStr)}</span> • ${escHtml(secStr)} • <span class="r-val-t">${bucket.t.toFixed(1)}°C</span></span>`;
  }

  function drawChart() {
    const canvas = $("tel-chart");
    if (!canvas || !canvas.offsetParent || !lastTelData) return;
    if (!$("page-power")?.classList.contains("active") || !$("pwr-live")?.classList.contains("active")) return;
    const box = canvas.parentElement;
    const rect = box.getBoundingClientRect();
    if (rect.width < 40 || rect.height < 40) return;

    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const w = Math.max(120, Math.floor(rect.width - 12));
    const h = Math.max(100, Math.floor(rect.height - 14));
    if (canvas.width !== w * dpr || canvas.height !== h * dpr) {
      canvas.width = w * dpr;
      canvas.height = h * dpr;
      canvas.style.width = w + "px";
      canvas.style.height = h + "px";
    }
    const ctx = canvas.getContext("2d");
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, w, h);

    const stream = lastTelData[telMode] || {};
    const fine = Array.isArray(stream.fine) ? stream.fine : [];
    const coarse = Array.isArray(stream.coarse) ? stream.coarse : [];
    const useFine = telWinSec <= 600 && fine.length >= 2;
    const rawPts = useFine ? fine : (coarse.length >= 2 ? coarse : fine);
    const isLive = telMode === (lastTelData.usb_online ? "chg" : "dis");
    const endTs = isLive
      ? (Number(lastTelData.ts) || Number(stream.end_ts) || Math.floor(Date.now() / 1000))
      : (Number(stream.end_ts) || (rawPts.length ? Number(rawPts[rawPts.length - 1][0] || 0) : 0));
    const bucketCount = telWinSec <= 60 ? 20 : 24;
    const bw = Math.max(1, telWinSec / bucketCount);
    const gridEnd = endTs > 0 ? Math.floor(endTs / bw) * bw + bw : 0;
    const gridStart = Math.max(0, gridEnd - telWinSec);
    const pts = rawPts
      .filter((p) => Array.isArray(p) && p.length >= 4 && Number(p[0]) >= gridStart && Number(p[0]) <= endTs)
      .map((p) => ({
        ts: Number(p[0]),
        ma: Math.max(0, Number(p[1] || 0)),
        w: Math.max(0, Number(p[2] || 0) / 100),
        t: Number(p[3] || 0) / 10,
      }))
      .sort((a, b) => a.ts - b.ts);

    const pal = THEME_COLORS[getEffectiveTheme()] || THEME_COLORS.dark;
    const isW = telMetric === "w";
    const priColor = isW ? pal.warn : pal.ok;
    const priOf = (b) => (isW ? b.w : b.ma);

    const padL = isW ? 36 : 46;
    const padR = 36;
    const padT = isW ? 14 : 20;
    const padB = 22;
    const cw = w - padL - padR;
    const ch = h - padT - padB;

    if (pts.length < 2) {
      ctx.fillStyle = pal.axis;
      ctx.font = "600 11.5px -apple-system, BlinkMacSystemFont, Roboto, sans-serif";
      ctx.textAlign = "center";
      ctx.fillText(t(telMode === "chg" ? "tel.no_charge" : "tel.collecting"), w / 2, h / 2);
      telChartGeom = null;
      updateTelReadout(null);
      return;
    }

    const buckets = buildTelBuckets(pts, gridStart, gridEnd, bucketCount);
    const lastB = buckets[buckets.length - 1];
    if (lastB && lastB.t1 > endTs) lastB.t1 = endTs;
    const activeBuckets = buckets.filter((b) => b.hasData);
    if (!activeBuckets.length) {
      telChartGeom = null;
      updateTelReadout(null);
      return;
    }

    let rawMax = 0;
    for (let i = 0; i < activeBuckets.length; i++) {
      const v = priOf(activeBuckets[i]);
      if (v > rawMax) rawMax = v;
    }
    const pMax = niceMaxZero(rawMax, isW);
    const [tLo, tHi] = niceTempBounds(activeBuckets.map((b) => b.t));
    const yT = (v) => padT + ch - ((v - tLo) / (tHi - tLo)) * ch;

    // Horizontal grid + clean outer left (0..pMax) & right (Temp °C) axes
    ctx.font = "600 9.5px -apple-system, BlinkMacSystemFont, Roboto, sans-serif";
    for (let i = 0; i < 3; i++) {
      const f = i / 2;
      const y = padT + ch * (1 - f);
      ctx.strokeStyle = pal.grid;
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(padL, Math.round(y) + 0.5);
      ctx.lineTo(padL + cw, Math.round(y) + 0.5);
      ctx.stroke();

      ctx.fillStyle = pal.axis;
      ctx.textAlign = "right";
      const lv = pMax * f;
      ctx.fillText(isW ? `${lv % 1 === 0 ? lv.toFixed(0) : lv.toFixed(1)}W` : `${Math.round(lv)}`, padL - 5, y + 3.5);

      ctx.textAlign = "left";
      ctx.fillStyle = pal.danger;
      ctx.fillText(`${Math.round(tLo + (tHi - tLo) * f)}°C`, padL + cw + 5, y + 3.5);
    }
    if (!isW) {
      ctx.fillStyle = pal.axis;
      ctx.font = "600 8.5px -apple-system, BlinkMacSystemFont, Roboto, sans-serif";
      ctx.textAlign = "right";
      ctx.fillText("mA", padL - 5, 9);
    }

    const slotW = cw / bucketCount;
    const barW = Math.max(4, slotW * 0.64);
    let selIdx = null;
    if (telScrubFrac !== null) {
      selIdx = Math.max(0, Math.min(bucketCount - 1, Math.floor(telScrubFrac * bucketCount)));
      if (!buckets[selIdx].hasData) {
        let best = 0;
        let bestD = Infinity;
        for (let idx = 0; idx < buckets.length; idx++) {
          if (!buckets[idx].hasData) continue;
          const d = Math.abs(idx - selIdx);
          if (d < bestD) { bestD = d; best = idx; }
        }
        selIdx = best;
      }
    }

    // Rounded-top vertical bars
    for (let idx = 0; idx < buckets.length; idx++) {
      const b = buckets[idx];
      if (!b.hasData) continue;
      const x = padL + idx * slotW + (slotW - barW) / 2;
      const val = priOf(b);
      const barH = Math.max(2, (val / pMax) * ch);
      const y = padT + ch - barH;
      ctx.save();
      ctx.fillStyle = priColor;
      ctx.globalAlpha = selIdx === null ? 0.85 : (idx === selIdx ? 1.0 : pal.barDim);
      roundRectTop(ctx, x, y, barW, barH, 4);
      ctx.fill();
      ctx.restore();
    }

    // Fritsch-Carlson monotone cubic smooth Temp (°C) line across populated buckets
    const tCoords = [];
    for (let idx = 0; idx < buckets.length; idx++) {
      const b = buckets[idx];
      if (!b.hasData) continue;
      const cx = padL + idx * slotW + slotW / 2;
      tCoords.push([cx, yT(b.t)]);
    }
    if (tCoords.length >= 2) {
      ctx.save();
      ctx.beginPath();
      traceMonotonePath(ctx, tCoords);
      ctx.strokeStyle = pal.danger;
      ctx.lineWidth = 2.0;
      ctx.lineJoin = "round";
      ctx.lineCap = "round";
      ctx.stroke();
      ctx.restore();
    } else if (tCoords.length === 1) {
      ctx.fillStyle = pal.danger;
      ctx.beginPath();
      ctx.arc(tCoords[0][0], tCoords[0][1], 3.0, 0, Math.PI * 2);
      ctx.fill();
    }

    // Active scrub guide, Temp highlight dot, floating tooltip & readout
    if (selIdx !== null && buckets[selIdx].hasData) {
      const b = buckets[selIdx];
      const cx = padL + selIdx * slotW + slotW / 2;
      const pyT = yT(b.t);
      const pyTop = padT + ch - Math.max(2, (priOf(b) / pMax) * ch);

      ctx.save();
      ctx.setLineDash([3, 3]);
      ctx.strokeStyle = pal.guide;
      ctx.lineWidth = 1.1;
      ctx.beginPath();
      ctx.moveTo(cx, padT);
      ctx.lineTo(cx, padT + ch);
      ctx.stroke();
      ctx.restore();

      ctx.fillStyle = pal.danger;
      ctx.beginPath();
      ctx.arc(cx, pyT, 4.0, 0, Math.PI * 2);
      ctx.fill();
      ctx.strokeStyle = pal.surf;
      ctx.lineWidth = 1.5;
      ctx.stroke();

      const sg = telMode === "dis" ? "-" : "+";
      const tipPri = isW ? `${b.w.toFixed(2)} W` : `${sg}${Math.round(b.ma).toLocaleString()} mA`;
      const tipRange = telWinSec <= 60
        ? `${fmtTelSec(b.t0)}–${fmtTelSec(b.t1)}`
        : `${fmtTelTime(b.t0)}–${fmtTelTime(b.t1)}`;
      drawTelTooltip(
        ctx,
        cx,
        Math.min(pyTop, pyT),
        `${tipPri} • ${b.t.toFixed(1)}°C`,
        tipRange,
        padL,
        padL + cw,
        padT,
        pal
      );
      updateTelReadout(b);
    } else {
      updateTelReadout(null);
    }

    // 4 evenly spaced X-axis timestamps
    ctx.fillStyle = pal.axis;
    ctx.font = telWinSec <= 60
      ? "600 9px -apple-system, BlinkMacSystemFont, Roboto, sans-serif"
      : "600 9.5px -apple-system, BlinkMacSystemFont, Roboto, sans-serif";
    const tickCount = 4;
    for (let i = 0; i < tickCount; i++) {
      const f = i / (tickCount - 1);
      const x = padL + cw * f;
      const ts = Math.min(endTs, gridStart + (gridEnd - gridStart) * f);
      ctx.textAlign = i === 0 ? "left" : (i === tickCount - 1 ? "right" : "center");
      ctx.fillText(telWinSec <= 60 ? fmtTelSec(ts) : fmtTelTime(ts), x, h - 4);
    }

    telChartGeom = { padL, cw };
  }

  function renderTelemetry(d) {
    if (!d || !alive) return;
    lastTelData = d;
    const stream = d[telMode] || {};
    const useFine = telWinSec <= 600 && Array.isArray(stream.fine) && stream.fine.length >= 2;
    const rawPts = useFine ? stream.fine : (stream.coarse || stream.fine || []);
    const isLive = telMode === (d.usb_online ? "chg" : "dis");
    const endTs = isLive ? (d.ts || stream.end_ts || Math.floor(Date.now() / 1000)) : (stream.end_ts || 0);
    const startTs = endTs - telWinSec;
    const pts = rawPts.filter((p) => Array.isArray(p) && p[0] >= startTs && p[0] <= endTs);

    if (stream.start_ts > 0 && stream.end_ts > 0) {
      const rngTxt = `${fmtDateShort(stream.start_ts)} → ${fmtDateShort(stream.end_ts)}`;
      setText("tel-range-pill", isLive ? rngTxt : `${t(telMode === "chg" ? "tel.last_charge" : "tel.last_discharge")} • ${rngTxt}`);
    } else {
      setText("tel-range-pill", t(telMode === "chg" ? "tel.no_charge" : "tel.collecting"));
    }

    if (pts.length) {
      let sMa = 0, mnMa = 1e9, mxMa = -1e9;
      let sW = 0, mnW = 1e9, mxW = -1e9;
      let sT = 0, mnT = 1e9, mxT = -1e9;
      for (const p of pts) {
        const ma = Number(p[1] || 0), w = Number(p[2] || 0) / 100, tc = Number(p[3] || 0) / 10;
        sMa += ma; if (ma < mnMa) mnMa = ma; if (ma > mxMa) mxMa = ma;
        sW += w; if (w < mnW) mnW = w; if (w > mxW) mxW = w;
        sT += tc; if (tc < mnT) mnT = tc; if (tc > mxT) mxT = tc;
      }
      const n = pts.length;
      const sg = telMode === "dis" ? "-" : "+";
      setText("st-ma-avg", `${sg}${Math.round(sMa / n)} mA`);
      setText("st-ma-min", `${sg}${Math.round(mnMa)} mA`);
      setText("st-ma-max", `${sg}${Math.round(mxMa)} mA`);
      setText("st-w-avg", `${(sW / n).toFixed(2)} W`);
      setText("st-w-min", `${mnW.toFixed(2)} W`);
      setText("st-w-max", `${mxW.toFixed(2)} W`);
      setText("st-t-avg", `${(sT / n).toFixed(1)}°C`);
      setText("st-t-min", `${mnT.toFixed(1)}°C`);
      setText("st-t-max", `${mxT.toFixed(1)}°C`);
    } else {
      ["st-ma-avg", "st-ma-min", "st-ma-max", "st-w-avg", "st-w-min", "st-w-max", "st-t-avg", "st-t-min", "st-t-max"]
        .forEach((id) => setText(id, "--"));
    }
    if ($("page-power")?.classList.contains("active") && $("pwr-live")?.classList.contains("active")) {
      requestAnimationFrame(drawChart);
    }
  }

  async function loadAndRenderTelemetry() {
    const d = await apiGet("/api/telemetry");
    if (d && (d.dis || d.chg)) renderTelemetry(d);
  }

  /* ---- Power > Drain & Health + Wakelocks ---- */
  function renderAppDrainList() {
    const box = $("drain-list");
    if (!box) return;
    if (!appDrainItems.length) {
      box.innerHTML = `<div class="empty-note">${escHtml(t("apps.empty_usage"))}</div>`;
      setText("app-usage-count", t("apps.none_short"));
      return;
    }
    const metricVal = (x) => {
      if (drainSort === "rate") return Number(x.pct_hr || 0);
      if (drainSort === "time") return Number(x.fg_sec || 0) + Number(x.bg_sec || 0);
      if (drainSort === "launches") return Number(x.launches || 0);
      if (drainSort === "net") return Number(x.data_bytes ?? ((x.wifi_bytes || 0) + (x.mobile_bytes || 0)));
      return Number(x.mah || 0);
    };
    const sorted = appDrainItems.slice().sort((a, b) => metricVal(b) - metricVal(a));
    const maxVal = Math.max(...sorted.map(metricVal), 1);
    const totalTraffic = Number(appSummary.total_data_bytes || 0);
    setText("app-usage-count", t("apps.tracked", { n: sorted.length }));

    box.innerHTML = "";
    sorted.slice(0, 40).forEach((x) => {
      const card = document.createElement("div");
      card.className = "app-drain-card";
      const mah = Number(x.mah || 0);
      const pctBar = Math.min(100, Math.round((metricVal(x) / maxVal) * 100));
      const rate = Number(x.pct_hr || 0);
      const fgSec = Number(x.fg_sec || 0);
      const bgSec = Number(x.bg_sec || 0);
      const ln = Number(x.launches || 0);
      const dataBytes = Number(x.data_bytes ?? ((x.wifi_bytes || 0) + (x.mobile_bytes || 0)));
      const netTxt = fmtBytes(dataBytes);
      const lbl = nicePkgLabel(x.pkg);
      const topParts = [t("app.fg_used", { dur: fmtDurShort(fgSec) })];
      if (ln > 0) topParts.push(ln === 1 ? t("app.launch_one", { n: ln }) : t("app.launch_many", { n: ln }));
      const bgTxt = bgSec >= 60 ? t("app.bg_plus", { dur: fmtDurShort(bgSec) }) : (bgSec > 0 ? t("app.bg_lt1") : t("app.bg_zero"));
      const subParts = [];
      if (rate > 0) subParts.push(`${rate.toFixed(1)}${t("unit.pct_hr")}`);
      subParts.push(bgTxt);
      subParts.push(t("app.data_lbl", { size: netTxt }));
      const shareTxt = totalTraffic > 0 ? `${((dataBytes / totalTraffic) * 100).toFixed(1)}%` : "0%";
      card.innerHTML = `
        <div class="app-drain-top">
          <div class="row-left">
            ${renderAppAvatarHtml(x.pkg)}
            <div class="row-txt">
              <div class="row-title"><span class="row-title-txt">${escHtml(lbl)}</span></div>
              <div class="row-sub tnum">${escHtml(topParts.join(" • "))}</div>
            </div>
          </div>
          <div style="font-size:13px;font-weight:800;color:var(--ok)" class="tnum">${Math.round(mah)} mAh</div>
        </div>
        <div class="app-bar"><div class="app-bar-fill" style="width:${pctBar}%"></div></div>
        <div class="row-sub tnum">${escHtml(subParts.join(" • "))}</div>`;
      card.addEventListener("click", () => {
        const amIcon = $("am-icon");
        if (amIcon) amIcon.innerHTML = renderAppAvatarHtml(x.pkg);
        setText("am-name", lbl);
        setText("am-pkg", x.pkg);
        setText("am-mah", `${Math.round(mah)} mAh`);
        setText("am-pct", `${Number(x.pct || 0).toFixed(1)}%`);
        setText("am-rate", `${rate.toFixed(1)}${t("unit.pct_hr")}`);
        setText("am-fg", fmtDur(fgSec));
        setText("am-launches", String(ln));
        setText("am-bg", fmtDur(bgSec));
        setText("am-fgs", fmtDur(x.fgs_sec || 0));
        setText("am-cpu", fmtDur(x.cpu_sec || 0));
        setText("am-uid", x.uid || "--");
        setText("am-wifi", fmtBytes(x.wifi_bytes || 0));
        setText("am-mob", fmtBytes(x.mobile_bytes || 0));
        setText("am-data", netTxt);
        setText("am-share", shareTxt);
        $("app-modal")?.classList.remove("hidden");
      });
      box.appendChild(card);
    });
  }

  function renderBatteryDetails(d) {
    if (!d || !d.ok || !alive) return;
    lastBattDetails = d;
    loadAppMeta(false);

    const sess = Array.isArray(d.health_sessions) ? d.health_sessions : [];
    const hsBox = $("health-sessions-list");
    if (hsBox) {
      hsBox.innerHTML = sess.length
        ? sess.slice().reverse().slice(0, 5).map((s) =>
            `<div class="detail-row">
              <div class="row-txt">
                <div class="row-title"><span class="row-title-txt">${escHtml(t("bh.session_item_title", { s: s.start_soc, e: s.peak_soc }))}</span></div>
                <div class="row-sub tnum">${escHtml(t("bh.session_item_sub", { mah: Math.round(s.delta_mah) }))}</div>
              </div>
              <span class="pill accent tnum">~${Math.round(s.est_full_mah)} mAh</span>
            </div>`
          ).join("")
        : `<div class="empty-note">${escHtml(t("bh.sessions_empty"))}</div>`;
    }

    appSummary = d.app_summary || {};
    setText("au-since", appSummary.since_unplug_sec ? fmtDurShort(appSummary.since_unplug_sec) : "--");
    setText("au-launches", appSummary.total_launches !== undefined ? String(appSummary.total_launches) : "--");
    setText("au-data", appSummary.total_data_bytes !== undefined ? fmtBytes(appSummary.total_data_bytes) : "--");
    setText("au-other", appSummary.other_drain_mah !== undefined ? `${Math.round(appSummary.other_drain_mah)} mAh` : "--");

    appDrainItems = Array.isArray(d.app_power) ? d.app_power : [];
    renderAppDrainList();

    const hwl = Array.isArray(d.hw_wakelocks) ? d.hw_wakelocks : [];
    const hwBox = $("list-hw-wl");
    if (hwBox) {
      hwBox.innerHTML = hwl.length
        ? hwl.map((x) =>
            `<div class="detail-row">
              <div class="row-txt">
                <div class="row-title"><span class="row-title-txt">${escHtml(x.name)}</span></div>
                <div class="row-sub tnum">${escHtml(t("wl.hw_sub", { w: x.wakeup_count || 0, a: x.active_count || 0 }))}</div>
              </div>
              <span class="pill accent tnum">${fmtDur(Math.round((x.total_ms || 0) / 1000))}</span>
            </div>`
          ).join("")
        : `<div class="empty-note">${escHtml(t("wl.hw_empty"))}</div>`;
    }

    const pwl = Array.isArray(d.partial_wakelocks) ? d.partial_wakelocks : [];
    const pwBox = $("list-partial-wl");
    if (pwBox) {
      pwBox.innerHTML = pwl.length
        ? pwl.map((x) =>
            `<div class="detail-row">
              <div class="row-left">
                ${renderAppAvatarHtml(x.pkg)}
                <div class="row-txt">
                  <div class="row-title"><span class="row-title-txt">${escHtml(nicePkgLabel(x.pkg))}</span></div>
                  <div class="row-sub">${escHtml(x.tag)}</div>
                </div>
              </div>
              <div style="text-align:right" class="tnum"><strong style="font-size:12px">${escHtml(x.duration)}</strong><div class="row-sub">${x.times}x</div></div>
            </div>`
          ).join("")
        : `<div class="empty-note">${escHtml(t("wl.app_empty"))}</div>`;
    }
  }

  async function loadBatteryDetails(force = false) {
    const d = await apiGet("/api/battery_details" + (force ? "?force=1" : ""));
    if (d && d.ok) renderBatteryDetails(d);
  }

  /* ---- Performance > Game Booster ---- */
  function renderGames() {
    const box = $("gb-games-list");
    if (!box) return;
    if (!gameStateCache) gameStateCache = { games: [], profiles: {}, downscale: {} };
    const gs = gameStateCache;
    const gameSet = new Set(Array.isArray(gs.games) ? gs.games : []);
    const isGameSet = new Set(Array.isArray(gs.game_pkgs) ? gs.game_pkgs : []);
    const dsSupported = (gs.downscale_supported !== false) && (lastStateData?.capabilities?.game_downscale_supported !== false);
    const appMetaInfo = new Map();
    allAppsList.forEach((a) => {
      if (a && a.pkg) {
        appMetaInfo.set(a.pkg, a);
        if (a.is_game) isGameSet.add(a.pkg);
      }
    });
    if (!gs.profiles || typeof gs.profiles !== "object") gs.profiles = {};
    if (!gs.downscale || typeof gs.downscale !== "object") gs.downscale = {};
    const profiles = gs.profiles;
    const downscales = gs.downscale;
    const q = ($("gb-search")?.value || "").toLowerCase().trim();

    const pkgs = new Set();
    if (appMetaInfo.size > 0) {
      allAppsList.forEach((a) => { if (a.pkg) pkgs.add(a.pkg); });
    } else {
      gameSet.forEach((p) => pkgs.add(p));
    }

    const items = Array.from(pkgs).map((pkg) => {
      const am = appMetaInfo.get(pkg);
      const isGame = isGameSet.has(pkg);
      const downscaleOk = am && typeof am.downscale_ok === "boolean"
        ? am.downscale_ok
        : (dsSupported && isGame);
      return {
        pkg,
        label: nicePkgLabel(pkg),
        inGame: gameSet.has(pkg),
        isGame,
        downscaleOk,
        prof: profiles[pkg] || "default",
        scale: downscales[pkg] || "1.0",
      };
    }).filter((x) => {
      if (gbFilter === "boosted" && !x.inGame) return false;
      return !q || x.label.toLowerCase().includes(q) || x.pkg.toLowerCase().includes(q);
    });

    items.sort((a, b) => {
      if (a.inGame !== b.inGame) return a.inGame ? -1 : 1;
      return APP_COLLATOR.compare(a.label, b.label);
    });

    const boostedCount = appMetaInfo.size > 0
      ? Array.from(gameSet).filter((p) => appMetaInfo.has(p)).length
      : gameSet.size;
    setText("gb-list-sub", t("gb.list_sub", { n: boostedCount }));
    box.innerHTML = "";
    if (!items.length) {
      box.innerHTML = `<div class="empty-note">${escHtml(t("common.no_matching_apps"))}</div>`;
      return;
    }

    items.slice(0, 140).forEach((g) => {
      const row = document.createElement("div");
      row.className = "detail-row" + (g.inGame ? " gb-boosted" : "");
      row.innerHTML = `
        <div class="row-left">
          ${renderAppAvatarHtml(g.pkg)}
          <div class="row-txt">
            <div class="row-title"><span class="row-title-txt">${escHtml(g.label)}</span></div>
            <div class="row-sub">${escHtml(g.pkg)}</div>
          </div>
        </div>
        <div class="row-actions">
          ${g.inGame ? `
            <select class="mini-select gb-p-sel" aria-label="Profile">
              <option value="default"${g.prof === "default" ? " selected" : ""}>${escHtml(t("gb.prof_default"))}</option>
              <option value="lite"${g.prof === "lite" ? " selected" : ""}>${escHtml(t("gb.prof_lite"))}</option>
              <option value="balanced_plus"${g.prof === "balanced_plus" ? " selected" : ""}>${escHtml(t("gb.prof_bal"))}</option>
              <option value="competitive"${g.prof === "competitive" ? " selected" : ""}>${escHtml(t("gb.prof_pro"))}</option>
            </select>
            ${g.downscaleOk ? `<select class="mini-select gb-s-sel" aria-label="Scale">
              ${["1.0", "0.9", "0.85", "0.8", "0.75", "0.7", "0.65"].map((s) => `<option value="${s}"${g.scale === s ? " selected" : ""}>${s}x</option>`).join("")}
            </select>` : ""}` : ""}
          <button type="button" class="chip-btn ${g.inGame ? "on-ok" : ""}">${escHtml(t(g.inGame ? "gb.btn_boosted" : "gb.btn_add"))}</button>
        </div>`;

      const togBtn = row.querySelector("button");
      togBtn.addEventListener("click", async () => {
        const act = g.inGame ? "remove" : "add";
        togBtn.disabled = true;
        const r = await ctl("game_toggle", g.pkg, act);
        if (r && r.ok) {
          const fresh = await apiGet("/api/game/state?force=1");
          if (fresh && fresh.ok) gameStateCache = fresh;
          else {
            if (act === "add") gameSet.add(g.pkg); else gameSet.delete(g.pkg);
            gameStateCache.games = Array.from(gameSet);
          }
          renderGames();
          syncOverviewAndToggles();
          showToast(t(act === "add" ? "gb.toast_added" : "gb.toast_removed", { app: g.label }));
        } else {
          togBtn.disabled = false;
          showToast(t("toast.save_failed"));
        }
      });

      const pSel = row.querySelector(".gb-p-sel");
      if (pSel) {
        pSel.addEventListener("change", async () => {
          const nv = pSel.value;
          pSel.disabled = true;
          const r = await ctl("game_profile", g.pkg, nv);
          pSel.disabled = false;
          if (r && r.ok) {
            profiles[g.pkg] = nv;
            g.prof = nv;
            showToast(t("toast.gb_prof", { app: g.label, prof: nv }));
          } else {
            pSel.value = g.prof;
            showToast(t("toast.save_failed"));
          }
        });
      }
      const sSel = row.querySelector(".gb-s-sel");
      if (sSel) {
        sSel.addEventListener("change", async () => {
          const nv = sSel.value;
          sSel.disabled = true;
          const r = await ctl("game_downscale", g.pkg, nv);
          sSel.disabled = false;
          if (r && r.ok) {
            downscales[g.pkg] = nv;
            g.scale = nv;
            showToast(t("toast.gb_scale", { app: g.label, scale: nv }));
          } else {
            sSel.value = g.scale;
            showToast(t(r?.err === "not_a_game" ? "gb.err_not_game" : "toast.save_failed"));
          }
        });
      }
      box.appendChild(row);
    });
  }

  async function loadGameSection(force = false) {
    const box = $("gb-games-list");
    if (box && !allAppsList.length && !gameStateCache) {
      box.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    }
    loadAppMeta(false);
    const q = force ? "?force=1" : "";
    const [appsRes, gsRes] = await Promise.all([
      allAppsList.length && !force ? Promise.resolve({ ok: true, apps: allAppsList }) : apiGet("/api/apps" + q),
      apiGet("/api/game/state" + q),
    ]);
    if (appsRes && Array.isArray(appsRes.apps)) {
      allAppsList = appsRes.apps;
      appsRes.apps.forEach((a) => {
        if (a && a.pkg && a.label && a.label !== a.pkg) appMeta.set(a.pkg, { label: a.label });
      });
    }
    if (gsRes && gsRes.ok) gameStateCache = gsRes;
    if (!appsRes?.ok && !allAppsList.length && !gsRes?.ok && !gameStateCache) {
      if (box) box.innerHTML = `<div class="empty-note">${escHtml(t("err.load_failed"))}</div>`;
      return;
    }
    renderGames();
  }

  /* ---- System > Hibernator & Safe Freeze ---- */
  function renderHibApps() {
    const box = $("hib-apps-list");
    if (!box) return;
    if (!hibStateCache) hibStateCache = { apps: [], frozen: [], running: [] };
    const hs = hibStateCache;
    const hibSet = new Set(Array.isArray(hs.apps) ? hs.apps : []);
    const frzSet = new Set(Array.isArray(hs.frozen) ? hs.frozen : []);
    const runSet = new Set(Array.isArray(hs.running) ? hs.running : []);
    const q = ($("hib-search")?.value || "").toLowerCase().trim();

    const pkgs = new Set();
    allAppsList.forEach((a) => { if (a.pkg) pkgs.add(a.pkg); });
    hibSet.forEach((p) => pkgs.add(p));
    frzSet.forEach((p) => pkgs.add(p));

    const caps = (lastStateData && lastStateData.capabilities) || {};
    const protSet = new Set([
      caps.home_launcher, caps.ime_pkg, caps.root_mgr_pkg,
      "com.flow.app", "com.android.systemui", "com.termux",
      "com.android.phone", "com.android.providers.telephony", "com.android.mms",
      "com.google.android.gms", "com.android.vending", "com.android.settings",
      "com.android.keychain", "com.topjohnwu.magisk", "me.weishu.kernelsu", "me.bmax.apatch",
    ].filter(Boolean));

    const list = Array.from(pkgs).map((pkg) => ({
      pkg,
      label: nicePkgLabel(pkg),
      hib: hibSet.has(pkg),
      frz: frzSet.has(pkg),
      run: runSet.has(pkg),
      prot: protSet.has(pkg),
    })).filter((a) => {
      if (hibFilter === "hib" && !a.hib) return false;
      if (hibFilter === "frz" && !a.frz) return false;
      return !q || a.label.toLowerCase().includes(q) || a.pkg.toLowerCase().includes(q);
    });

    list.sort((a, b) => {
      if (a.hib !== b.hib) return a.hib ? -1 : 1;
      if (a.frz !== b.frz) return a.frz ? -1 : 1;
      if (a.run !== b.run) return a.run ? -1 : 1;
      return APP_COLLATOR.compare(a.label, b.label);
    });

    setText("hib-list-sub", t("hib.list_sub", { hib: hibSet.size, frz: frzSet.size, run: runSet.size }));
    box.innerHTML = "";
    if (!list.length) {
      box.innerHTML = `<div class="empty-note">${escHtml(t("common.no_matching_apps"))}</div>`;
      return;
    }

    list.slice(0, 140).forEach((a) => {
      const row = document.createElement("div");
      row.className = "detail-row hib-row";
      const actHtml = a.prot
        ? `<span class="chip-btn protected">${escHtml(t("common.protected"))}</span>`
        : `<button type="button" class="chip-btn act-hib ${a.hib ? "on-hib" : ""}">${escHtml(t(a.hib ? "hib.btn_hibernated" : "hib.btn_hibernate"))}</button>
           <button type="button" class="chip-btn act-frz ${a.frz ? "on-frz" : ""}">${escHtml(t(a.frz ? "hib.btn_frozen" : "hib.btn_freeze"))}</button>`;
      const stateStr = a.frz ? t("hib.st_frozen") : (a.run ? t("hib.st_running") : t("hib.st_idle"));
      row.innerHTML = `
        <div class="row-left">
          ${renderAppAvatarHtml(a.pkg)}
          <div class="row-txt">
            <div class="row-title"><span class="run-dot ${a.run ? "on" : "off"}"></span><span class="row-title-txt">${escHtml(a.label)}</span></div>
            <div class="row-sub">${escHtml(stateStr)} • ${escHtml(a.pkg)}</div>
          </div>
        </div>
        <div class="row-actions">${actHtml}</div>`;

      if (!a.prot) {
        const hibBtn = row.querySelector(".act-hib");
        hibBtn.addEventListener("click", async () => {
          if (hibBtn.disabled) return;
          hibBtn.disabled = true;
          const act = a.hib ? "remove" : "add";
          if (act === "add") hibSet.add(a.pkg); else hibSet.delete(a.pkg);
          hs.apps = Array.from(hibSet);
          renderHibApps();
          syncOverviewAndToggles();
          try {
            const r = await ctl("hibernate_toggle", a.pkg, act);
            if (r && r.ok) {
              showToast(t(act === "add" ? "hib.toast_added" : "hib.toast_removed", { app: a.label }));
            } else {
              if (act === "add") hibSet.delete(a.pkg); else hibSet.add(a.pkg);
              hs.apps = Array.from(hibSet);
              renderHibApps();
              syncOverviewAndToggles();
              showToast(t("toast.save_failed"));
            }
          } finally {
            hibBtn.disabled = false;
          }
        });
        const frzBtn = row.querySelector(".act-frz");
        frzBtn.addEventListener("click", async () => {
          if (frzBtn.disabled) return;
          const act = a.frz ? "unfreeze" : "freeze";
          frzBtn.disabled = true;
          try {
            const r = await ctl("freeze_toggle", a.pkg, act);
            if (r && r.ok) {
              if (act === "freeze") { frzSet.add(a.pkg); runSet.delete(a.pkg); }
              else frzSet.delete(a.pkg);
              hs.frozen = Array.from(frzSet);
              hs.running = Array.from(runSet);
              renderHibApps();
              showToast(t(act === "freeze" ? "hib.toast_frozen" : "hib.toast_unfrozen", { app: a.label }));
            } else {
              showToast(r?.err || t("toast.save_failed"));
            }
          } finally {
            frzBtn.disabled = false;
          }
        });
      }
      box.appendChild(row);
    });
  }

  async function loadHibSection(force = false) {
    const box = $("hib-apps-list");
    if (box && !allAppsList.length && !hibStateCache) {
      box.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    }
    loadAppMeta(false);
    const q = force ? "?force=1" : "";
    const [appsRes, hibRes] = await Promise.all([
      allAppsList.length && !force ? Promise.resolve({ ok: true, apps: allAppsList }) : apiGet("/api/apps" + q),
      apiGet("/api/hib/state" + q),
    ]);
    if (appsRes && Array.isArray(appsRes.apps)) {
      allAppsList = appsRes.apps;
      appsRes.apps.forEach((a) => {
        if (a && a.pkg && a.label && a.label !== a.pkg) appMeta.set(a.pkg, { label: a.label });
      });
    }
    if (hibRes && hibRes.ok) hibStateCache = hibRes;
    if (!appsRes?.ok && !allAppsList.length && !hibRes?.ok && !hibStateCache) {
      if (box) box.innerHTML = `<div class="empty-note">${escHtml(t("err.load_failed"))}</div>`;
      return;
    }
    renderHibApps();
  }

  /* ---- System > Doze Whitelist ---- */
  function renderDozeApps() {
    const box = $("doze-list");
    if (!box || !dozeCache) return;
    const userWl = new Set(Array.isArray(dozeCache.user) ? dozeCache.user : []);
    const sysWl = new Set(Array.isArray(dozeCache.system) ? dozeCache.system : []);
    const third = Array.isArray(dozeCache.third_party) ? dozeCache.third_party : allAppsList.map((x) => x.pkg);
    const q = ($("doze-search")?.value || "").toLowerCase().trim();

    let rows;
    if (dozeFilter === "system") {
      rows = Array.from(sysWl).map((pkg) => ({ pkg, label: nicePkgLabel(pkg), sys: true, wl: true }));
    } else {
      const pool = new Set([...third, ...userWl]);
      rows = Array.from(pool).filter((p) => !sysWl.has(p)).map((pkg) => ({
        pkg,
        label: nicePkgLabel(pkg),
        sys: false,
        wl: userWl.has(pkg),
      }));
    }
    rows = rows.filter((a) => !q || a.label.toLowerCase().includes(q) || a.pkg.toLowerCase().includes(q));
    rows.sort((a, b) => (a.wl !== b.wl ? (a.wl ? -1 : 1) : APP_COLLATOR.compare(a.label, b.label)));

    box.innerHTML = "";
    if (!rows.length) {
      box.innerHTML = `<div class="empty-note">${escHtml(t("wl.empty"))}</div>`;
      return;
    }

    rows.slice(0, 140).forEach((a) => {
      const row = document.createElement("div");
      row.className = "detail-row";
      const btnHtml = a.sys
        ? `<span class="chip-btn protected">${escHtml(t("wl.sys_badge"))}</span>`
        : `<button type="button" class="chip-btn ${a.wl ? "on-wl" : ""}">${escHtml(t(a.wl ? "wl.btn_allowed" : "wl.btn_allow"))}</button>`;
      row.innerHTML = `
        <div class="row-left">
          ${renderAppAvatarHtml(a.pkg)}
          <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(a.label)}</span></div><div class="row-sub">${escHtml(a.pkg)}</div></div>
        </div>
        <div class="row-actions">${btnHtml}</div>`;
      if (!a.sys) {
        const btn = row.querySelector("button");
        btn.addEventListener("click", async () => {
          if (btn.disabled) return;
          const act = a.wl ? "remove" : "add";
          btn.disabled = true;
          try {
            const r = await ctl("doze_wl_toggle", a.pkg, act);
            if (r && r.ok) {
              if (act === "add") userWl.add(a.pkg); else userWl.delete(a.pkg);
              dozeCache.user = Array.from(userWl);
              renderDozeApps();
              showToast(t(act === "add" ? "wl.toast_added" : "wl.toast_removed", { app: a.label }));
            } else {
              showToast(t(r?.err === "system_protected" ? "wl.toast_sys_err" : "wl.toast_err"));
            }
          } finally {
            btn.disabled = false;
          }
        });
      }
      box.appendChild(row);
    });
  }

  async function loadDozeSection(force = false) {
    const box = $("doze-list");
    if (box && !dozeCache) box.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    loadAppMeta(false);
    const d = await apiGet("/api/doze/whitelist" + (force ? "?force=1" : ""));
    if (d && d.ok) {
      dozeCache = d;
      renderDozeApps();
    } else if (!dozeCache && box) {
      box.innerHTML = `<div class="empty-note">${escHtml(t("err.load_failed"))}</div>`;
    }
  }

  /* ---- Fullscreen Memory Inspector ---- */
  function renderMemProcs() {
    const d = memDataCache;
    if (!d || !d.ok) return;
    const tot = Number(d.mem_total_mb || 0);
    const used = Number(d.mem_used_mb || 0);
    const avail = Number(d.mem_avail_mb || 0);
    const apps = Number(d.apps_mb || 0);
    const sys = Number(d.sys_mb || 0);
    const zram = Number(d.zram_ram_mb || 0);
    const pct = tot > 0 ? Math.round((used / tot) * 100) : 0;

    setText("mem-v-sub", t("mem_v.hdr_sub", { tot: tot.toLocaleString(), swap: Number(d.swap_total_mb || 0).toLocaleString() }));
    setText("mem-sum-used", `${Math.round(used).toLocaleString()} MB / ${tot.toLocaleString()} MB`);
    setText("mem-sum-avail", t("mem_v.avail_sub", { free: Math.round(avail).toLocaleString(), zram: Math.round(zram), ratio: Number(d.zram_ratio || 1).toFixed(2) }));
    setText("mem-sum-pct", `${pct}%`);
    setText("mc-apps", `${Math.round(apps).toLocaleString()} MB`);
    setText("mc-sys", `${Math.round(sys).toLocaleString()} MB`);
    setText("mc-zram", `${Math.round(zram)} MB`);
    setText("mc-free", `${Math.round(avail).toLocaleString()} MB`);

    const bar = $("mem-stack-bar");
    if (bar && tot > 0) {
      const pA = Math.min(100, (apps / tot) * 100).toFixed(1);
      const pS = Math.min(100, (sys / tot) * 100).toFixed(1);
      const pZ = Math.min(100, (zram / tot) * 100).toFixed(1);
      bar.innerHTML =
        `<div class="stor-seg" style="width:${pA}%;background:var(--accent)"></div>` +
        `<div class="stor-seg" style="width:${pS}%;background:var(--ok)"></div>` +
        `<div class="stor-seg" style="width:${pZ}%;background:var(--warn)"></div>`;
    }

    const q = ($("mem-search")?.value || "").toLowerCase().trim();
    const procs = (Array.isArray(d.processes) ? d.processes : []).filter((p) => {
      if (memFilter === "active" && p.state !== "foreground" && p.state !== "service") return false;
      if (memFilter === "cached" && p.state !== "cached" && p.state !== "paused") return false;
      if (memFilter === "frozen" && p.state !== "frozen") return false;
      const lbl = nicePkgLabel(p.pkg || p.name).toLowerCase();
      return !q || lbl.includes(q) || String(p.name || "").toLowerCase().includes(q) || String(p.pkg || "").toLowerCase().includes(q);
    });

    procs.sort((a, b) => {
      if (memSort === "zram") return Number(b.swap_mb || 0) - Number(a.swap_mb || 0);
      if (memSort === "name") return APP_COLLATOR.compare(nicePkgLabel(a.pkg || a.name), nicePkgLabel(b.pkg || b.name));
      return Number(b.pss_mb || 0) - Number(a.pss_mb || 0);
    });

    const box = $("mem-proc-list");
    if (!box) return;
    box.innerHTML = "";
    if (!procs.length) {
      box.innerHTML = `<div class="empty-note">${escHtml(t("mem_v.empty"))}</div>`;
      return;
    }

    const memStMap = {
      foreground: "mem_v.st_fg",
      service: "mem_v.st_svc",
      cached: "mem_v.st_cac",
      paused: "mem_v.st_paused",
      frozen: "mem_v.st_frz",
    };

    procs.forEach((p) => {
      const card = document.createElement("div");
      const exp = memExpandedPid === p.pid;
      card.className = "proc-card" + (exp ? " open" : "");
      const idKey = p.user_app ? p.pkg : (p.pkg || p.name);
      const baseLbl = nicePkgLabel(idKey);
      const pName = String(p.name || "");
      const colonIdx = pName.indexOf(":");
      const procSuffix = (colonIdx > 0 && !baseLbl.endsWith(pName.slice(colonIdx))) ? pName.slice(colonIdx) : "";
      const lbl = procSuffix ? `${baseLbl} (${procSuffix})` : baseLbl;
      const stCls = p.state === "foreground" ? "fg" : (p.state === "service" ? "svc" : (p.state === "frozen" ? "frozen" : (p.state === "paused" ? "paused" : "cached")));
      const stLbl = t(memStMap[p.state] || "mem_v.st_cac");
      card.innerHTML = `
        <div class="proc-top">
          <div class="row-left">
            ${renderAppAvatarHtml(idKey)}
            <div class="row-txt">
              <div class="row-title"><span class="row-title-txt">${escHtml(lbl)}</span></div>
              <div class="row-sub tnum">PID ${p.pid} • ${escHtml(p.name)}</div>
            </div>
          </div>
          <div class="proc-badges">
            <span class="proc-state ${stCls}">${escHtml(stLbl)}</span>
            <strong class="tnum" style="font-size:12.5px">${Number(p.pss_mb || 0).toFixed(0)} MB</strong>
            <svg class="proc-chev" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><polyline points="6 9 12 15 18 9"/></svg>
          </div>
        </div>
        ${exp ? `
          <div class="proc-extra tnum">
            <div class="proc-kv">
              <div><small>${escHtml(t("mem_v.kv_pss"))}</small><strong>${Number(p.pss_mb || 0).toFixed(1)} / ${Number(p.rss_mb || 0).toFixed(0)}M</strong></div>
              <div><small>${escHtml(t("mem_v.kv_zram"))}</small><strong>${Number(p.swap_mb || 0).toFixed(1)} MB</strong></div>
              <div><small>${escHtml(t("mem_v.kv_cpu"))}</small><strong>${fmtDur(Math.round(p.cpu_sec || 0))}</strong></div>
              <div><small>${escHtml(t("mem_v.kv_threads"))}</small><strong>${p.threads || 1}</strong></div>
            </div>
            ${(p.user_app && !p.protected) ? `
              <div class="proc-acts">
                <button type="button" class="chip-btn act-mfrz ${p.state === "frozen" ? "on-frz" : ""}">${escHtml(t(p.state === "frozen" ? "mem_v.btn_unfreeze" : "mem_v.btn_freeze"))}</button>
                <button type="button" class="chip-btn danger act-mstop">${escHtml(t("mem_v.btn_stop"))}</button>
              </div>` : ""}
          </div>` : ""}`;

      card.addEventListener("click", (e) => {
        if (e.target.closest("button")) return;
        memExpandedPid = (memExpandedPid === p.pid) ? null : p.pid;
        renderMemProcs();
      });

      if (exp && p.user_app && !p.protected) {
        const mfrz = card.querySelector(".act-mfrz");
        mfrz?.addEventListener("click", async (e) => {
          e.stopPropagation();
          if (mfrz.disabled) return;
          const act = p.state === "frozen" ? "unfreeze" : "freeze";
          mfrz.disabled = true;
          try {
            const r = await apiPost("/api/memory/action", { action: act, pkg: p.pkg });
            if (r && r.ok) {
              showToast(t(act === "freeze" ? "hib.toast_frozen" : "hib.toast_unfrozen", { app: lbl }));
              await loadMemoryInspector();
            } else {
              showToast(r?.err || t("toast.save_failed"));
            }
          } finally {
            mfrz.disabled = false;
          }
        });
        const mstop = card.querySelector(".act-mstop");
        mstop?.addEventListener("click", async (e) => {
          e.stopPropagation();
          if (mstop.disabled) return;
          mstop.disabled = true;
          try {
            const r = await apiPost("/api/memory/action", { action: "force_stop", pkg: p.pkg });
            if (r && r.ok) {
              memExpandedPid = null;
              showToast(t("mem_v.stopped", { app: lbl }));
              await loadMemoryInspector();
            } else {
              showToast(r?.err || t("toast.save_failed"));
            }
          } finally {
            mstop.disabled = false;
          }
        });
      }
      box.appendChild(card);
    });
  }

  async function loadMemoryInspector() {
    const box = $("mem-proc-list");
    if (box && !memDataCache) box.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    loadAppMeta(false);
    const d = await apiGet("/api/memory");
    if (d && d.ok) {
      memDataCache = d;
      renderMemProcs();
    } else if (!memDataCache && box) {
      const msgKey = (HAS_NATIVE && d?.err !== "companion_only") ? "err.load_failed" : "mem_v.companion_req";
      box.innerHTML = `<div class="empty-note">${escHtml(t(msgKey))}</div>`;
    }
  }

  /* ---- Fullscreen Storage Breakdown & CX File Explorer ---- */
  const STOR_CAT_META = {
    apps_sys: { tKey: "cat.apps_sys", color: "#E4E4E7", catKey: null },
    videos: { tKey: "cat.videos", color: "#F87171", catKey: "videos" },
    images: { tKey: "cat.images", color: "#34D399", catKey: "images" },
    audio: { tKey: "cat.audio", color: "#F59E0B", catKey: "audio" },
    docs: { tKey: "cat.docs", color: "#A1A1AA", catKey: "docs" },
    other: { tKey: "cat.other", color: "#71717A", catKey: "other" },
    free: { tKey: "cat.free", color: "rgba(161,161,170,0.22)", catKey: null },
  };

  function renderStorageBreakdown(d) {
    if (!d || !d.ok) return;
    storBreakCache = d;
    if (d.root) {
      cxRoot = d.root;
      if (!anVolRoot) anVolRoot = d.root;
      if (!cxActiveRoot) cxActiveRoot = d.root;
    }
    const usedG = Number(d.used_gb || 0).toFixed(1);
    const freeG = Number(d.free_gb || 0).toFixed(1);
    const totG = Number(d.total_gb || 0).toFixed(1);
    const pct = Math.min(100, Math.max(0, Number(d.used_pct || 0)));

    setText("stor-v-sub", t("cx.sub_used", { used: usedG, free: freeG, tot: totG }));
    setText("stor-pct-pill", `${pct.toFixed(1)}%`);
    setText("cx-donut-used", `${usedG} / ${totG} GB`);
    setText("cx-donut-free", t("stor_v.free_line", { free: freeG, tot: totG }));

    const heroBar = $("stor-hero-bar");
    if (heroBar) {
      heroBar.style.width = `${pct.toFixed(1)}%`;
      heroBar.style.background = pct >= 90 ? "var(--danger)" : (pct >= 75 ? "var(--warn)" : "var(--accent)");
    }

    const bar = $("stor-stack-bar");
    const grid = $("stor-cat-grid");
    if (!bar || !grid) return;
    bar.innerHTML = "";
    grid.innerHTML = "";
    (d.categories || []).forEach((c) => {
      const m = STOR_CAT_META[c.id] || { tKey: "cat.other", color: "#94A3B8", catKey: null };
      const seg = document.createElement("div");
      seg.className = "stor-seg";
      seg.style.width = `${Math.max(0.5, Number(c.pct || 0))}%`;
      seg.style.background = m.color;
      bar.appendChild(seg);

      const item = document.createElement("div");
      item.className = "stor-cat-item" + (m.catKey ? "" : " static");
      item.innerHTML = `
        <div class="stor-cat-left">
          <span class="cat-dot" style="background:${m.color}"></span>
          <span class="stor-cat-name">${escHtml(t(m.tKey))}</span>
        </div>
        <span class="stor-cat-val tnum">${Number(c.pct || 0).toFixed(1)}% • ${Number(c.gb || 0).toFixed(1)}G</span>`;
      if (m.catKey) {
        item.addEventListener("click", () => {
          if (!HAS_NATIVE) {
            showToast(t("stor_v.companion_req"));
            return;
          }
          openCxCategory(m.catKey);
        });
      }
      grid.appendChild(item);
    });
  }

  const CX_SVGS = {
    dir: '<svg viewBox="0 0 24 24" fill="currentColor" fill-opacity="0.18" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M20 20a2 2 0 0 0 2-2V8a2 2 0 0 0-2-2h-7.9a2 2 0 0 1-1.69-.9L9.6 3.9A2 2 0 0 0 7.93 3H4a2 2 0 0 0-2 2v13a2 2 0 0 0 2 2Z"/></svg>',
    image: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><rect width="18" height="18" x="3" y="3" rx="2" ry="2"/><circle cx="9" cy="9" r="2"/><path d="m21 15-3.086-3.086a2 2 0 0 0-2.828 0L6 21"/></svg>',
    video: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><rect width="18" height="14" x="3" y="5" rx="2"/><polygon points="10 9 15 12 10 15 10 9" fill="currentColor" fill-opacity="0.25"/></svg>',
    audio: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M9 18V5l12-2v13"/><circle cx="6" cy="18" r="3"/><circle cx="18" cy="16" r="3"/></svg>',
    apk: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M21 8a2 2 0 0 0-1-1.73l-7-4a2 2 0 0 0-2 0l-7 4A2 2 0 0 0 3 8v8a2 2 0 0 0 1 1.73l7 4a2 2 0 0 0 2 0l7-4A2 2 0 0 0 21 16Z"/><path d="m3.3 7 8.7 5 8.7-5"/><path d="M12 22V12"/></svg>',
    archive: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><rect width="20" height="5" x="2" y="3" rx="1"/><path d="M4 8v11a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8"/><path d="M10 12h4"/></svg>',
    pdf: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M14.5 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V7.5L14.5 2z"/><polyline points="14 2 14 8 20 8"/><line x1="8" y1="13" x2="16" y2="13"/><line x1="8" y1="17" x2="13" y2="17"/></svg>',
    code: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M14.5 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V7.5L14.5 2z"/><polyline points="14 2 14 8 20 8"/><path d="m10 13-2 2 2 2"/><path d="m14 17 2-2-2-2"/></svg>',
    doc: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M14.5 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V7.5L14.5 2z"/><polyline points="14 2 14 8 20 8"/><line x1="16" y1="13" x2="8" y2="13"/><line x1="16" y1="17" x2="8" y2="17"/></svg>',
    other: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M14.5 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V7.5L14.5 2z"/><polyline points="14 2 14 8 20 8"/></svg>',
    main: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><rect x="5" y="2" width="14" height="20" rx="2"/><line x1="12" y1="18" x2="12.01" y2="18"/></svg>',
    dl: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/><polyline points="7 10 12 15 17 10"/><line x1="12" y1="15" x2="12" y2="3"/></svg>',
    viewList: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><line x1="8" y1="6" x2="21" y2="6"/><line x1="8" y1="12" x2="21" y2="12"/><line x1="8" y1="18" x2="21" y2="18"/><line x1="3" y1="6" x2="3.01" y2="6"/><line x1="3" y1="12" x2="3.01" y2="12"/><line x1="3" y1="18" x2="3.01" y2="18"/></svg>',
    viewGrid: '<svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><rect width="7" height="7" x="3" y="3" rx="1"/><rect width="7" height="7" x="14" y="3" rx="1"/><rect width="7" height="7" x="14" y="14" rx="1"/><rect width="7" height="7" x="3" y="14" rx="1"/></svg>',
  };

  function fileIconInfo(it) {
    if (it.is_dir || it.cat === "dir") {
      const special = /^(DCIM|Download|Documents|Pictures|Movies)$/i.test(String(it.name || ""));
      return { cls: special ? "cat-dir-filled" : "cat-dir", svg: CX_SVGS.dir };
    }
    const map = {
      image: ["cat-img", CX_SVGS.image],
      video: ["cat-vid", CX_SVGS.video],
      audio: ["cat-aud", CX_SVGS.audio],
      apk: ["cat-apk", CX_SVGS.apk],
      archive: ["cat-arc", CX_SVGS.archive],
      pdf: ["cat-pdf", CX_SVGS.pdf],
      code: ["cat-code", CX_SVGS.code],
      doc: ["cat-doc", CX_SVGS.doc],
    };
    const hit = map[it.cat];
    return hit ? { cls: hit[0], svg: hit[1] } : { cls: "cat-other", svg: CX_SVGS.other };
  }

  function fileThumbHtml(it, lg) {
    const ico = fileIconInfo(it);
    if (HAS_NATIVE && !it.is_dir && (it.cat === "image" || it.cat === "apk")) {
      const ep = it.cat === "apk" ? "apk-icon" : "thumb";
      const src = `https://flow-icon.local/${ep}?path=${encodeURIComponent(it.path)}`;
      return `<img class="cx-thumb${lg ? " lg" : ""}" src="${src}" loading="lazy" alt="" data-fallback-cls="${ico.cls}" data-fallback-lg="${lg ? "1" : "0"}" data-fallback-cat="${escHtml(it.cat || "other")}">`;
    }
    return `<div class="cx-ico${lg ? " lg" : ""} ${ico.cls}">${ico.svg}</div>`;
  }

  function fileTypeRankKey(it) {
    if (it.is_dir) return "0dir";
    const n = String(it.name || "");
    const dot = n.lastIndexOf(".");
    const ext = dot > 0 ? n.slice(dot + 1).toLowerCase() : "";
    return `${it.cat || "other"}:${ext}`;
  }

  function renderCxCrumbs() {
    const box = $("cx-crumbs");
    if (!box) return;
    box.innerHTML = "";
    const addCrumb = (lbl, active, fn, withSep) => {
      if (withSep) {
        const sep = document.createElement("span");
        sep.className = "cx-crumb-sep";
        sep.setAttribute("aria-hidden", "true");
        sep.innerHTML = '<svg width="13" height="13" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><polyline points="9 18 15 12 9 6"/></svg>';
        box.appendChild(sep);
      }
      const b = document.createElement("button");
      b.type = "button";
      b.className = "cx-crumb-btn" + (active ? " active" : "");
      b.textContent = lbl;
      b.addEventListener("click", fn);
      box.appendChild(b);
    };
    addCrumb(t("stor_v.home"), cxPath === "home", () => {
      cxPath = "home"; cxCategory = null; cxSelected.clear(); renderCxExplorer();
    }, false);
    if (cxPath === "cat") {
      const catNames = {
        images: t("cx.t_img"),
        videos: t("cx.t_vid"),
        audio: t("cx.t_aud"),
        docs: t("cx.t_doc"),
        apks: t("cx.t_apk"),
        archives: t("cx.t_arc"),
        new_files: t("cx.t_new"),
        large: t("an.large"),
        trash: t("cx.t_trash"),
        other: t("cat.other"),
      };
      addCrumb(catNames[cxCategory] || String(cxCategory || "").toUpperCase(), true, () => {}, true);
    } else if (cxPath !== "home") {
      const baseRoot = cxActiveRoot || cxRoot;
      const baseLbl = (baseRoot === cxRoot) ? t("cx.internal") : t("cx.sd_card");
      addCrumb(baseLbl, cxPath === baseRoot, () => openCxPath(baseRoot), true);
      if (cxPath.startsWith(baseRoot + "/")) {
        const rel = cxPath.slice(baseRoot.length + 1).split("/").filter(Boolean);
        let acc = baseRoot;
        rel.forEach((seg, idx) => {
          acc += "/" + seg;
          const target = acc;
          addCrumb(seg, idx === rel.length - 1, () => openCxPath(target), true);
        });
      }
    }
    requestAnimationFrame(() => { box.scrollLeft = box.scrollWidth; });
  }

  function fileExtLower(name) {
    const s = String(name || "").toLowerCase();
    const dot = s.lastIndexOf(".");
    return dot >= 0 ? s.slice(dot) : "";
  }
  function isRawApkFile(it) {
    return fileExtLower(it?.name || it?.path) === ".apk";
  }
  function isSplitApkFile(it) {
    const ext = fileExtLower(it?.name || it?.path);
    return ext === ".xapk" || ext === ".apks" || ext === ".apkm";
  }

  async function refreshAfterFileMutation(ctxMode) {
    if (ctxMode === "analyze_dir") {
      await openAnalyzeDir(anPath, anVolRoot);
      const sb = await apiGet("/api/storage/breakdown?force=1");
      if (sb && sb.ok) renderStorageBreakdown(sb);
    } else if (ctxMode === "analyze_large") {
      await loadAnalyzeLarge();
      const sb = await apiGet("/api/storage/breakdown?force=1");
      if (sb && sb.ok) renderStorageBreakdown(sb);
    } else {
      await refreshCxCurrent();
    }
  }

  async function launchExternalFile(it) {
    if (!it || !it.path) return;
    if (!HAS_NATIVE || typeof window.FlowNative?.openFile !== "function") {
      showToast(t("cx.open_companion"));
      return;
    }
    if (openFileInFlight) return;
    openFileInFlight = true;
    showToast(t("cx.opening_file"));
    try {
      const r = await nativeOpenFile(it.path, "");
      if (!r || !r.ok) showToast(t("cx.open_err"));
    } finally {
      openFileInFlight = false;
    }
  }

  function openRenamePrompt(it, ctxMode = "browse", onSuccess) {
    if (!it || !it.path || fxOpInFlight) return;
    const itemName = it.name || String(it.path).split("/").pop() || "";
    $("fx-modal-title").textContent = t("cx.rename");
    $("fx-modal-body").innerHTML = `<div class="sheet-sec">
      <input type="text" class="cx-input" id="fx-rename-inp" value="${escHtml(itemName)}">
      <button type="button" class="primary-btn" id="btn-fx-rename-save">${escHtml(t("cx.save"))}</button>
    </div>`;
    $("fx-modal")?.classList.remove("hidden");
    const inp = $("fx-rename-inp");
    const saveBtn = $("btn-fx-rename-save");
    const submit = async () => {
      const nv = (inp?.value || "").trim();
      if (!nv || !saveBtn || fxOpInFlight) return;
      if (nv === itemName) {
        $("fx-modal")?.classList.add("hidden");
        return;
      }
      fxOpInFlight = true;
      saveBtn.disabled = true;
      try {
        const r = await apiPost("/api/files/op", { op: "rename", paths: [it.path], name: nv });
        if (r && r.ok) {
          if (typeof onSuccess === "function") onSuccess();
          $("fx-modal")?.classList.add("hidden");
          showToast(t("cx.toast_renamed", { name: nv }));
          await refreshAfterFileMutation(ctxMode);
        } else {
          showToast(r?.err || t("cx.err_rename"));
        }
      } finally {
        saveBtn.disabled = false;
        fxOpInFlight = false;
      }
    };
    saveBtn?.addEventListener("click", submit);
    inp?.addEventListener("keydown", (e) => { if (e.key === "Enter") submit(); });
    setTimeout(() => {
      if (!inp) return;
      inp.focus();
      const dot = !it.is_dir ? itemName.lastIndexOf(".") : -1;
      inp.setSelectionRange(0, dot > 0 ? dot : itemName.length);
    }, 40);
  }

  function openDeleteConfirmPrompt(items, isTrashView, ctxMode = "browse", onSuccess) {
    if (!Array.isArray(items) || !items.length || fxOpInFlight) return;
    const paths = items.map((x) => (typeof x === "string" ? x : x.path)).filter(Boolean);
    if (!paths.length) return;
    const nameOf = (idx) => {
      const x = items[idx];
      return (typeof x === "object" && x?.name) ? x.name : String(paths[idx]).split("/").pop();
    };
    const previewNames = paths.slice(0, 2).map((_, i) => nameOf(i)).join(", ");
    const msg = paths.length === 1
      ? t("cx.del_confirm_one", { name: nameOf(0) })
      : t("cx.del_confirm_many", { n: paths.length, preview: previewNames });
    $("fx-modal-title").textContent = t("cx.del_title");
    $("fx-modal-body").innerHTML = `<div class="sheet-sec">
      <div class="cx-confirm-box">${escHtml(msg)}</div>
      <div class="cx-modal-acts">
        <button type="button" class="secondary-btn" id="btn-fx-del-cancel">${escHtml(t("common.cancel"))}</button>
        <button type="button" class="primary-btn danger" id="btn-fx-del-go">${escHtml(t("cx.del"))}</button>
      </div>
    </div>`;
    $("fx-modal")?.classList.remove("hidden");
    $("btn-fx-del-cancel")?.addEventListener("click", () => {
      if (!fxOpInFlight) $("fx-modal")?.classList.add("hidden");
    });
    $("btn-fx-del-go")?.addEventListener("click", async function () {
      if (fxOpInFlight) return;
      const btn = this;
      const cancelBtn = $("btn-fx-del-cancel");
      fxOpInFlight = true;
      btn.disabled = true;
      if (cancelBtn) cancelBtn.disabled = true;
      try {
        const r = await apiPost("/api/files/op", { op: "delete", paths, permanent: !!isTrashView });
        if (r && r.ok) {
          if (typeof onSuccess === "function") onSuccess();
          $("fx-modal")?.classList.add("hidden");
          showToast(t((r.trashed || 0) > 0 ? "cx.toast_trashed" : "cx.toast_deleted", { n: r.deleted || paths.length }));
          await refreshAfterFileMutation(ctxMode);
        } else if (r && ((r.deleted || 0) > 0 || (r.trashed || 0) > 0)) {
          if (typeof onSuccess === "function") onSuccess();
          $("fx-modal")?.classList.add("hidden");
          showToast(`${r.err || t("cx.err_del")} (${r.deleted || r.trashed}/${paths.length})`);
          await refreshAfterFileMutation(ctxMode);
        } else {
          showToast(r?.err || t("cx.err_del"));
        }
      } finally {
        btn.disabled = false;
        if (cancelBtn) cancelBtn.disabled = false;
        fxOpInFlight = false;
      }
    });
  }

  function openApkInstallPrompt(it) {
    if (!it || !it.path || fxOpInFlight) return;
    $("fx-modal-title").textContent = t("cx.install_title");
    $("fx-modal-body").innerHTML = `<div class="sheet-sec">
      <div class="cx-confirm-box">${escHtml(t("cx.install_confirm", { name: it.name }))}</div>
      <div class="cx-modal-acts">
        <button type="button" class="secondary-btn" id="btn-fx-inst-cancel">${escHtml(t("common.cancel"))}</button>
        <button type="button" class="primary-btn" id="btn-fx-inst-go">${escHtml(t("cx.install_go"))}</button>
      </div>
    </div>`;
    $("fx-modal")?.classList.remove("hidden");
    $("btn-fx-inst-cancel")?.addEventListener("click", () => {
      if (!fxOpInFlight) $("fx-modal")?.classList.add("hidden");
    });
    $("btn-fx-inst-go")?.addEventListener("click", async function () {
      if (fxOpInFlight) return;
      const cancelBtn = $("btn-fx-inst-cancel");
      fxOpInFlight = true;
      this.disabled = true;
      if (cancelBtn) cancelBtn.disabled = true;
      showToast(t("cx.installing"));
      try {
        const r = await apiPost("/api/files/op", { op: "install_apk", paths: [it.path] });
        $("fx-modal")?.classList.add("hidden");
        showToast(r && r.ok ? t("cx.install_ok") : t("cx.install_err", { err: r?.err || "error" }));
      } finally {
        this.disabled = false;
        if (cancelBtn) cancelBtn.disabled = false;
        fxOpInFlight = false;
      }
    });
  }

  function openFileActionSheet(it, ctxMode = "browse") {
    if (!it || !it.path || fxOpInFlight) return;
    const rawApk = !it.is_dir && isRawApkFile(it);
    const splitApk = !it.is_dir && isSplitApkFile(it);
    const pStr = String(it.path);
    const slashIdx = pStr.lastIndexOf("/");
    const parentDir = slashIdx > 0 ? pStr.slice(0, slashIdx) : cxRoot;
    const showGotoFolder = !!parentDir && !(ctxMode === "browse" && cxPath === parentDir && !cxCategory);
    const metaParts = [pStr];
    if (!it.is_dir || Number(it.size || 0) > 0) metaParts.push(fmtBytes(it.size || 0));
    if (it.mtime) metaParts.push(fmtDateShort(it.mtime));

    $("fx-modal-title").textContent = it.name || t("cx.act_more");
    $("fx-modal-body").innerHTML = `<div class="sheet-sec">
      <div class="fx-sheet-meta tnum">${escHtml(metaParts.join(" • "))}</div>
      <div class="fx-action-list">
        ${rawApk ? `<button type="button" class="primary-btn" id="btn-fx-act-install">${escHtml(t("cx.act_install"))}</button>` : ""}
        ${(!it.is_dir || ctxMode === "browse") ? `<button type="button" class="${rawApk ? "secondary-btn" : "primary-btn"}" id="btn-fx-act-open">${escHtml(t((rawApk || splitApk) ? "cx.act_open_with" : "cx.act_open"))}</button>` : ""}
        ${showGotoFolder ? `<button type="button" class="secondary-btn" id="btn-fx-act-folder">${escHtml(t("cx.act_goto_folder"))}</button>` : ""}
        <button type="button" class="secondary-btn" id="btn-fx-act-rename">${escHtml(t("cx.rename"))}</button>
        <button type="button" class="secondary-btn danger" id="btn-fx-act-del">${escHtml(t("cx.del"))}</button>
      </div>
    </div>`;
    $("fx-modal")?.classList.remove("hidden");

    $("btn-fx-act-install")?.addEventListener("click", () => openApkInstallPrompt(it));
    $("btn-fx-act-open")?.addEventListener("click", async () => {
      $("fx-modal")?.classList.add("hidden");
      if (it.is_dir) openCxPath(it.path);
      else await launchExternalFile(it);
    });
    $("btn-fx-act-folder")?.addEventListener("click", () => {
      $("fx-modal")?.classList.add("hidden");
      setStorMode("browse", true);
      openCxPath(parentDir);
    });
    $("btn-fx-act-rename")?.addEventListener("click", () => openRenamePrompt(it, ctxMode));
    $("btn-fx-act-del")?.addEventListener("click", () => openDeleteConfirmPrompt([it], false, ctxMode));
  }

  async function openExplorerFile(it, ctxMode = "browse") {
    if (!it || !it.path) return;
    if (it.cat === "apk" || isRawApkFile(it) || isSplitApkFile(it)) {
      openFileActionSheet(it, ctxMode);
      return;
    }
    await launchExternalFile(it);
  }

  function renderCxHome() {
    const content = $("cx-home-content");
    if (!content) return;
    setActiveSeg("cx-home-tabs", "data-chtab", cxHomeTab);
    const vols = (storBreakCache && Array.isArray(storBreakCache.volumes) && storBreakCache.volumes.length)
      ? storBreakCache.volumes
      : [{ id: "internal", label: t("cx.t_main"), path: cxRoot, free_gb: storBreakCache?.free_gb || 0 }];

    if (cxHomeTab === "local") {
      const recOn = Number(lastStateData?.config?.recycle_bin_enabled ?? 1) !== 0;
      const tCnt = Number(storBreakCache?.trash_count || 0);
      const tBytes = Number(storBreakCache?.trash_bytes || 0);
      const tiles = vols.map((v) => ({
        title: v.id === "internal" ? t("cx.t_main") : (v.label || t("cx.sd_card")),
        sub: t("cx.sub_free", { free: Number(v.free_gb || 0).toFixed(1) }),
        cls: v.id === "internal" ? "cat-other" : "cat-doc",
        svg: CX_SVGS.main,
        go: () => { cxActiveRoot = v.path; openCxPath(v.path); },
      }));
      tiles.push({ title: t("cx.t_dl"), sub: `${cxRoot}/Download`, cls: "cat-apk", svg: CX_SVGS.dl, go: () => { cxActiveRoot = cxRoot; openCxPath(`${cxRoot}/Download`); } });
      tiles.push({ title: t("cx.t_apps"), sub: t("an.apps"), cls: "cat-vid", svg: CX_SVGS.apk, go: () => { setStorMode("analyze"); setAnalyzeSub("apps"); } });

      const grid = document.createElement("div");
      grid.className = "cx-tile-grid";
      tiles.forEach((tl) => {
        const b = document.createElement("button");
        b.type = "button";
        b.className = "cx-tile";
        b.innerHTML = `<div class="cx-ico ${tl.cls}">${tl.svg}</div>
          <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(tl.title)}</span></div><div class="row-sub tnum">${escHtml(tl.sub)}</div></div>`;
        b.addEventListener("click", () => {
          if (!HAS_NATIVE) { showToast(t("stor_v.companion_req")); return; }
          tl.go();
        });
        grid.appendChild(b);
      });

      const binCard = document.createElement("div");
      binCard.className = "cx-tile cx-tile-wide";
      binCard.innerHTML = `<div class="row-left" style="flex:1;min-width:0">
          <div class="cx-ico cat-arc">${CX_SVGS.archive}</div>
          <div class="row-txt">
            <div class="row-title"><span class="row-title-txt">${escHtml(t("cx.t_trash"))}</span></div>
            <div class="row-sub tnum" id="cx-trash-tile-sub">${escHtml(recOn ? t("cx.trash_sub", { n: tCnt, sz: fmtBytes(tBytes) }) : t("cx.trash_off"))}</div>
          </div>
        </div>
        <label class="switch" id="wrap-chk-recycle"><input type="checkbox" id="chk-recycle-bin"${recOn ? " checked" : ""}><span class="slider"></span></label>`;
      binCard.addEventListener("click", (e) => {
        if (e.target.closest("#wrap-chk-recycle")) return;
        if (!HAS_NATIVE) { showToast(t("stor_v.companion_req")); return; }
        openCxCategory("trash");
      });
      const recChk = binCard.querySelector("#chk-recycle-bin");
      recChk?.addEventListener("change", async () => {
        const v = recChk.checked ? 1 : 0;
        if (!lastStateData) lastStateData = { config: {} };
        if (!lastStateData.config) lastStateData.config = {};
        lastStateData.config.recycle_bin_enabled = v;
        setText("cx-trash-tile-sub", v ? t("cx.trash_sub", { n: tCnt, sz: fmtBytes(tBytes) }) : t("cx.trash_off"));
        const r = await saveConf("recycle_bin_enabled", v);
        if (r && r.ok) showToast(t(v ? "cx.recycle_on" : "cx.recycle_off"));
      });
      grid.appendChild(binCard);
      content.innerHTML = "";
      content.appendChild(grid);
      return;
    }

    const cats = (storBreakCache && storBreakCache.categories) || [];
    const findCat = (id) => cats.find((c) => c.id === id) || { gb: 0, count: 0, apk_count: 0, arc_count: 0, arc_bytes: 0 };
    const docsCat = findCat("docs");
    const libTiles = [
      { title: t("cx.t_img"), sub: t("cx.files_cnt", { n: findCat("images").count || 0, gb: Number(findCat("images").gb || 0).toFixed(1) }), cls: "cat-img", svg: CX_SVGS.image, cat: "images" },
      { title: t("cx.t_aud"), sub: t("cx.files_cnt", { n: findCat("audio").count || 0, gb: Number(findCat("audio").gb || 0).toFixed(1) }), cls: "cat-aud", svg: CX_SVGS.audio, cat: "audio" },
      { title: t("cx.t_vid"), sub: t("cx.files_cnt", { n: findCat("videos").count || 0, gb: Number(findCat("videos").gb || 0).toFixed(1) }), cls: "cat-vid", svg: CX_SVGS.video, cat: "videos" },
      { title: t("cx.t_doc"), sub: t("cx.files_cnt", { n: docsCat.count || 0, gb: Number(docsCat.gb || 0).toFixed(1) }), cls: "cat-doc", svg: CX_SVGS.doc, cat: "docs" },
      { title: t("cx.t_new"), sub: t("cx.new_sub"), cls: "cat-code", svg: CX_SVGS.other, cat: "new_files" },
      { title: t("cx.t_apk"), sub: t("cx.pkgs_cnt", { n: docsCat.apk_count || 0 }), cls: "cat-apk", svg: CX_SVGS.apk, cat: "apks" },
      { title: t("cx.t_arc"), sub: t("cx.files_cnt", { n: docsCat.arc_count || 0, gb: (Number(docsCat.arc_bytes || 0) / 1073741824).toFixed(1) }), cls: "cat-arc", svg: CX_SVGS.archive, cat: "archives" },
    ];
    const lgrid = document.createElement("div");
    lgrid.className = "cx-lib-grid";
    libTiles.forEach((lt) => {
      const b = document.createElement("button");
      b.type = "button";
      b.className = "cx-lib-tile";
      b.innerHTML = `<div class="cx-lib-ico cx-ico ${lt.cls}">${lt.svg}</div><div class="cx-lib-name">${escHtml(lt.title)}</div><div class="cx-lib-sub tnum">${escHtml(lt.sub)}</div>`;
      b.addEventListener("click", () => {
        if (!HAS_NATIVE) { showToast(t("stor_v.companion_req")); return; }
        openCxCategory(lt.cat);
      });
      lgrid.appendChild(b);
    });
    content.innerHTML = "";
    content.appendChild(lgrid);
  }

  function renderCxExplorer() {
    renderCxCrumbs();
    const homeWrap = $("stor-home-wrap");
    const browserCard = $("cx-browser-card");
    const area = $("cx-content-area");
    const tools = $("cx-tools-row");
    const pasteBar = $("cx-paste-bar");
    const trashBar = $("cx-trash-bar");
    const selBar = $("cx-sel-bar");
    const actBar = $("cx-action-bar");
    const mkdirBtn = $("btn-cx-mkdir");
    const homeBtn = $("btn-cx-home");
    const viewBtn = $("btn-cx-view");
    const dirBtn = $("btn-cx-sort-dir");
    const dirIco = $("cx-sort-dir-ico");
    const renBtn = $("cx-act-rename");
    if (!area) return;

    const isHome = (cxPath === "home");
    const isTrash = (cxPath === "cat" && cxCategory === "trash");
    const isDirMode = !isHome && cxPath !== "cat";

    homeWrap?.classList.toggle("hidden", !isHome);
    browserCard?.classList.toggle("hidden", isHome);
    homeBtn?.classList.toggle("hidden", isHome || storMode !== "browse");
    mkdirBtn?.classList.toggle("hidden", !isDirMode || !HAS_NATIVE);
    actBar?.classList.toggle("hidden", cxSelected.size === 0 || isHome || storMode !== "browse");
    pasteBar?.classList.toggle("hidden", !(cxClip && isDirMode));
    trashBar?.classList.toggle("hidden", !isTrash);
    if (isTrash) {
      $("btn-cx-restore-sel")?.classList.toggle("hidden", cxSelected.size === 0);
      if ($("btn-cx-empty-trash")) $("btn-cx-empty-trash").disabled = (cxItemsCache.length === 0);
    }

    if (cxClip) {
      setText("cx-paste-lbl", t(cxClip.mode === "move" ? "cx.clip_move" : "cx.clip_copy", { n: cxClip.paths.length }));
    }
    if (viewBtn) {
      viewBtn.innerHTML = cxGrid ? CX_SVGS.viewList : CX_SVGS.viewGrid;
      const vLbl = t(cxGrid ? "cx.view_list" : "cx.view_grid");
      viewBtn.title = vLbl;
      viewBtn.setAttribute("aria-label", vLbl);
    }
    if ($("btn-cx-up")) $("btn-cx-up").disabled = isHome;
    if (renBtn) renBtn.disabled = (cxSelected.size !== 1 || isTrash);
    if ($("cx-act-copy")) $("cx-act-copy").disabled = isTrash;
    if ($("cx-act-move")) $("cx-act-move").disabled = isTrash;

    setText("cx-sort-lbl", t(`cx.sort_${cxSort}`));
    $("cx-sort-menu")?.querySelectorAll("button").forEach((o) => {
      o.classList.toggle("active", o.getAttribute("data-csort") === cxSort);
    });
    if (dirBtn) {
      const dirLbl = t(cxSortDir === "asc" ? "cx.sort_asc" : "cx.sort_desc");
      dirBtn.title = dirLbl;
      dirBtn.setAttribute("aria-label", dirLbl);
    }
    if (dirIco) {
      dirIco.innerHTML = cxSortDir === "asc"
        ? '<path d="m18 15-6-6-6 6"/>'
        : '<polyline points="6 9 12 15 18 9"/>';
    }

    if (isHome) {
      tools?.classList.add("hidden");
      selBar?.classList.add("hidden");
      renderCxHome();
      return;
    }

    tools?.classList.remove("hidden");
    const q = ($("cx-search")?.value || "").toLowerCase().trim();
    const list = cxItemsCache.filter((it) => !q || String(it.name || "").toLowerCase().includes(q));
    list.sort((a, b) => {
      if (isDirMode && a.is_dir !== b.is_dir) return a.is_dir ? -1 : 1;
      let cmp = 0;
      if (cxSort === "size") cmp = Number(a.size || 0) - Number(b.size || 0);
      else if (cxSort === "date") cmp = Number(a.mtime || 0) - Number(b.mtime || 0);
      else if (cxSort === "type") cmp = APP_COLLATOR.compare(fileTypeRankKey(a), fileTypeRankKey(b));
      else cmp = APP_COLLATOR.compare(String(a.name || ""), String(b.name || ""));
      if (cmp === 0) cmp = APP_COLLATOR.compare(String(a.name || ""), String(b.name || ""));
      return cxSortDir === "desc" ? -cmp : cmp;
    });

    if (selBar) {
      selBar.classList.toggle("hidden", cxSelected.size === 0);
      if (cxSelected.size > 0) {
        setText("cx-sel-count", t("cx.sel_count", { n: cxSelected.size }));
        const allVisSelected = list.length > 0 && list.every((it) => cxSelected.has(it.path));
        setText("cx-selall-lbl", t(allVisSelected ? "cx.sel_none" : "cx.sel_all"));
      }
    }

    area.innerHTML = "";
    if (!list.length) {
      area.innerHTML = `<div class="empty-note">${escHtml(t(q ? "cx.empty_match" : "cx.empty"))}</div>`;
      return;
    }

    const wrap = document.createElement("div");
    wrap.className = cxGrid ? "cx-grid-files" : "detail-list";
    list.forEach((it) => {
      const checked = cxSelected.has(it.path);
      const dirMeta = Number(it.size || 0) > 0
        ? `${t("cx.items_cnt", { n: it.items || 0 })} • ${fmtBytes(it.size)}`
        : t("cx.items_cnt", { n: it.items || 0 });
      const subTxt = it.is_dir ? dirMeta : `${fmtBytes(it.size || 0)} • ${fmtDateShort(it.mtime)}`;
      const gridMeta = it.is_dir
        ? ((cxSort === "size" && Number(it.size || 0) > 0) ? fmtBytes(it.size) : t("cx.items_cnt", { n: it.items || 0 }))
        : fmtBytes(it.size || 0);
      const el = document.createElement("div");
      el.className = (cxGrid ? "cx-file-card" : "cx-file-row") + (checked ? " sel" : "");
      if (cxGrid) {
        el.innerHTML = `<label class="cx-chk-wrap"><input type="checkbox" class="cx-chk"${checked ? " checked" : ""}></label>
          ${fileThumbHtml(it, true)}
          <div class="cx-card-name">${escHtml(it.name)}</div>
          <div class="cx-card-meta tnum">${escHtml(gridMeta)}</div>`;
      } else {
        el.innerHTML = `<div class="row-left">
            ${fileThumbHtml(it, false)}
            <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(it.name)}</span></div><div class="row-sub tnum">${escHtml(subTxt)}</div></div>
          </div>
          <div style="display:flex;align-items:center;gap:6px;flex-shrink:0">
            ${!isTrash ? `<button type="button" class="cx-more-btn" aria-label="${escHtml(t("cx.act_more"))}">&#8943;</button>` : ""}
            <label class="cx-chk-wrap"><input type="checkbox" class="cx-chk"${checked ? " checked" : ""}></label>
          </div>`;
      }
      el.querySelector(".cx-more-btn")?.addEventListener("click", (e) => {
        e.stopPropagation();
        openFileActionSheet(it, "browse");
      });
      if (!isTrash) {
        el.addEventListener("contextmenu", (e) => {
          e.preventDefault();
          openFileActionSheet(it, "browse");
        });
      }
      const chkWrap = el.querySelector(".cx-chk-wrap");
      const chk = el.querySelector(".cx-chk");
      chkWrap?.addEventListener("click", (e) => e.stopPropagation());
      chk.addEventListener("change", () => {
        if (chk.checked) cxSelected.set(it.path, it);
        else cxSelected.delete(it.path);
        renderCxExplorer();
      });
      el.addEventListener("click", () => {
        if (cxSelected.size > 0) {
          if (cxSelected.has(it.path)) cxSelected.delete(it.path);
          else cxSelected.set(it.path, it);
          renderCxExplorer();
          return;
        }
        if (it.is_dir && !isTrash) {
          openCxPath(it.path);
        } else if (!isTrash) {
          openExplorerFile(it, "browse");
        } else {
          if (cxSelected.has(it.path)) cxSelected.delete(it.path);
          else cxSelected.set(it.path, it);
          renderCxExplorer();
        }
      });
      wrap.appendChild(el);
    });
    area.appendChild(wrap);
    if (!q && cxListTruncated && cxListTotal > cxItemsCache.length) {
      const note = document.createElement("div");
      note.className = "empty-note tnum";
      note.textContent = t("cx.truncated_note", { n: cxItemsCache.length, tot: cxListTotal });
      area.appendChild(note);
    }
  }

  async function openCxPath(dirPath) {
    const seq = ++cxReqSeq;
    setStorMode("browse", true);
    cxPath = dirPath;
    cxCategory = null;
    cxSelected.clear();
    cxListTruncated = false;
    cxListTotal = 0;
    const vols = (storBreakCache && storBreakCache.volumes) || [];
    const matchedV = vols.find((v) => dirPath === v.path || dirPath.startsWith(v.path + "/"));
    cxActiveRoot = matchedV ? matchedV.path : cxRoot;
    if ($("cx-search")) $("cx-search").value = "";
    renderCxExplorer();
    const area = $("cx-content-area");
    if (area) area.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    const r = await apiGet(`/api/files/list?path=${encodeURIComponent(dirPath)}`);
    if (seq !== cxReqSeq || !alive) return;
    if (r && r.ok && Array.isArray(r.items)) {
      if (r.root) cxActiveRoot = r.root;
      if (r.path) cxPath = r.path;
      cxItemsCache = r.items;
      cxListTruncated = !!r.truncated;
      cxListTotal = Number(r.total || r.items.length);
    } else {
      cxItemsCache = [];
      showToast(r?.err || t("cx.err_list"));
    }
    renderCxExplorer();
  }

  async function openCxCategory(cat) {
    const seq = ++cxReqSeq;
    setStorMode("browse", true);
    cxPath = "cat";
    cxCategory = cat;
    cxSelected.clear();
    cxListTruncated = false;
    cxListTotal = 0;
    if ($("cx-search")) $("cx-search").value = "";
    renderCxExplorer();
    const area = $("cx-content-area");
    if (area) area.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    const r = await apiGet(`/api/files/list?cat=${encodeURIComponent(cat)}`);
    if (seq !== cxReqSeq || !alive) return;
    if (r && r.ok && Array.isArray(r.items)) {
      cxItemsCache = r.items;
      cxListTruncated = !!r.truncated;
      cxListTotal = Number(r.total || r.items.length);
    } else {
      cxItemsCache = [];
      showToast(r?.err || t("cx.err_cat"));
    }
    renderCxExplorer();
  }

  function stepCxUp() {
    cxReqSeq++;
    const baseRoot = cxActiveRoot || cxRoot;
    if (cxPath === "cat" || cxPath === baseRoot) {
      cxPath = "home"; cxCategory = null; cxSelected.clear();
      renderCxExplorer();
      return;
    }
    if (cxPath.startsWith(baseRoot + "/")) {
      const idx = cxPath.lastIndexOf("/");
      const parent = idx > baseRoot.length ? cxPath.slice(0, idx) : baseRoot;
      openCxPath(parent);
      return;
    }
    cxPath = "home"; cxSelected.clear();
    renderCxExplorer();
  }

  function setStorMode(mode, skipLoad = false) {
    storMode = (mode === "analyze" || mode === "clean") ? mode : "browse";
    setActiveSeg("stor-mode-seg", "data-smode", storMode);
    $("stor-pane-browse")?.classList.toggle("hidden", storMode !== "browse");
    $("stor-pane-analyze")?.classList.toggle("hidden", storMode !== "analyze");
    $("stor-pane-clean")?.classList.toggle("hidden", storMode !== "clean");
    $("btn-cx-home")?.classList.toggle("hidden", storMode !== "browse" || cxPath === "home");
    $("cx-action-bar")?.classList.toggle("hidden", storMode !== "browse" || cxSelected.size === 0 || cxPath === "home");
    if (!skipLoad) {
      if (storMode === "analyze") loadAnalyzeTab();
      else if (storMode === "clean") loadCleanTab();
    }
  }

  function setAnalyzeSub(sub) {
    anSub = (sub === "apps" || sub === "large") ? sub : "storage";
    setActiveSeg("an-sub-seg", "data-ansub", anSub);
    $("an-storage-wrap")?.classList.toggle("hidden", anSub !== "storage");
    $("an-apps-wrap")?.classList.toggle("hidden", anSub !== "apps");
    $("an-large-wrap")?.classList.toggle("hidden", anSub !== "large");
    loadAnalyzeTab();
  }

  async function openAnalyzeDir(dirPath, rootOverride) {
    if (!HAS_NATIVE) { showToast(t("stor_v.companion_req")); return; }
    const seq = ++anReqSeq;
    if (rootOverride) anVolRoot = rootOverride;
    anPath = dirPath || anVolRoot;
    setText("an-path-lbl", anPath);
    const listEl = $("an-storage-list");
    if (listEl) listEl.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;

    const vols = (storBreakCache && storBreakCache.volumes) || [{ id: "internal", label: t("cx.t_main"), path: cxRoot }];
    const vp = $("an-vol-pills");
    if (vp) {
      vp.innerHTML = "";
      vols.forEach((v) => {
        const b = document.createElement("button");
        b.type = "button";
        b.className = "chip-btn" + (v.path === anVolRoot ? " on-ok" : "");
        b.textContent = v.id === "internal" ? t("cx.t_main") : (v.label || t("cx.sd_card"));
        b.addEventListener("click", () => openAnalyzeDir(v.path, v.path));
        vp.appendChild(b);
      });
    }
    if ($("btn-an-up")) $("btn-an-up").disabled = (anPath === anVolRoot);

    const r = await apiGet(`/api/files/list?path=${encodeURIComponent(anPath)}&analyze=1`);
    if (seq !== anReqSeq || !alive) return;
    if (!r || !r.ok || !Array.isArray(r.items)) {
      if (listEl) listEl.innerHTML = `<div class="empty-note">${escHtml(r?.err || t("cx.err_list"))}</div>`;
      return;
    }
    const dirTot = Number(r.dir_total || 0);
    const maxSz = Math.max(1, Number(r.max_size || 1));
    setText("an-tot-pill", fmtBytes(dirTot));
    listEl.innerHTML = "";
    if (!r.items.length) {
      listEl.innerHTML = `<div class="empty-note">${escHtml(t("cx.empty"))}</div>`;
      return;
    }
    r.items.forEach((it) => {
      const barPct = Math.min(100, Math.max(2, Math.round(Number(it.size || 0) * 100 / maxSz)));
      const sharePct = dirTot > 0 ? Math.round(Number(it.size || 0) * 100 / dirTot) : 0;
      const rightTxt = dirTot > 0 ? `${sharePct}% • ${fmtBytes(it.size || 0)}` : fmtBytes(it.size || 0);
      const row = document.createElement("div");
      row.className = "cx-an-row";
      row.innerHTML = `<div class="cx-an-bar" style="width:${barPct}%"></div>
        <div class="row-left" style="flex:1;min-width:0">${fileThumbHtml(it, false)}
          <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(it.name)}</span></div>
          <div class="row-sub tnum">${escHtml(it.is_dir ? t("cx.items_cnt", { n: it.items || 0 }) : (fmtDateShort(it.mtime) || "--"))}</div></div>
        </div>
        <strong class="tnum" style="font-size:12px;flex-shrink:0">${rightTxt}</strong>`;
      row.addEventListener("click", () => {
        if (it.is_dir) openAnalyzeDir(it.path, anVolRoot);
        else openFileActionSheet(it, "analyze_dir");
      });
      listEl.appendChild(row);
    });
  }

  function stepAnalyzeUp() {
    if (anPath.startsWith(anVolRoot + "/")) {
      const idx = anPath.lastIndexOf("/");
      const parent = idx > anVolRoot.length ? anPath.slice(0, idx) : anVolRoot;
      openAnalyzeDir(parent, anVolRoot);
    }
  }

  function openStorAppModal(app) {
    if (!app) return;
    currentSaApp = app;
    const iconBox = $("sa-icon");
    if (iconBox) iconBox.innerHTML = renderAppAvatarHtml(app.pkg);
    setText("sa-name", nicePkgLabel(app.pkg));
    setText("sa-pkg", app.pkg);
    setText("sa-app-b", fmtBytes(app.app_bytes || 0));
    setText("sa-data-b", fmtBytes(app.data_bytes || 0));
    setText("sa-cache-b", fmtBytes(app.cache_bytes || 0));
    setText("sa-tot-b", fmtBytes(app.total_bytes || 0));
    $("btn-sa-data")?.classList.toggle("hidden", !app.ext_data_path);
    const frzBtn = $("btn-sa-freeze");
    if (frzBtn) {
      frzBtn.textContent = t(app.disabled ? "sa.unfreeze" : "sa.freeze");
      frzBtn.disabled = !app.user_app;
    }
    $("modal-stor-app")?.classList.remove("hidden");
  }

  function renderAnalyzeApps() {
    const listEl = $("an-apps-list");
    if (!listEl) return;
    const d = anAppsCache;
    if (!d || !d.ok || !Array.isArray(d.apps)) {
      listEl.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
      return;
    }
    const q = ($("an-apps-search")?.value || "").toLowerCase().trim();
    const filtered = d.apps.filter((a) => !q || nicePkgLabel(a.pkg).toLowerCase().includes(q) || a.pkg.toLowerCase().includes(q));
    setText("an-apps-sub", t("sa.apps_sub", { n: d.apps.length, tot: fmtBytes(d.total_bytes || 0), cache: fmtBytes(d.total_cache_bytes || 0) }));
    listEl.innerHTML = "";
    filtered.forEach((a) => {
      const row = document.createElement("div");
      row.className = "detail-row";
      row.style.cursor = "pointer";
      row.innerHTML = `<div class="row-left">${renderAppAvatarHtml(a.pkg)}
          <div class="row-txt">
            <div class="row-title"><span class="row-title-txt">${escHtml(nicePkgLabel(a.pkg))}</span>${a.disabled ? `<span class="badge-prot">${escHtml(t("guard.dis_tag"))}</span>` : ""}</div>
            <div class="row-sub tnum">${fmtBytes(a.app_bytes || 0)} + ${fmtBytes(a.data_bytes || 0)} • ${fmtBytes(a.cache_bytes || 0)}</div>
          </div>
        </div>
        <strong class="tnum" style="font-size:12px">${fmtBytes(a.total_bytes || 0)}</strong>`;
      row.addEventListener("click", () => openStorAppModal(a));
      listEl.appendChild(row);
    });
  }

  async function loadAnalyzeApps(force = false) {
    if (!HAS_NATIVE) { showToast(t("stor_v.companion_req")); return; }
    if (!force && anAppsCache) { renderAnalyzeApps(); return; }
    const seq = ++anReqSeq;
    const listEl = $("an-apps-list");
    if (listEl && !anAppsCache) listEl.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    const r = await apiGet("/api/storage/apps" + (force ? "?force=1" : ""));
    if (seq !== anReqSeq || !alive) return;
    if (r && r.ok) {
      anAppsCache = r;
      renderAnalyzeApps();
    } else if (!anAppsCache && listEl) {
      listEl.innerHTML = `<div class="empty-note">${escHtml(r?.err || t("err.load_failed"))}</div>`;
    } else {
      renderAnalyzeApps();
    }
  }

  async function loadAnalyzeLarge() {
    if (!HAS_NATIVE) { showToast(t("stor_v.companion_req")); return; }
    const seq = ++anReqSeq;
    const listEl = $("an-large-list");
    if (listEl) listEl.innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    const r = await apiGet("/api/files/list?cat=large");
    if (seq !== anReqSeq || !alive) return;
    if (!r || !r.ok || !Array.isArray(r.items)) {
      if (listEl) listEl.innerHTML = `<div class="empty-note">${escHtml(r?.err || t("err.load_failed"))}</div>`;
      return;
    }
    const tot = r.items.reduce((s, x) => s + Number(x.size || 0), 0);
    setText("an-large-sub", t("cx.large_sub", { n: r.items.length, sz: fmtBytes(tot) }));
    listEl.innerHTML = "";
    if (!r.items.length) {
      listEl.innerHTML = `<div class="empty-note">${escHtml(t("cx.empty"))}</div>`;
      return;
    }
    r.items.forEach((it) => {
      const row = document.createElement("div");
      row.className = "detail-row";
      row.style.cursor = "pointer";
      row.innerHTML = `<div class="row-left">${fileThumbHtml(it, false)}
          <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(it.name)}</span></div>
          <div class="row-sub">${escHtml(it.path)}</div></div>
        </div>
        <strong class="tnum" style="font-size:12px">${fmtBytes(it.size || 0)}</strong>`;
      row.addEventListener("click", () => openFileActionSheet(it, "analyze_large"));
      listEl.appendChild(row);
    });
  }

  function loadAnalyzeTab() {
    if (anSub === "storage") openAnalyzeDir(anPath || anVolRoot);
    else if (anSub === "apps") loadAnalyzeApps();
    else loadAnalyzeLarge();
  }

  function renderCleanTab() {
    const box = $("cln-engines-list");
    if (!box) return;
    const d = cleanScanCache;
    if (!d || !d.ok) {
      setText("cln-tot-val", "--");
      if ($("cln-tot-val")) $("cln-tot-val").className = "pill ok tnum";
      setText("cln-last-sub", t("cln.never"));
      box.innerHTML = `<div class="empty-note">${escHtml(t(clnScanErr ? "cln.err_scan" : "cln.scanning"))}</div>`;
      syncCleanUiLock();
      return;
    }
    const safeBytes = Number(d.safe_reclaim_bytes ?? ((d.cache?.bytes || 0) + (d.system?.bytes || 0)));
    setText("cln-tot-val", fmtBytes(safeBytes));
    if ($("cln-tot-val")) $("cln-tot-val").className = "pill tnum " + (safeBytes > 0 ? "warn" : "ok");
    setText("cln-last-sub", d.last_clean_ts > 0
      ? t("cln.last_run", { when: fmtDateShort(d.last_clean_ts), sz: fmtBytes((d.last_clean_kb || 0) * 1024) })
      : t("cln.never"));

    box.innerHTML = "";
    const addEngineCard = (id, title, hint, bytes, itemsHtml, selectedCount, onClean, customBtnText, emptyFooterHtml) => {
      const card = document.createElement("div");
      card.className = "cln-card";
      const open = !!clnOpen[id];
      const actHtml = selectedCount > 0
        ? `<button type="button" class="primary-btn cln-run-one" style="margin-top:10px">${escHtml(customBtnText || t("cln.clean_cat", { n: selectedCount }))}</button>`
        : (emptyFooterHtml || "");
      card.innerHTML = `<div class="cln-card-head">
          <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(title)}</span></div>
          <div class="card-sub">${escHtml(hint)}</div></div>
          <span class="pill ${bytes > 0 ? "warn" : "ok"} tnum">${fmtBytes(bytes)}</span>
        </div>
        <div class="cln-card-body${open ? "" : " hidden"}">${itemsHtml}${actHtml}</div>`;
      card.querySelector(".cln-card-head")?.addEventListener("click", () => {
        clnOpen[id] = !clnOpen[id];
        card.querySelector(".cln-card-body")?.classList.toggle("hidden", !clnOpen[id]);
      });
      if (onClean) card.querySelector(".cln-run-one")?.addEventListener("click", onClean);
      return card;
    };

    // 1. AppCleaner
    const cacheItems = d.cache?.items || [];
    const cacheSel = cacheItems.filter((x) => !clnDeselected.cache.has(x.pkg));
    const cacheBody = cacheItems.length
      ? cacheItems.map((x) => `<div class="detail-row">
          <div class="row-left">${renderAppAvatarHtml(x.pkg)}
            <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(nicePkgLabel(x.pkg))}</span></div><div class="row-sub tnum">${fmtBytes(x.cache_bytes || 0)}</div></div>
          </div>
          <input type="checkbox" class="cln-chk" data-ceng="cache" data-ckey="${escHtml(x.pkg)}"${!clnDeselected.cache.has(x.pkg) ? " checked" : ""}>
        </div>`).join("")
      : `<div class="empty-note">${escHtml(t("cln.nothing"))}</div>`;
    box.appendChild(addEngineCard("cache", t("cln.eng_cache"), t("cln.eng_cache_h"), d.cache?.bytes || 0, `<div class="detail-list">${cacheBody}</div>`, cacheSel.length, () => runCleanAction("cache", { pkgs: cacheSel.map((x) => x.pkg) })));

    // 2. CorpseFinder
    const corpseItems = d.corpses?.items || [];
    const corpseSel = corpseItems.filter((x) => !clnDeselected.corpses.has(x.path));
    const corpseBody = corpseItems.length
      ? corpseItems.map((x) => `<div class="detail-row">
          <div class="row-txt" style="flex:1;min-width:0"><div class="row-title"><span class="row-title-txt">${escHtml(x.name)}</span></div><div class="row-sub">${escHtml(x.path)} • ${fmtBytes(x.size || 0)}</div></div>
          <input type="checkbox" class="cln-chk" data-ceng="corpses" data-ckey="${escHtml(x.path)}"${!clnDeselected.corpses.has(x.path) ? " checked" : ""}>
        </div>`).join("")
      : `<div class="empty-note">${escHtml(t("cln.nothing"))}</div>`;
    box.appendChild(addEngineCard("corpses", t("cln.eng_corpse"), t("cln.eng_corpse_h"), d.corpses?.bytes || 0, `<div class="detail-list">${corpseBody}</div>`, corpseSel.length, () => runCleanAction("corpses", { paths: corpseSel.map((x) => x.path) })));

    // 3. SystemCleaner
    const sysG = d.system?.groups || {};
    const sysPairs = [
      ["empty_dirs", t("cln.sys_empty")],
      ["temp_logs", t("cln.sys_temp")],
      ["thumbnails", t("cln.sys_thumb")],
      ["crash_dumps", t("cln.sys_crash")],
    ];
    const sysFlat = [];
    const sysBody = sysPairs.map(([gk, glbl]) => {
      const arr = sysG[gk] || [];
      arr.forEach((it) => sysFlat.push(it));
      if (!arr.length) return "";
      return `<div class="wl-group-lbl">${escHtml(glbl)} (${arr.length})</div>` + arr.map((it) => `<div class="detail-row">
        <div class="row-txt" style="flex:1;min-width:0"><div class="row-title"><span class="row-title-txt">${escHtml(it.name)}</span></div><div class="row-sub">${escHtml(it.path)} • ${fmtBytes(it.size || 0)}</div></div>
        <input type="checkbox" class="cln-chk" data-ceng="system" data-ckey="${escHtml(it.path)}"${!clnDeselected.system.has(it.path) ? " checked" : ""}>
      </div>`).join("");
    }).join("") || `<div class="empty-note">${escHtml(t("cln.nothing"))}</div>`;
    const sysSel = sysFlat.filter((x) => !clnDeselected.system.has(x.path));
    box.appendChild(addEngineCard("system", t("cln.eng_sys"), t("cln.eng_sys_h"), d.system?.bytes || 0, `<div class="detail-list">${sysBody}</div>`, sysSel.length, () => runCleanAction("system", { paths: sysSel.map((x) => x.path) })));

    // 4. Deduplicator
    const dupGroups = d.duplicates?.groups || [];
    const dupDl = d.dup_downloads?.items || [];
    const seenDupPaths = new Set();
    const dupPaths = [];
    const dupSizeMap = new Map();
    let dupTotalBytes = 0;
    let dupBody = "";
    dupGroups.forEach((g) => {
      const grpCopies = (g.copies || []).filter((cp) => {
        if (!cp || !cp.path || seenDupPaths.has(cp.path)) return false;
        seenDupPaths.add(cp.path);
        return true;
      });
      if (!grpCopies.length) return;
      const keepM = g.keep?.mtime ? ` • ${fmtDateShort(g.keep.mtime)}` : "";
      dupBody += `<div class="cln-dup-grp"><div class="cln-dup-keep-box">
        <div class="row-title"><span class="cln-dup-tag keep">${escHtml(t("cln.dup_keep_badge"))}</span><span class="row-title-txt">${escHtml(g.keep?.name || "--")}</span></div>
        <div class="cln-dup-meta tnum">${escHtml(fmtBytes(g.size || 0) + keepM)}</div>
        <div class="cln-dup-path">${escHtml(g.keep?.path || "")}</div>
      </div>`;
      grpCopies.forEach((cp) => {
        const cSz = Number(cp.size || g.size || 0);
        const cM = cp.mtime ? ` • ${fmtDateShort(cp.mtime)}` : "";
        dupPaths.push(cp.path);
        dupSizeMap.set(cp.path, cSz);
        dupTotalBytes += cSz;
        dupBody += `<div class="detail-row" style="margin-top:6px"><div class="row-txt" style="flex:1;min-width:0">
          <div class="row-title"><span class="cln-dup-tag copy">${escHtml(t("cln.dup_copy_badge"))}</span><span class="row-title-txt">${escHtml(cp.name)}</span></div>
          <div class="cln-dup-meta tnum">${escHtml(fmtBytes(cSz) + cM)}</div>
          <div class="cln-dup-path">${escHtml(cp.path)}</div>
        </div>
        <input type="checkbox" class="cln-chk" data-ceng="dup" data-ckey="${escHtml(cp.path)}"${clnDupSelected.has(cp.path) ? " checked" : ""}></div>`;
      });
      dupBody += `</div>`;
    });
    const dupDlFiltered = dupDl.filter((x) => {
      if (!x || !x.path || seenDupPaths.has(x.path)) return false;
      seenDupPaths.add(x.path);
      return true;
    });
    if (dupDlFiltered.length) {
      dupBody += `<div class="wl-group-lbl">${escHtml(t("cln.dup_dl_lbl"))}</div>` + dupDlFiltered.map((x) => {
        const xSz = Number(x.size || 0);
        const xM = x.mtime ? ` • ${fmtDateShort(x.mtime)}` : "";
        dupPaths.push(x.path);
        dupSizeMap.set(x.path, xSz);
        dupTotalBytes += xSz;
        return `<div class="detail-row"><div class="row-txt" style="flex:1;min-width:0">
          <div class="row-title"><span class="cln-dup-tag copy">${escHtml(t("cln.dup_copy_badge"))}</span><span class="row-title-txt">${escHtml(x.name)}</span></div>
          <div class="cln-dup-meta tnum">${escHtml(fmtBytes(xSz) + xM)}</div>
          <div class="cln-dup-path">${escHtml(x.path)}</div>
        </div>
        <input type="checkbox" class="cln-chk" data-ceng="dup" data-ckey="${escHtml(x.path)}"${clnDupSelected.has(x.path) ? " checked" : ""}></div>`;
      }).join("");
    }
    if (!dupBody) dupBody = `<div class="empty-note">${escHtml(t("cln.nothing"))}</div>`;
    const dupSel = dupPaths.filter((p) => clnDupSelected.has(p));
    const dupSelBytes = dupSel.reduce((s, p) => s + Number(dupSizeMap.get(p) || 0), 0);
    const dupDisplayBytes = dupTotalBytes > 0 ? dupTotalBytes : Number(d.duplicates?.bytes || 0);
    const dupBtnLbl = dupSel.length > 0 ? t("cln.clean_cat_sz", { n: dupSel.length, sz: fmtBytes(dupSelBytes) }) : "";
    const dupHintHtml = (dupPaths.length > 0 && dupSel.length === 0) ? `<div class="cln-dup-hint">${escHtml(t("cln.dup_pick_hint"))}</div>` : "";
    box.appendChild(addEngineCard("dup", t("cln.eng_dup"), t("cln.eng_dup_h"), dupDisplayBytes, dupBody, dupSel.length, () => runCleanAction("duplicates", { paths: dupSel }), dupBtnLbl, dupHintHtml));

    // 5. Unused Apps (>= 30d)
    const unusedItems = d.unused?.items || [];
    const unusedBody = unusedItems.length
      ? unusedItems.map((u) => {
          const cachedApp = (anAppsCache?.apps || []).find((x) => x.pkg === u.pkg);
          const uBytes = Number(u.total_bytes || cachedApp?.total_bytes || 0);
          return `<div class="detail-row unused-app-row" data-upkg="${escHtml(u.pkg)}" data-ubytes="${uBytes}" style="cursor:pointer">
            <div class="row-left">${renderAppAvatarHtml(u.pkg)}
              <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(nicePkgLabel(u.pkg))}</span></div><div class="row-sub tnum">${escHtml(t("cln.unused_days", { d: u.unused_days, sz: fmtBytes(uBytes) }))}</div></div>
            </div>
            <svg class="tile-chev-ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="9 18 15 12 9 6"/></svg>
          </div>`;
        }).join("")
      : `<div class="empty-note">${escHtml(t("cln.nothing"))}</div>`;
    box.appendChild(addEngineCard("unused", t("cln.eng_unused"), t("cln.eng_unused_h"), d.unused?.bytes || 0, `<div class="detail-list">${unusedBody}</div>`, 0, null));

    box.querySelectorAll(".cln-chk").forEach((ch) => {
      ch.addEventListener("change", () => {
        const eng = ch.getAttribute("data-ceng");
        const key = ch.getAttribute("data-ckey");
        if (!key) return;
        if (eng === "dup") {
          if (ch.checked) clnDupSelected.add(key);
          else clnDupSelected.delete(key);
        } else if (clnDeselected[eng]) {
          if (ch.checked) clnDeselected[eng].delete(key);
          else clnDeselected[eng].add(key);
        } else {
          return;
        }
        renderCleanTab();
      });
    });
    box.querySelectorAll(".unused-app-row").forEach((row) => {
      row.addEventListener("click", () => {
        const pkg = row.getAttribute("data-upkg");
        const uBytes = Number(row.getAttribute("data-ubytes") || 0);
        const match = (anAppsCache?.apps || []).find((x) => x.pkg === pkg) || { pkg, app_bytes: 0, data_bytes: 0, cache_bytes: 0, total_bytes: uBytes, user_app: true, disabled: false, ext_data_path: "" };
        openStorAppModal(match);
      });
    });
    syncCleanUiLock();
  }

  function syncCleanUiLock() {
    const safeBtn = $("btn-cln-safe");
    const scanBtn = $("btn-cln-scan");
    const d = cleanScanCache;
    const safeBytes = (d && d.ok) ? Number(d.safe_reclaim_bytes ?? ((d.cache?.bytes || 0) + (d.system?.bytes || 0))) : 0;
    if (safeBtn) {
      safeBtn.disabled = !!cleanInFlight;
      if (cleanInFlight) safeBtn.textContent = t("cln.cleaning_btn");
      else if (safeBytes > 0) safeBtn.textContent = t("cln.safe_btn_sz", { sz: fmtBytes(safeBytes) });
      else safeBtn.textContent = t("cln.clean_safe");
    }
    if (scanBtn) scanBtn.disabled = !!cleanInFlight;
    $("cln-engines-list")?.querySelectorAll(".cln-run-one").forEach((b) => {
      b.disabled = !!cleanInFlight;
    });
  }

  async function loadCleanTab(force = false) {
    if (!HAS_NATIVE) { showToast(t("stor_v.companion_req")); return; }
    if (!force && cleanScanCache) { renderCleanTab(); return; }
    const seq = ++cleanScanSeq;
    cleanScanCache = null;
    clnScanErr = false;
    renderCleanTab();
    const r = await apiGet("/api/clean/scan" + (force ? "?force=1" : ""));
    if (seq !== cleanScanSeq || !alive) return;
    if (r && r.ok) {
      cleanScanCache = r;
      Object.values(clnDeselected).forEach((s) => s.clear());
      clnDupSelected.clear();
    } else {
      clnScanErr = true;
    }
    renderCleanTab();
  }

  async function runCleanAction(action, payload) {
    if (cleanInFlight) return;
    if (action !== "all_safe") {
      const list = Array.isArray(payload?.pkgs) ? payload.pkgs : (Array.isArray(payload?.paths) ? payload.paths : null);
      if (list && list.length === 0) return;
    }
    cleanInFlight = true;
    syncCleanUiLock();
    showToast(t("cln.cleaning"));
    try {
      const r = await apiPost("/api/clean/run", Object.assign({ action }, payload || {}));
      if (r && (r.ok || r.partial || (r.freed_bytes || 0) > 0 || (r.deleted || 0) > 0)) {
        if (Number(r.failed || 0) > 0) {
          showToast(t("cln.partial_done", { sz: fmtBytes(r.freed_bytes || 0), f: r.failed }));
        } else {
          showToast(t("cln.done", { sz: fmtBytes(r.freed_bytes || 0) }));
        }
        await loadCleanTab(true);
        const sb = await apiGet("/api/storage/breakdown?force=1");
        if (sb && sb.ok) renderStorageBreakdown(sb);
      } else {
        showToast(r?.err === "clean_in_progress" ? t("cln.cleaning_btn") : (r?.err || t("err.clean_failed")));
      }
    } finally {
      cleanInFlight = false;
      syncCleanUiLock();
    }
  }

  /* ---- System > Guard (Adblock, Per-App Firewall, App Control) ---- */
  function isValidDnsHost(h) {
    const s = String(h || "").trim().toLowerCase();
    return s.length > 0 && s.length <= 253 && ADB_FQDN_RE.test(s) && ADB_TLD_ALPHA_RE.test(s);
  }

  function renderAdblockCard() {
    const d = guardAdbCache || {};
    const cfg = (lastStateData && lastStateData.config) || {};
    const hasCache = !!guardAdbCache;
    if (!hasCache && !lastStateData) return;

    const enabled = hasCache ? !!d.enabled : (Number(cfg.adblock_enabled) === 1);
    const mode = (d.mode === "dns" || d.mode === "hosts")
      ? d.mode
      : ((cfg.adblock_mode === "dns" || cfg.adblock_mode === "hosts") ? cfg.adblock_mode : "dns");
    const dnsHost = String(d.dns_host || cfg.adblock_dns_host || "dns.adguard-dns.com").trim().toLowerCase();
    const isPreset = ADB_DNS_PRESETS.has(dnsHost);

    if ($("chk-adblock")) $("chk-adblock").checked = enabled;
    setActiveSeg("adb-mode-seg", "data-adbmode", mode);
    $("adb-dns-pane")?.classList.toggle("hidden", mode !== "dns");
    $("adb-hosts-pane")?.classList.toggle("hidden", mode === "dns");

    const showCustom = !isPreset || adbCustomOpen;
    setActiveSeg("adb-dns-preset-seg", "data-dnshost", showCustom ? "custom" : dnsHost);
    $("adb-dns-custom-row")?.classList.toggle("hidden", !showCustom);
    const dnsInp = $("inp-adb-dns");
    if (dnsInp && document.activeElement !== dnsInp) {
      if (!showCustom) {
        dnsInp.value = "";
      } else if (!isPreset && !adbCustomOpen) {
        dnsInp.value = dnsHost;
      } else if (!dnsInp.value.trim()) {
        dnsInp.value = dnsHost;
      }
    }
    setText("adb-dns-info", t("guard.adb_dns_info", { host: dnsHost }));

    const pill = $("adb-status-pill");
    if (pill) {
      let pillTxt = t("guard.off");
      let pillCls = "pill accent";
      if (d.backend === "private_dns" || (mode === "dns" && d.mounted)) {
        pillTxt = t("guard.adb_dns_active");
        pillCls = "pill ok";
      } else if (d.mounted) {
        pillTxt = t("guard.adb_mounted");
        pillCls = "pill ok";
      } else if (enabled) {
        pillTxt = t("guard.on");
        pillCls = "pill accent";
      }
      pill.textContent = pillTxt;
      pill.className = pillCls;
    }

    if (hasCache) {
      setText("adb-domains", t("guard.adb_domains", { n: Number(d.domains || 0).toLocaleString() }));
      setText("adb-updated", d.updated_ts > 0 ? t("guard.adb_upd_ts", { when: fmtDateShort(d.updated_ts) }) : t("guard.adb_upd_never"));
      const chips = $("adb-wl-chips");
      if (chips) {
        const wl = Array.isArray(d.whitelist) ? d.whitelist : [];
        chips.innerHTML = wl.length
          ? wl.map((dom) => `<span class="guard-chip">${escHtml(dom)}<button type="button" data-wldel="${escHtml(dom)}" aria-label="Remove">&times;</button></span>`).join("")
          : `<span class="card-sub">${escHtml(t("guard.wl_empty"))}</span>`;
        chips.querySelectorAll("button[data-wldel]").forEach((b) => {
          b.addEventListener("click", async () => {
            if (b.disabled) return;
            const dom = b.getAttribute("data-wldel");
            b.disabled = true;
            try {
              const r = await ctl("adblock_whitelist", "del", dom);
              if (r && r.ok) await loadAdblockState(true);
              else showToast(r?.err || t("toast.save_failed"));
            } finally {
              b.disabled = false;
            }
          });
        });
      }
    }
  }

  function syncGuardCollapseButtons() {
    if ($("fw-list-wrap")) $("fw-list-wrap").classList.toggle("collapsed", fwListCollapsed);
    if ($("btn-fw-toggle-list")) $("btn-fw-toggle-list").textContent = t(fwListCollapsed ? "common.show_list" : "common.hide_list");
    if ($("ac-list-wrap")) $("ac-list-wrap").classList.toggle("collapsed", acListCollapsed);
    if ($("btn-ac-toggle-list")) $("btn-ac-toggle-list").textContent = t(acListCollapsed ? "common.show_list" : "common.hide_list");
  }

  function renderFirewallList() {
    const d = guardFwCache;
    const listEl = $("fw-apps-list");
    if (!d || !listEl) return;
    if ($("chk-firewall")) $("chk-firewall").checked = !!d.enabled;
    const pill = $("fw-status-pill");
    if (pill) {
      pill.textContent = d.active ? t("guard.fw_active", { n: d.rules_count || 0 }) : t(d.enabled ? "guard.on" : "guard.off");
      pill.className = "pill " + (d.active ? "ok" : "accent");
    }
    const q = ($("fw-search")?.value || "").toLowerCase().trim();
    const apps = (d.apps || []).filter((a) => {
      if (guardFwFilter === "blocked" && !a.wifi_blocked && !a.cell_blocked) return false;
      if (q && !nicePkgLabel(a.pkg).toLowerCase().includes(q) && !a.pkg.toLowerCase().includes(q)) return false;
      return true;
    });
    setText("fw-list-cnt", `${apps.length} apps`);
    listEl.innerHTML = "";
    if (!apps.length) {
      const emptyKey = (!q && guardFwFilter === "blocked") ? "guard.no_blocked" : "cx.empty";
      listEl.innerHTML = `<div class="empty-note">${escHtml(t(emptyKey))}</div>`;
      return;
    }
    apps.forEach((a) => {
      const row = document.createElement("div");
      row.className = "detail-row";
      row.innerHTML = `<div class="row-left">${renderAppAvatarHtml(a.pkg)}
          <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(nicePkgLabel(a.pkg))}</span></div><div class="row-sub tnum">${escHtml(a.pkg)}</div></div>
        </div>
        <div class="fw-pills">
          <button type="button" class="fw-pill${a.wifi_blocked ? " blk" : ""}" data-fwif="wifi">${escHtml(t("guard.wifi"))}</button>
          <button type="button" class="fw-pill${a.cell_blocked ? " blk" : ""}" data-fwif="cell">${escHtml(t("guard.cell"))}</button>
        </div>`;
      row.querySelectorAll(".fw-pill").forEach((btn) => {
        btn.addEventListener("click", async () => {
          if (btn.disabled) return;
          const iface = btn.getAttribute("data-fwif");
          const curBlk = (iface === "wifi") ? !!a.wifi_blocked : !!a.cell_blocked;
          const nextBlk = !curBlk;
          if (iface === "wifi") a.wifi_blocked = nextBlk;
          else a.cell_blocked = nextBlk;
          btn.classList.toggle("blk", nextBlk);
          btn.disabled = true;
          try {
            const r = await ctl("firewall_toggle", a.pkg, iface, nextBlk ? 1 : 0);
            if (!r || !r.ok) {
              if (iface === "wifi") a.wifi_blocked = curBlk;
              else a.cell_blocked = curBlk;
              btn.classList.toggle("blk", curBlk);
              showToast(r?.err || t("err.fw_error"));
            } else {
              loadFirewallState(true);
            }
          } finally {
            btn.disabled = false;
          }
        });
      });
      listEl.appendChild(row);
    });
  }

  function renderAppCtrlList() {
    const d = guardAcCache;
    const listEl = $("ac-apps-list");
    if (!d || !listEl) return;
    const q = ($("ac-search")?.value || "").toLowerCase().trim();
    const apps = (d.apps || []).filter((a) => {
      if (guardAcFilter === "user" && !a.user_app) return false;
      if (guardAcFilter === "system" && a.user_app) return false;
      if (guardAcFilter === "disabled" && !a.disabled) return false;
      if (q && !nicePkgLabel(a.pkg).toLowerCase().includes(q) && !a.pkg.toLowerCase().includes(q)) return false;
      return true;
    });
    setText("ac-list-cnt", `${apps.length} apps`);
    listEl.innerHTML = "";
    if (!apps.length) {
      const emptyKey = (!q && guardAcFilter === "disabled") ? "guard.no_disabled" : "cx.empty";
      listEl.innerHTML = `<div class="empty-note">${escHtml(t(emptyKey))}</div>`;
      return;
    }
    apps.slice(0, 180).forEach((a) => {
      const badges = [];
      if (a.protected) badges.push(`<span class="badge-prot">SYS</span>`);
      if (a.disabled) badges.push(`<span class="pill danger">${escHtml(t("guard.dis_tag"))}</span>`);
      else if (a.autostart_blocked) badges.push(`<span class="pill warn">${escHtml(t("guard.boot_blk_tag"))}</span>`);
      else if (a.has_boot) badges.push(`<span class="pill accent">${escHtml(t("guard.boot_tag"))}</span>`);
      const row = document.createElement("div");
      row.className = "detail-row";
      row.style.cursor = "pointer";
      row.innerHTML = `<div class="row-left">${renderAppAvatarHtml(a.pkg)}
          <div class="row-txt"><div class="row-title"><span class="row-title-txt">${escHtml(nicePkgLabel(a.pkg))}</span>${badges.join("")}</div>
          <div class="row-sub">${escHtml(a.pkg)}</div></div>
        </div>
        <svg class="tile-chev-ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="9 18 15 12 9 6"/></svg>`;
      row.addEventListener("click", () => openGuardAppModal(a.pkg));
      listEl.appendChild(row);
    });
  }

  async function openGuardAppModal(pkg) {
    const seq = ++mgReqSeq;
    currentMgDetail = null;
    setText("mg-name", nicePkgLabel(pkg));
    setText("mg-pkg", pkg);
    if ($("mg-icon")) $("mg-icon").innerHTML = renderAppAvatarHtml(pkg);
    $("mg-prot-note")?.classList.add("hidden");
    ["chk-mg-boot", "chk-mg-bg", "chk-mg-clip", "chk-mg-loc", "chk-mg-wake"].forEach((id) => {
      if ($(id)) { $(id).checked = false; $(id).disabled = true; }
    });
    if ($("btn-mg-debloat")) $("btn-mg-debloat").disabled = true;
    $("modal-guard-app")?.classList.remove("hidden");
    const d = await apiGet(`/api/appctrl/detail?pkg=${encodeURIComponent(pkg)}`);
    if (seq !== mgReqSeq) return;
    if (!d || !d.ok) { showToast(d?.err || t("err.load_failed")); return; }
    currentMgDetail = d;
    $("mg-prot-note")?.classList.toggle("hidden", !d.protected);
    if ($("chk-mg-boot")) {
      $("chk-mg-boot").checked = !!d.autostart_blocked;
      $("chk-mg-boot").disabled = !!d.protected || !d.has_boot;
    }
    ["chk-mg-bg", "chk-mg-clip", "chk-mg-loc", "chk-mg-wake"].forEach((id) => {
      if ($(id)) $(id).disabled = !!d.protected;
    });
    if ($("chk-mg-bg")) $("chk-mg-bg").checked = !!d.run_bg;
    if ($("chk-mg-clip")) $("chk-mg-clip").checked = !!d.clipboard;
    if ($("chk-mg-loc")) $("chk-mg-loc").checked = !!d.location;
    if ($("chk-mg-wake")) $("chk-mg-wake").checked = !!d.wakelock;
    const db = $("btn-mg-debloat");
    if (db) {
      db.textContent = t(d.disabled ? "guard.enable_pkg" : "guard.disable_pkg");
      db.disabled = !!d.protected && !d.disabled;
    }
  }

  async function loadAdblockState(force = false) {
    const r = await apiGet("/api/adblock/state" + (force ? "?force=1" : ""));
    if (r && r.ok) { guardAdbCache = r; renderAdblockCard(); }
    else if (!guardAdbCache) setText("adb-domains", t("err.load_failed"));
  }

  async function loadFirewallState(force = false) {
    const r = await apiGet("/api/firewall/state" + (force ? "?force=1" : ""));
    if (r && r.ok) { guardFwCache = r; renderFirewallList(); }
    else if (!guardFwCache && $("fw-apps-list")) {
      $("fw-apps-list").innerHTML = `<div class="empty-note">${escHtml(t("err.load_failed"))}</div>`;
    }
  }

  async function loadAppCtrlState(force = false) {
    const r = await apiGet("/api/appctrl/state" + (force ? "?force=1" : ""));
    if (r && r.ok) { guardAcCache = r; renderAppCtrlList(); }
    else if (!guardAcCache && $("ac-apps-list")) {
      $("ac-apps-list").innerHTML = `<div class="empty-note">${escHtml(t("err.load_failed"))}</div>`;
    }
  }

  async function loadGuardSection(force = false) {
    if (!guardFwCache && $("fw-apps-list")) $("fw-apps-list").innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    if (!guardAcCache && $("ac-apps-list")) $("ac-apps-list").innerHTML = `<div class="empty-note">${escHtml(t("common.loading"))}</div>`;
    await Promise.all([loadAdblockState(force), loadFirewallState(force), loadAppCtrlState(force)]);
  }

  async function refreshCxCurrent() {
    if (storMode === "analyze") {
      if (anSub === "apps") await loadAnalyzeApps(true);
      else loadAnalyzeTab();
    } else if (storMode === "clean") {
      await loadCleanTab(true);
    } else {
      if (cxPath === "cat" && cxCategory) await openCxCategory(cxCategory);
      else if (cxPath !== "home") await openCxPath(cxPath);
    }
    const sb = await apiGet("/api/storage/breakdown?force=1");
    if (sb && sb.ok) {
      renderStorageBreakdown(sb);
      if (storMode === "browse" && cxPath === "home") renderCxExplorer();
    }
  }

  async function loadStorageOverlay() {
    renderCxExplorer();
    const d = await apiGet("/api/storage/breakdown");
    if (d && d.ok) renderStorageBreakdown(d);
    if (storMode === "browse" && cxPath === "home") renderCxExplorer();
  }

  /* ---- Event Bindings ---- */
  function bindSeg(id, attr, cb) {
    const wrap = $(id);
    if (!wrap) return;
    wrap.querySelectorAll("button").forEach((btn) => {
      btn.addEventListener("click", () => {
        wrap.querySelectorAll("button").forEach((b) => b.classList.toggle("active", b === btn));
        cb(btn.getAttribute(attr), btn);
      });
    });
  }

  function debounce(fn, ms = 90) {
    let tid = null;
    return function (...args) {
      clearTimeout(tid);
      tid = setTimeout(() => fn.apply(this, args), ms);
    };
  }

  async function copyTextCompat(txt) {
    if (HAS_NATIVE && typeof window.FlowNative.copyText === "function") {
      try { if (window.FlowNative.copyText(txt)) return true; } catch (e) {}
    }
    if (navigator.clipboard && navigator.clipboard.writeText) {
      try { await navigator.clipboard.writeText(txt); return true; } catch (e) {}
    }
    return false;
  }

  /* ---- Non-Intrusive In-App Update Notification (UI-Only, 12h Cache, Silent Offline) ---- */
  function openExternalUrlCompat(url) {
    if (typeof url !== "string" || !url.startsWith("https://")) return;
    if (HAS_NATIVE && typeof window.FlowNative.openUrl === "function") {
      try { window.FlowNative.openUrl(url); return; } catch (e) {}
    }
    try { window.open(url, "_blank", "noopener,noreferrer"); } catch (e) {}
  }

  function isAutoUpdateEnabled() {
    try { return localStorage.getItem(UPDATE_AUTO_KEY) !== "0"; } catch (e) { return true; }
  }

  function setAutoUpdateEnabled(on) {
    try { localStorage.setItem(UPDATE_AUTO_KEY, on ? "1" : "0"); } catch (e) {}
  }

  function getDismissedUpdateVc() {
    try { return localStorage.getItem(UPDATE_DISMISS_KEY) || ""; } catch (e) { return ""; }
  }

  function setDismissedUpdateVc(vc) {
    try { localStorage.setItem(UPDATE_DISMISS_KEY, String(vc || "")); } catch (e) {}
  }

  function validateUpdatePayload(raw) {
    if (!raw || typeof raw !== "object") return null;
    const rawVer = String(raw.version || "").trim();
    if (!/^v?\d+\.\d+\.\d+(?:[.-][A-Za-z0-9._-]+)?$/.test(rawVer)) return null;
    const version = rawVer.startsWith("v") ? rawVer : ("v" + rawVer);
    const versionCode = Number(raw.versionCode);
    if (!Number.isInteger(versionCode) || versionCode <= 0) return null;
    const zipUrl = String(raw.zipUrl || "").trim();
    if (!zipUrl.startsWith("https://github.com/bagaasadit/Flow-Engine/") || /[\s"'<>\\]/.test(zipUrl) || zipUrl.includes("..")) return null;
    const rawCl = String(raw.changelog || "").trim();
    const clSafe = !/[\s"'<>\\]/.test(rawCl) && !rawCl.includes("..");
    const changelog = (clSafe && rawCl.startsWith("https://raw.githubusercontent.com/bagaasadit/Flow-Engine/"))
      ? rawCl : UPDATE_CHANGELOG_FALLBACK_URL;
    return { version, versionCode, zipUrl, changelog };
  }

  function readUpdateCache() {
    try {
      const raw = JSON.parse(localStorage.getItem(UPDATE_CACHE_KEY) || "null");
      if (!raw || !Number.isFinite(raw.checkedAt)) return null;
      const age = Date.now() - raw.checkedAt;
      if (age < 0 || age >= UPDATE_CACHE_TTL_MS) return null;
      return validateUpdatePayload(raw);
    } catch (e) {
      return null;
    }
  }

  function writeUpdateCache(info) {
    try {
      localStorage.setItem(UPDATE_CACHE_KEY, JSON.stringify({ ...info, checkedAt: Date.now() }));
    } catch (e) {}
  }

  function isRemoteUpdateNewer(info) {
    return !!(info && Number(info.versionCode) > APP_VERSION_CODE);
  }

  async function fetchTextWithTimeout(url, timeoutMs) {
    if (typeof fetch !== "function") throw new Error("no_fetch");
    const hasAbort = typeof AbortController !== "undefined";
    const ctrl = hasAbort ? new AbortController() : null;
    let timer = null;
    try {
      const textPromise = fetch(url, {
        method: "GET",
        cache: "no-store",
        signal: ctrl ? ctrl.signal : undefined,
      }).then((resp) => {
        if (!resp || !resp.ok) throw new Error("http_" + (resp ? resp.status : 0));
        return resp.text();
      });
      textPromise.catch(() => {});
      const timeoutPromise = new Promise((_, reject) => {
        timer = setTimeout(() => {
          if (ctrl) { try { ctrl.abort(); } catch (e) {} }
          reject(new Error("timeout"));
        }, timeoutMs);
      });
      timeoutPromise.catch(() => {});
      return await Promise.race([textPromise, timeoutPromise]);
    } finally {
      clearTimeout(timer);
    }
  }

  function renderUpdateBanner() {
    const el = $("update-banner");
    if (!el) return;
    const show = isRemoteUpdateNewer(latestUpdateInfo) &&
      String(getDismissedUpdateVc()) !== String(latestUpdateInfo.versionCode);
    el.classList.toggle("hidden", !show);
    if (show) {
      setText("upd-banner-ver", latestUpdateInfo.version);
    }
  }

  function renderUpdateSettingsStatus() {
    const box = $("upd-check-status");
    if (!box) return;
    const curVer = lastStateData?.version || APP_VERSION_STR;
    if (!lastUpdateCheckMode) {
      box.className = "result-banner hidden";
      box.innerHTML = "";
      return;
    }
    if (lastUpdateCheckMode === "avail" && latestUpdateInfo) {
      box.className = "result-banner ok";
      box.innerHTML =
        t("upd.status_avail", { ver: escHtml(latestUpdateInfo.version), cur: escHtml(curVer) }) +
        `<div class="upd-status-acts">` +
          `<button type="button" class="chip-btn" id="btn-upd-st-cl">${escHtml(t("upd.btn_changelog"))}</button>` +
          `<button type="button" class="chip-btn on-ok" id="btn-upd-st-go">${escHtml(t("upd.btn_update"))}</button>` +
        `</div>`;
      $("btn-upd-st-cl")?.addEventListener("click", () => openUpdateChangelogModal());
      $("btn-upd-st-go")?.addEventListener("click", () => openUpdateActionModal());
    } else if (lastUpdateCheckMode === "latest") {
      box.className = "result-banner ok";
      box.innerHTML = t("upd.status_latest", { cur: escHtml(curVer) });
    } else {
      box.className = "result-banner warn";
      box.textContent = t("upd.status_offline");
    }
  }

  function formatChangelogInline(text) {
    let s = escHtml(text);
    s = s.replace(/`([^`]+)`/g, "<code>$1</code>");
    s = s.replace(/\*\*((?:(?!\*\*).)+)\*\*/g, "<strong>$1</strong>");
    return s;
  }

  function parseChangelogSection(md, targetVer) {
    const lines = String(md || "").replace(/\r\n?/g, "\n").split("\n");
    const want = String(targetVer || "").trim().toLowerCase();
    const wantBare = want.replace(/^v/, "");
    let startIdx = -1;
    let firstHeadingIdx = -1;
    for (let i = 0; i < lines.length; i++) {
      const m = /^##\s+(.+)$/.exec(lines[i].trim());
      if (!m) continue;
      if (firstHeadingIdx < 0) firstHeadingIdx = i;
      const head = m[1].trim().toLowerCase().replace(/^\[([^\]]+)\]/, "$1");
      if (head === want || head.startsWith(want + " ") || head === wantBare || head.startsWith(wantBare + " ")) {
        startIdx = i;
        break;
      }
    }
    if (startIdx < 0) startIdx = firstHeadingIdx;
    if (startIdx < 0) return "";
    const bullets = [];
    for (let i = startIdx + 1; i < lines.length && bullets.length < 40; i++) {
      const ln = lines[i];
      if (/^##\s+/.test(ln.trim())) break;
      const bm = /^(\s*)[-*]\s+(.+)$/.exec(ln);
      if (bm && bm[2].trim()) {
        const subCls = bm[1].length >= 2 ? ' class="upd-sub-li"' : "";
        bullets.push(`<li${subCls}>${formatChangelogInline(bm[2].trim())}</li>`);
      }
    }
    return bullets.length ? `<ul>${bullets.join("")}</ul>` : "";
  }

  async function openUpdateChangelogModal() {
    if (!latestUpdateInfo) return;
    const info = latestUpdateInfo;
    const seq = ++updateClSeq;
    setText("upd-cl-title", t("upd.changelog_ver", { ver: info.version }));
    const body = $("upd-cl-body");
    $("update-changelog-modal")?.classList.remove("hidden");
    if (!body) return;
    if (updateChangelogCache.has(info.versionCode)) {
      body.innerHTML = updateChangelogCache.get(info.versionCode);
      return;
    }
    body.textContent = t("upd.changelog_loading");
    try {
      const md = await fetchTextWithTimeout(info.changelog, UPDATE_FETCH_TIMEOUT_MS);
      if (seq !== updateClSeq || !alive) return;
      const html = parseChangelogSection(md, info.version);
      if (html) {
        updateChangelogCache.set(info.versionCode, html);
        body.innerHTML = html;
      } else {
        body.textContent = t("upd.changelog_err");
      }
    } catch (e) {
      if (seq !== updateClSeq || !alive) return;
      body.textContent = t("upd.changelog_err");
    }
  }

  function openUpdateActionModal() {
    if (!latestUpdateInfo) return;
    const info = latestUpdateInfo;
    setText("upd-act-cur", lastStateData?.version || APP_VERSION_STR);
    setText("upd-act-new", info.version);
    const dlBtn = $("btn-upd-download");
    if (dlBtn) dlBtn.setAttribute("href", info.zipUrl);
    const relBtn = $("btn-upd-release");
    if (relBtn) relBtn.setAttribute("href", `${UPDATE_RELEASES_URL}/tag/${encodeURIComponent(info.version)}`);
    $("update-changelog-modal")?.classList.add("hidden");
    $("update-action-modal")?.classList.remove("hidden");
  }

  async function checkAppUpdate(manual = false) {
    if (updateCheckInFlight) {
      if (!manual) return;
      updateCheckPendingManual = true;
      const btn = $("btn-check-update");
      if (btn) {
        btn.disabled = true;
        btn.textContent = t("set.checking_upd");
      }
      if (updateCheckPromise) {
        try { await updateCheckPromise; } catch (e) {}
      }
      return;
    }
    if (!manual && !isAutoUpdateEnabled()) return;
    if (!manual) {
      const cached = readUpdateCache();
      if (cached) {
        latestUpdateInfo = cached;
        if (isRemoteUpdateNewer(cached)) {
          lastUpdateCheckMode = "avail";
          renderUpdateSettingsStatus();
        }
        renderUpdateBanner();
        return;
      }
    }
    updateCheckInFlight = true;
    updateCheckPendingManual = !!manual;
    const btn = $("btn-check-update");
    if (manual && btn) {
      btn.disabled = true;
      btn.textContent = t("set.checking_upd");
    }
    const run = (async () => {
      try {
        const txt = await fetchTextWithTimeout(UPDATE_JSON_URL, UPDATE_FETCH_TIMEOUT_MS);
        const parsed = validateUpdatePayload(JSON.parse(txt));
        if (!parsed) throw new Error("invalid_update_json");
        writeUpdateCache(parsed);
        latestUpdateInfo = parsed;
        const isManual = manual || updateCheckPendingManual;
        if (isRemoteUpdateNewer(parsed)) {
          if (isManual && String(getDismissedUpdateVc()) === String(parsed.versionCode)) {
            setDismissedUpdateVc("");
          }
          lastUpdateCheckMode = "avail";
          renderUpdateSettingsStatus();
        } else if (isManual) {
          lastUpdateCheckMode = "latest";
          renderUpdateSettingsStatus();
        } else if (lastUpdateCheckMode === "avail") {
          lastUpdateCheckMode = null;
          renderUpdateSettingsStatus();
        }
        renderUpdateBanner();
      } catch (e) {
        if (manual || updateCheckPendingManual) {
          lastUpdateCheckMode = "offline";
          renderUpdateSettingsStatus();
        }
      } finally {
        if ((manual || updateCheckPendingManual) && btn) {
          btn.disabled = false;
          btn.textContent = t("set.check_upd");
        }
        updateCheckInFlight = false;
        updateCheckPendingManual = false;
        updateCheckPromise = null;
      }
    })();
    updateCheckPromise = run;
    return run;
  }

  let fxInfoSeq = 0;

  function bindUi() {
    // Delegated error handler for app icons -> fallback colored initial badge
    document.addEventListener("error", (e) => {
      const img = e.target;
      if (!img || img.tagName !== "IMG") return;
      if (img.classList.contains("app-icon")) {
        const div = document.createElement("div");
        div.className = "app-avatar " + (img.getAttribute("data-fallback-hue") || "hue-0");
        div.setAttribute("aria-hidden", "true");
        div.textContent = img.getAttribute("data-fallback-init") || "?";
        img.replaceWith(div);
      } else if (img.classList.contains("cx-thumb")) {
        const cls = img.getAttribute("data-fallback-cls") || "cat-other";
        const lg = img.getAttribute("data-fallback-lg") === "1";
        const cat = img.getAttribute("data-fallback-cat") || "other";
        const div = document.createElement("div");
        div.className = "cx-ico" + (lg ? " lg " : " ") + cls;
        div.innerHTML = CX_SVGS[cat] || CX_SVGS.other;
        img.replaceWith(div);
      }
    }, true);

    // Prevent stuck slider drag lock when finger leaves element
    const clearInteract = () => { isInteracting = false; };
    window.addEventListener("pointerup", clearInteract);
    window.addEventListener("pointercancel", clearInteract);
    window.addEventListener("blur", clearInteract);

    // Accessible keyboard activation for clickable role="button" containers
    document.addEventListener("keydown", (e) => {
      if (e.key !== "Enter" && e.key !== " ") return;
      const tgt = e.target;
      if (!tgt || tgt.tagName === "BUTTON" || tgt.tagName === "INPUT" || tgt.tagName === "SELECT" || tgt.tagName === "TEXTAREA") return;
      const rb = tgt.closest("[role='button']");
      if (rb) {
        e.preventDefault();
        rb.click();
      }
    });

    // KSU WebUI hardware Back intercept via history sentinel
    if (!HAS_NATIVE && window.history && typeof window.history.pushState === "function") {
      let ksuExiting = false;
      try { window.history.replaceState({ fe: 1 }, ""); window.history.pushState({ fe: 1 }, ""); } catch (e) {}
      window.addEventListener("popstate", () => {
        if (ksuExiting) return;
        if (window.__flowHandleBack() === "handled") {
          try { window.history.pushState({ fe: 1 }, ""); } catch (e) {}
        } else {
          ksuExiting = true;
          try { window.history.back(); } catch (e) {}
        }
      });
    }

    // Bottom nav tabs
    document.querySelectorAll(".nav-btn").forEach((btn) => {
      btn.addEventListener("click", () => navigateTo(btn.getAttribute("data-tab")));
    });
    // Subtabs
    ["power-subtabs", "perf-subtabs", "sys-subtabs"].forEach((barId) => {
      const bar = $(barId);
      if (!bar) return;
      bar.querySelectorAll("button").forEach((btn) => {
        btn.addEventListener("click", () => {
          const subId = btn.getAttribute("data-sub");
          const page = bar.closest(".tab-page");
          bar.querySelectorAll("button").forEach((b) => b.classList.toggle("active", b === btn));
          page?.querySelectorAll(".sub-page").forEach((sp) => sp.classList.toggle("active", sp.id === subId));
          if (page) {
            saveLastRoute(page.id, subId);
            onTabOrSubActivated(page.id, subId);
          }
          window.scrollTo({ top: 0, behavior: "instant" });
          if (document.scrollingElement) document.scrollingElement.scrollTop = 0;
        });
      });
    });

    // Overview 2x2 Bento Split-Tap
    const toggleFeature = async (key, chkId, colId, titleKey) => {
      if (!lastStateData) lastStateData = { config: {} };
      if (!lastStateData.config) lastStateData.config = {};
      const cfg = lastStateData.config;
      const prev = Number(cfg[key] || 0);
      const next = prev ? 0 : 1;
      cfg[key] = next;
      if ($(chkId)) $(chkId).checked = !!next;
      if (colId) setCollapse(colId, !!next);
      syncOverviewAndToggles();
      const r = await saveConf(key, next);
      if (r && r.ok) {
        showToast(`${t(titleKey)}: ${t(next ? "tile.on" : "tile.off")}`);
      } else {
        cfg[key] = prev;
        if ($(chkId)) $(chkId).checked = !!prev;
        if (colId) setCollapse(colId, !!prev);
        syncOverviewAndToggles();
      }
    };

    $("btn-toggle-hib")?.addEventListener("click", (e) => {
      e.stopPropagation();
      toggleFeature("hibernator_enabled", "chk-hib", "col-hib", "hib.title");
    });
    $("tile-hib")?.addEventListener("click", () => navigateTo("page-system", "sys-hib"));

    $("btn-toggle-bypass")?.addEventListener("click", (e) => {
      e.stopPropagation();
      const caps = (lastStateData && lastStateData.capabilities) || {};
      if (caps.bypass_supported === false) {
        showToast(t("chg.bypass_unsupported"));
        return;
      }
      toggleFeature("bypass_charging", "chk-bypass", null, "bypass.title");
    });
    $("tile-bypass")?.addEventListener("click", (e) => {
      if (e.target.closest("#btn-bypass-info")) return;
      navigateTo("page-power", "pwr-charge");
    });

    $("btn-toggle-saver")?.addEventListener("click", (e) => {
      e.stopPropagation();
      toggleFeature("battery_saver_enabled", "chk-saver", "col-saver", "saver.title");
    });
    $("tile-saver")?.addEventListener("click", () => navigateTo("page-power", "pwr-live", "card-saver"));

    $("btn-toggle-game")?.addEventListener("click", (e) => {
      e.stopPropagation();
      toggleFeature("game_booster_enabled", "chk-gb", "col-gb", "gb.title");
    });
    $("tile-game")?.addEventListener("click", () => navigateTo("page-perf", "perf-gb"));

    // Overview Memory & Storage Card Triggers
    $("card-ov-ram")?.addEventListener("click", () => {
      $("view-memory")?.classList.remove("hidden");
      loadMemoryInspector();
    });
    $("btn-mem-back")?.addEventListener("click", () => $("view-memory")?.classList.add("hidden"));
    $("btn-mem-trim")?.addEventListener("click", async () => {
      const btn = $("btn-mem-trim");
      if (btn) btn.disabled = true;
      const r = await apiPost("/api/memory/action", { action: "trim" });
      if (btn) btn.disabled = false;
      showToast(r && r.ok ? t("toast.mem_trimmed", { mb: Math.round(r.freed_mb || 0) }) : t("toast.mem_trim_done"));
      await loadMemoryInspector();
    });
    bindSeg("mem-filter-seg", "data-mf", (v) => { memFilter = v; renderMemProcs(); });
    $("mem-search")?.addEventListener("input", debounce(renderMemProcs, 90));
    $("mem-sort")?.addEventListener("change", (e) => { memSort = e.target.value; renderMemProcs(); });

    $("card-ov-storage")?.addEventListener("click", () => {
      $("view-storage")?.classList.remove("hidden");
      loadStorageOverlay();
    });
    $("btn-stor-back")?.addEventListener("click", () => handleStorageBack());
    $("btn-cx-home")?.addEventListener("click", () => {
      cxReqSeq++;
      cxPath = "home"; cxCategory = null; cxSelected.clear(); renderCxExplorer();
    });
    $("btn-cx-refresh")?.addEventListener("click", async function () {
      if (refreshCxInFlight) return;
      const btn = this;
      refreshCxInFlight = true;
      btn.disabled = true;
      btn.classList.add("spinning");
      try {
        await refreshCxCurrent();
      } finally {
        btn.classList.remove("spinning");
        btn.disabled = false;
        refreshCxInFlight = false;
      }
    });
    $("btn-cx-up")?.addEventListener("click", stepCxUp);
    $("btn-cx-view")?.addEventListener("click", () => { cxGrid = !cxGrid; renderCxExplorer(); });
    $("cx-search")?.addEventListener("input", debounce(renderCxExplorer, 90));

    $("btn-cx-sort")?.addEventListener("click", (e) => {
      e.stopPropagation();
      $("drain-sort-menu")?.classList.add("hidden");
      $("cx-sort-menu")?.classList.toggle("hidden");
    });
    $("btn-cx-sort-dir")?.addEventListener("click", () => {
      cxSortDir = (cxSortDir === "asc") ? "desc" : "asc";
      renderCxExplorer();
    });
    $("cx-sort-menu")?.querySelectorAll("button").forEach((opt) => {
      opt.addEventListener("click", (e) => {
        e.stopPropagation();
        const k = opt.getAttribute("data-csort");
        if (k === cxSort) {
          cxSortDir = (cxSortDir === "asc") ? "desc" : "asc";
        } else {
          cxSort = k;
          cxSortDir = (k === "size" || k === "date") ? "desc" : "asc";
        }
        $("cx-sort-menu")?.classList.add("hidden");
        renderCxExplorer();
      });
    });

    $("btn-cx-selall")?.addEventListener("click", () => {
      const q = ($("cx-search")?.value || "").toLowerCase().trim();
      const vis = cxItemsCache.filter((it) => !q || String(it.name || "").toLowerCase().includes(q));
      const allSel = vis.length > 0 && vis.every((it) => cxSelected.has(it.path));
      if (allSel) cxSelected.clear();
      else vis.forEach((it) => cxSelected.set(it.path, it));
      renderCxExplorer();
    });
    $("btn-cx-selclear")?.addEventListener("click", () => {
      cxSelected.clear();
      renderCxExplorer();
    });

    $("btn-cx-mkdir")?.addEventListener("click", () => {
      $("fx-modal-title").textContent = t("cx.mkdir");
      $("fx-modal-body").innerHTML = `<div class="sheet-sec">
        <input type="text" class="cx-input" id="fx-mkdir-inp" placeholder="${escHtml(t("cx.mkdir_ph"))}">
        <button type="button" class="primary-btn" id="btn-fx-mkdir-save">${escHtml(t("cx.create"))}</button>
      </div>`;
      $("fx-modal")?.classList.remove("hidden");
      const inp = $("fx-mkdir-inp");
      const saveBtn = $("btn-fx-mkdir-save");
      const submit = async () => {
        const name = (inp?.value || "").trim();
        if (!name || !saveBtn) return;
        saveBtn.disabled = true;
        const r = await apiPost("/api/files/op", { op: "mkdir", dest: cxPath, name });
        saveBtn.disabled = false;
        if (r && r.ok) {
          $("fx-modal")?.classList.add("hidden");
          showToast(t("cx.toast_created", { name }));
          await openCxPath(cxPath);
        } else {
          showToast(r?.err || t("cx.err_mkdir"));
        }
      };
      saveBtn?.addEventListener("click", submit);
      inp?.addEventListener("keydown", (e) => { if (e.key === "Enter") submit(); });
      setTimeout(() => inp?.focus(), 40);
    });

    $("cx-act-copy")?.addEventListener("click", () => {
      cxClip = { mode: "copy", paths: Array.from(cxSelected.keys()) };
      cxSelected.clear();
      renderCxExplorer();
      showToast(t("cx.toast_copied", { n: cxClip.paths.length }));
    });
    $("cx-act-move")?.addEventListener("click", () => {
      cxClip = { mode: "move", paths: Array.from(cxSelected.keys()) };
      cxSelected.clear();
      renderCxExplorer();
      showToast(t("cx.toast_cut", { n: cxClip.paths.length }));
    });
    $("btn-cx-cancel-clip")?.addEventListener("click", () => { cxClip = null; renderCxExplorer(); });
    $("btn-cx-paste")?.addEventListener("click", async () => {
      if (!cxClip || cxPath === "home" || cxPath === "cat" || fxOpInFlight) return;
      const pasteBtn = $("btn-cx-paste");
      fxOpInFlight = true;
      if (pasteBtn) pasteBtn.disabled = true;
      const opName = cxClip.mode;
      try {
        const r = await apiPost("/api/files/op", { op: opName, paths: cxClip.paths, dest: cxPath });
        if (r && r.ok) {
          cxClip = null;
          showToast(t(opName === "move" ? "cx.toast_pasted_move" : "cx.toast_pasted_copy", { n: r.processed || 0 }));
          await refreshCxCurrent();
        } else if (r && (r.processed || 0) > 0) {
          cxClip = null;
          showToast(`${r.err || t("cx.err_paste")} (${r.processed})`);
          await refreshCxCurrent();
        } else {
          showToast(r?.err || t("cx.err_paste"));
        }
      } finally {
        if (pasteBtn) pasteBtn.disabled = false;
        fxOpInFlight = false;
      }
    });
    $("cx-act-del")?.addEventListener("click", () => {
      const items = Array.from(cxSelected.values());
      if (!items.length) return;
      const isTrashView = (cxPath === "cat" && cxCategory === "trash");
      openDeleteConfirmPrompt(items, isTrashView, "browse", () => cxSelected.clear());
    });
    $("cx-act-rename")?.addEventListener("click", () => {
      if (cxSelected.size !== 1) return;
      const first = cxSelected.values().next().value;
      if (!first) return;
      openRenamePrompt(first, "browse", () => cxSelected.clear());
    });
    $("cx-act-info")?.addEventListener("click", async () => {
      const paths = Array.from(cxSelected.keys());
      if (!paths.length) return;
      const mySeq = ++fxInfoSeq;
      const singlePath = paths[0];
      $("fx-modal-title").textContent = paths.length > 1
        ? t("cx.prop_multi", { n: paths.length })
        : (cxSelected.get(singlePath)?.name || t("cx.prop_title"));
      $("fx-modal-body").innerHTML = `<div class="sheet-sec"><div class="empty-note">${escHtml(t("cx.props_loading"))}</div></div>`;
      $("fx-modal")?.classList.remove("hidden");
      const r = await apiPost("/api/files/op", { op: "info", paths });
      if (mySeq !== fxInfoSeq || $("fx-modal")?.classList.contains("hidden")) return;
      if (!r || !r.ok) {
        $("fx-modal-body").innerHTML = `<div class="sheet-sec"><div class="empty-note">${escHtml(r?.err || t("cx.err_info"))}</div></div>`;
        return;
      }
      const shownPath = r.path || singlePath;
      $("fx-modal-body").innerHTML = `<div class="sheet-sec tnum">
        <div class="cx-props-list">
          <div class="cx-prop-row"><small>${escHtml(t("cx.prop_path"))}</small><strong>${escHtml(shownPath)}</strong></div>
          <div class="cx-prop-row"><small>${escHtml(t("cx.prop_size"))}</small><strong>${fmtBytes(r.size || 0)}</strong></div>
          <div class="cx-prop-row"><small>${escHtml(t("cx.prop_contents"))}</small><strong>${escHtml(t("cx.prop_contents_val", { f: r.files || 0, d: r.dirs || 0 }))}</strong></div>
          <div class="cx-prop-row"><small>${escHtml(t("cx.prop_mod"))}</small><strong>${fmtDateShort(r.mtime || 0) || "--"}</strong></div>
        </div>
        <button type="button" class="secondary-btn" id="btn-fx-copy-path">${escHtml(t("cx.copy_path"))}</button>
      </div>`;
      $("btn-fx-copy-path")?.addEventListener("click", async () => {
        const ok = await copyTextCompat(shownPath);
        showToast(t(ok ? "cx.toast_path_copied" : "toast.copy_fail"));
      });
    });

    // Power > Live Controls (Idea 3 Metric Switcher + Touch Scrub)
    bindSeg("tel-mode-seg", "data-telmode", (v) => {
      telMode = v;
      telScrubFrac = null;
      if (lastTelData) renderTelemetry(lastTelData);
    });
    bindSeg("tel-win-seg", "data-win", (v) => {
      telWinSec = Number(v);
      telScrubFrac = null;
      if (lastTelData) renderTelemetry(lastTelData);
    });
    bindSeg("tel-metric-seg", "data-tmet", (v) => {
      telMetric = v === "ma" ? "ma" : "w";
      syncTelMetricUi();
      drawChart();
    });
    syncTelMetricUi();
    const telCanvas = $("tel-chart");
    if (telCanvas) {
      let telScrubbing = false;
      const scrubFromEvent = (ev) => {
        if (!telChartGeom) return;
        const rect = telCanvas.getBoundingClientRect();
        const x = ev.clientX - rect.left;
        telScrubFrac = Math.max(0, Math.min(1, (x - telChartGeom.padL) / Math.max(1, telChartGeom.cw)));
        drawChart();
      };
      telCanvas.addEventListener("pointerdown", (ev) => {
        telScrubbing = true;
        scrubFromEvent(ev);
      });
      telCanvas.addEventListener("pointermove", (ev) => {
        if (!telScrubbing) return;
        scrubFromEvent(ev);
      });
      window.addEventListener("pointerup", () => { telScrubbing = false; });
      window.addEventListener("pointercancel", () => { telScrubbing = false; });
      telCanvas.addEventListener("dblclick", () => {
        telScrubFrac = null;
        drawChart();
      });
      document.addEventListener("pointerdown", (ev) => {
        if (telScrubFrac !== null && !ev.target.closest("#tel-chart") && !ev.target.closest("#tel-metric-seg")) {
          telScrubFrac = null;
          drawChart();
        }
      });
    }

    const chkBind = (id, key, opts = {}) => {
      $(id)?.addEventListener("change", async (e) => {
        const el = e.target;
        const checked = !!el.checked;
        if (typeof opts.guardFn === "function" && !opts.guardFn(checked)) {
          el.checked = !checked;
          return;
        }
        const v = opts.invert ? (checked ? 0 : 1) : (checked ? 1 : 0);
        if (!lastStateData) lastStateData = { config: {} };
        if (!lastStateData.config) lastStateData.config = {};
        const prev = lastStateData.config[key];
        lastStateData.config[key] = v;
        if (opts.colId) setCollapse(opts.colId, checked);
        syncOverviewAndToggles();
        const r = await saveConf(key, v);
        if (r && r.ok) {
          if (opts.onKey && opts.offKey) showToast(t(checked ? opts.onKey : opts.offKey));
          if (typeof opts.afterSave === "function") opts.afterSave(checked, r);
        } else {
          lastStateData.config[key] = prev;
          el.checked = !checked;
          if (opts.colId) setCollapse(opts.colId, !checked);
          syncOverviewAndToggles();
        }
      });
    };
    chkBind("chk-saver", "battery_saver_enabled", { colId: "col-saver", onKey: "toast.saver_on", offKey: "toast.saver_off" });
    chkBind("chk-agg-doze", "battery_saver_agg_doze", { onKey: "toast.agg_doze_on", offKey: "toast.agg_doze_off" });
    chkBind("chk-auto-saver", "battery_saver_auto_enabled", { colId: "col-auto-saver", onKey: "toast.auto_saver_on", offKey: "toast.auto_saver_off" });
    chkBind("chk-sleep", "auto_sleep_enabled", { colId: "col-sleep", onKey: "sleep.toast_on", offKey: "sleep.toast_off" });
    chkBind("chk-sleep-radios", "auto_sleep_radios", { onKey: "sleep.toast_radios_on", offKey: "sleep.toast_radios_off" });
    chkBind("chk-bypass", "bypass_charging", { onKey: "toast.bypass_on", offKey: "toast.bypass_off" });
    chkBind("chk-auto-bypass", "auto_bypass_game", {
      guardFn: () => {
        if (lastStateData?.capabilities?.bypass_supported === false) {
          showToast(t("gb.auto_byp_unavail"));
          return false;
        }
        return true;
      },
      onKey: "toast.autobypass_on",
      offKey: "toast.autobypass_off",
    });
    chkBind("chk-bypass-notify", "bypass_notify", { onKey: "toast.bpnotify_on", offKey: "toast.bpnotify_off" });
    chkBind("chk-chg-full-notif", "charge_full_notify", { onKey: "toast.full_notif_on", offKey: "toast.full_notif_off" });
    chkBind("chk-chg-lim-notif", "charge_limit_notify", { onKey: "toast.lim_notif_on", offKey: "toast.lim_notif_off" });
    chkBind("chk-bypass-autooff", "bypass_auto_off_unplug", { onKey: "toast.bpautooff_on", offKey: "toast.bpautooff_off" });
    chkBind("chk-chg-limit", "charge_limit_enabled", { colId: "col-chg-limit", onKey: "toast.chglim_on", offKey: "toast.chglim_off" });
    chkBind("chk-tguard", "charge_temp_limit_enabled", { colId: "col-tguard", onKey: "toast.tguard_on", offKey: "toast.tguard_off" });
    chkBind("chk-twarn", "temp_warn_enabled", { colId: "col-twarn", onKey: "toast.twarn_on", offKey: "toast.twarn_off" });
    chkBind("chk-gb", "game_booster_enabled", { colId: "col-gb", onKey: "toast.gb_on", offKey: "toast.gb_off" });
    chkBind("chk-gb-dnd", "game_auto_dnd", { onKey: "toast.dnd_on", offKey: "toast.dnd_off" });
    chkBind("chk-gb-bright", "game_lock_brightness", { onKey: "toast.bright_lock_on", offKey: "toast.bright_lock_off" });
    chkBind("chk-gb-net", "game_net_boost", { onKey: "gb.net_on", offKey: "gb.net_off" });
    chkBind("chk-gb-thermal", "game_thermal_unlock", {
      guardFn: () => {
        if (lastStateData?.capabilities?.thermal_unlock_supported === false) {
          showToast(t("gb.therm_unavail"));
          return false;
        }
        return true;
      },
      onKey: "gb.therm_on",
      offKey: "gb.therm_off",
      afterSave: (on) => $("gb-therm-warn")?.classList.toggle("hidden", !on),
    });
    chkBind("chk-hib", "hibernator_enabled", { colId: "col-hib", onKey: "toast.hib_on", offKey: "toast.hib_off" });
    chkBind("chk-hib-media", "hibernator_skip_media", { onKey: "toast.hib_media_on", offKey: "toast.hib_media_off" });
    chkBind("chk-mob-off", "mobile_data_always_on", { invert: true, onKey: "toast.mob_on", offKey: "toast.mob_off" });
    chkBind("chk-blur-off", "disable_blurs", { onKey: "toast.blur_on", offKey: "toast.blur_off" });
    chkBind("chk-bgr", "auto_restrict_bg", { onKey: "toast.bg_on", offKey: "toast.bg_off" });
    chkBind("chk-freezer", "app_freezer", { onKey: "toast.freezer_on", offKey: "toast.freezer_off" });
    chkBind("chk-clean-sched", "clean_sched_enabled", {
      colId: "col-clean-sched",
      afterSave: (on) => showToast(on ? t("cln.sched_on", { d: Number(lastStateData?.config?.clean_sched_days ?? 7) }) : t("cln.sched_off")),
    });
    chkBind("chk-f2fs-idle-gc", "f2fs_idle_gc_enabled", {
      guardFn: () => {
        if (lastStateData?.capabilities?.f2fs_available === false) {
          showToast(t("maint.f2fs_unavail"));
          return false;
        }
        return true;
      },
      onKey: "maint.f2fs_on",
      offKey: "maint.f2fs_off",
    });
    chkBind("chk-firewall", "firewall_enabled", {
      onKey: "guard.fw_on",
      offKey: "guard.fw_off",
      afterSave: () => loadFirewallState(true),
    });
    chkBind("chk-adblock", "adblock_enabled", {
      onKey: "guard.adb_on",
      offKey: "guard.adb_off",
      afterSave: () => loadAdblockState(true),
    });

    bindSeg("stor-mode-seg", "data-smode", (m) => setStorMode(m));
    $("btn-go-analyze")?.addEventListener("click", () => setStorMode("analyze"));
    $("btn-go-clean")?.addEventListener("click", () => setStorMode("clean"));
    bindSeg("cx-home-tabs", "data-chtab", (ht) => { cxHomeTab = ht; renderCxHome(); });
    $("btn-cx-restore-sel")?.addEventListener("click", async function () {
      const paths = Array.from(cxSelected.keys());
      if (!paths.length || fxOpInFlight) return;
      fxOpInFlight = true;
      this.disabled = true;
      try {
        const r = await apiPost("/api/files/op", { op: "restore", paths });
        if (r && r.ok) {
          cxSelected.clear();
          showToast(t("cx.toast_restored", { n: r.restored || paths.length }));
          await refreshCxCurrent();
        } else if (r && (r.restored || 0) > 0) {
          cxSelected.clear();
          showToast(`${r.err || t("err.restore_failed")} (${r.restored}/${paths.length})`);
          await refreshCxCurrent();
        } else {
          showToast(r?.err || t("err.restore_failed"));
        }
      } finally {
        this.disabled = false;
        fxOpInFlight = false;
      }
    });
    $("btn-cx-empty-trash")?.addEventListener("click", () => {
      if (fxOpInFlight) return;
      $("fx-modal-title").textContent = t("cx.empty_trash");
      $("fx-modal-body").innerHTML = `<div class="sheet-sec">
        <div class="cx-confirm-box">${escHtml(t("cx.empty_trash_confirm"))}</div>
        <div class="cx-modal-acts">
          <button type="button" class="secondary-btn" id="btn-fx-et-cancel">${escHtml(t("common.cancel"))}</button>
          <button type="button" class="primary-btn danger" id="btn-fx-et-go">${escHtml(t("cx.empty_trash"))}</button>
        </div>
      </div>`;
      $("fx-modal")?.classList.remove("hidden");
      $("btn-fx-et-cancel")?.addEventListener("click", () => {
        if (!fxOpInFlight) $("fx-modal")?.classList.add("hidden");
      });
      $("btn-fx-et-go")?.addEventListener("click", async function () {
        if (fxOpInFlight) return;
        const cancelBtn = $("btn-fx-et-cancel");
        fxOpInFlight = true;
        this.disabled = true;
        if (cancelBtn) cancelBtn.disabled = true;
        try {
          const r = await apiPost("/api/files/op", { op: "empty_trash" });
          if (r && r.ok) {
            cxSelected.clear();
            $("fx-modal")?.classList.add("hidden");
            showToast(t("cx.toast_trash_emptied"));
            await refreshCxCurrent();
          } else {
            showToast(r?.err || t("cx.err_del"));
          }
        } finally {
          this.disabled = false;
          if (cancelBtn) cancelBtn.disabled = false;
          fxOpInFlight = false;
        }
      });
    });

    bindSeg("an-sub-seg", "data-ansub", (sub) => setAnalyzeSub(sub));
    $("btn-an-up")?.addEventListener("click", stepAnalyzeUp);
    $("an-apps-search")?.addEventListener("input", debounce(renderAnalyzeApps, 90));

    $("btn-cln-scan")?.addEventListener("click", () => loadCleanTab(true));
    $("btn-cln-safe")?.addEventListener("click", () => runCleanAction("all_safe"));
    bindSeg("cln-days-seg", "data-cdays", async (v) => {
      const days = Number(v);
      if (lastStateData?.config) lastStateData.config.clean_sched_days = days;
      const r = await saveConf("clean_sched_days", days);
      if (r && r.ok) showToast(t("cln.sched_on", { d: days }));
    });

    $("btn-sa-data")?.addEventListener("click", () => {
      if (!currentSaApp?.ext_data_path) { showToast(t("sa.no_data_dir")); return; }
      const dp = currentSaApp.ext_data_path;
      $("modal-stor-app")?.classList.add("hidden");
      openCxPath(dp);
    });
    $("btn-sa-cache")?.addEventListener("click", async function () {
      const target = currentSaApp;
      if (!target || this.disabled) return;
      this.disabled = true;
      try {
        const r = await ctl("clear_app_cache", target.pkg);
        if (r && r.ok) {
          showToast(t("sa.cache_cleared", { sz: fmtBytes((r.freed_kb || 0) * 1024) }));
          await loadAnalyzeApps(true);
        } else {
          showToast(r?.err || t("toast.save_failed"));
        }
      } finally {
        this.disabled = false;
      }
    });
    $("btn-sa-freeze")?.addEventListener("click", async function () {
      const target = currentSaApp;
      if (!target || this.disabled) return;
      const act = target.disabled ? "unfreeze" : "freeze";
      this.disabled = true;
      try {
        const r = await ctl("freeze_toggle", target.pkg, act);
        if (r && r.ok) {
          target.disabled = !target.disabled;
          if (currentSaApp && currentSaApp.pkg === target.pkg) {
            this.textContent = t(target.disabled ? "sa.unfreeze" : "sa.freeze");
          }
          loadAnalyzeApps(true);
        } else {
          showToast(r?.err || t("err.action_failed"));
        }
      } finally {
        if (currentSaApp && currentSaApp.pkg === target.pkg) {
          this.disabled = !target.user_app;
        } else {
          this.disabled = false;
        }
      }
    });
    $("btn-sa-stop")?.addEventListener("click", async function () {
      const target = currentSaApp;
      if (!target || this.disabled) return;
      this.disabled = true;
      try {
        const r = await apiPost("/api/memory/action", { action: "force_stop", pkg: target.pkg });
        showToast(r && r.ok ? t("mem_v.stopped", { app: nicePkgLabel(target.pkg) }) : (r?.err || t("err.stop_failed")));
      } finally {
        this.disabled = false;
      }
    });
    $("btn-sa-export")?.addEventListener("click", async function () {
      const target = currentSaApp;
      if (!target || this.disabled) return;
      this.disabled = true;
      try {
        const r = await ctl("export_apk", target.pkg);
        showToast(r && r.ok ? t("sa.export_ok", { path: r.path || "Download/Flow-APKs" }) : (r?.err || t("err.export_failed")));
      } finally {
        this.disabled = false;
      }
    });

    let adbModeInFlight = false;
    bindSeg("adb-mode-seg", "data-adbmode", async (mode) => {
      const prevMode = (guardAdbCache?.mode === "dns" || guardAdbCache?.mode === "hosts")
        ? guardAdbCache.mode
        : ((lastStateData?.config?.adblock_mode === "dns" || lastStateData?.config?.adblock_mode === "hosts")
          ? lastStateData.config.adblock_mode : "dns");
      if (adbModeInFlight || mode === prevMode) {
        setActiveSeg("adb-mode-seg", "data-adbmode", prevMode);
        return;
      }
      adbModeInFlight = true;
      $("adb-dns-pane")?.classList.toggle("hidden", mode !== "dns");
      $("adb-hosts-pane")?.classList.toggle("hidden", mode === "dns");
      try {
        const r = await saveConf("adblock_mode", mode);
        if (r && r.ok) {
          if (guardAdbCache) guardAdbCache.mode = mode;
          showToast(t(mode === "dns" ? "guard.adb_mode_dns_toast" : "guard.adb_mode_hosts_toast"));
          await loadAdblockState(true);
        } else {
          setActiveSeg("adb-mode-seg", "data-adbmode", prevMode);
          renderAdblockCard();
        }
      } finally {
        adbModeInFlight = false;
      }
    });
    let adbDnsInFlight = false;
    bindSeg("adb-dns-preset-seg", "data-dnshost", async (val) => {
      const curHost = String(guardAdbCache?.dns_host || lastStateData?.config?.adblock_dns_host || "dns.adguard-dns.com").trim().toLowerCase();
      if (val === "custom") {
        adbCustomOpen = true;
        $("adb-dns-custom-row")?.classList.remove("hidden");
        const inp = $("inp-adb-dns");
        if (inp) {
          if (!inp.value.trim()) inp.value = curHost;
          setTimeout(() => inp.focus(), 20);
        }
        return;
      }
      if (adbDnsInFlight) {
        renderAdblockCard();
        return;
      }
      adbCustomOpen = false;
      $("adb-dns-custom-row")?.classList.add("hidden");
      if (val === curHost) {
        renderAdblockCard();
        return;
      }
      adbDnsInFlight = true;
      try {
        const r = await saveConf("adblock_dns_host", val);
        if (r && r.ok) {
          if (guardAdbCache) guardAdbCache.dns_host = val;
          showToast(t("guard.adb_dns_saved", { host: val }));
          await loadAdblockState(true);
        } else {
          renderAdblockCard();
        }
      } finally {
        adbDnsInFlight = false;
      }
    });
    const saveCustomDnsHost = async () => {
      const btn = $("btn-adb-dns-save");
      const inp = $("inp-adb-dns");
      const val = String(inp?.value || "").trim().toLowerCase();
      if (!isValidDnsHost(val)) {
        showToast(t("err.invalid_domain"));
        return;
      }
      if (adbDnsInFlight) return;
      adbDnsInFlight = true;
      if (btn) btn.disabled = true;
      try {
        const r = await saveConf("adblock_dns_host", val);
        if (r && r.ok) {
          adbCustomOpen = !ADB_DNS_PRESETS.has(val);
          if (guardAdbCache) guardAdbCache.dns_host = val;
          showToast(t("guard.adb_dns_saved", { host: val }));
          await loadAdblockState(true);
        } else {
          renderAdblockCard();
        }
      } finally {
        if (btn) btn.disabled = false;
        adbDnsInFlight = false;
      }
    };
    $("btn-adb-dns-save")?.addEventListener("click", saveCustomDnsHost);
    $("inp-adb-dns")?.addEventListener("keydown", (e) => {
      if (e.key === "Enter") {
        e.preventDefault();
        saveCustomDnsHost();
      }
    });
    $("btn-adb-update")?.addEventListener("click", async function () {
      this.disabled = true;
      showToast(t("guard.adb_updating"));
      const r = await ctl("adblock_update");
      this.disabled = false;
      if (r && r.ok) {
        showToast(t("guard.adb_upd_ok", { n: Number(r.domains || 0).toLocaleString() }));
        await loadAdblockState(true);
      } else {
        showToast(r?.err || t("err.update_failed"));
      }
    });
    $("btn-adb-wl-add")?.addEventListener("click", async function () {
      const inp = $("inp-adb-wl");
      const dom = String(inp?.value || "").trim().toLowerCase();
      if (!dom) return;
      this.disabled = true;
      const r = await ctl("adblock_whitelist", "add", dom);
      this.disabled = false;
      if (r && r.ok) {
        if (inp) inp.value = "";
        await loadAdblockState(true);
      } else {
        showToast(r?.err || t("err.invalid_domain"));
      }
    });
    bindSeg("fw-filter-seg", "data-fwf", (v) => { guardFwFilter = v; renderFirewallList(); });
    $("fw-search")?.addEventListener("input", debounce(renderFirewallList, 90));
    bindSeg("ac-filter-seg", "data-acf", (v) => { guardAcFilter = v; renderAppCtrlList(); });
    $("ac-search")?.addEventListener("input", debounce(renderAppCtrlList, 90));

    $("chk-mg-boot")?.addEventListener("change", async function () {
      const target = currentMgDetail;
      if (!target) return;
      const checked = this.checked;
      const blk = checked ? 1 : 0;
      this.disabled = true;
      try {
        const r = await ctl("appctrl_autostart", target.pkg, blk);
        const stillSame = currentMgDetail && currentMgDetail.pkg === target.pkg;
        if (r && r.ok) {
          target.autostart_blocked = !!blk;
          showToast(t("guard.saved", { pkg: nicePkgLabel(target.pkg) }));
          loadAppCtrlState(true);
        } else {
          if (stillSame) this.checked = !checked;
          showToast(r?.err || t("err.failed"));
        }
      } finally {
        if (currentMgDetail && currentMgDetail.pkg === target.pkg) {
          this.disabled = !!currentMgDetail.protected || !currentMgDetail.has_boot;
        }
      }
    });
    const bindOpChk = (id, opKey) => {
      $(id)?.addEventListener("change", async function () {
        const target = currentMgDetail;
        if (!target) return;
        const checked = this.checked;
        const mode = checked ? "allow" : "ignore";
        this.disabled = true;
        try {
          const r = await ctl("appctrl_op", target.pkg, opKey, mode);
          const stillSame = currentMgDetail && currentMgDetail.pkg === target.pkg;
          if (r && r.ok) {
            target[opKey] = checked;
            showToast(t("guard.saved", { pkg: nicePkgLabel(target.pkg) }));
          } else {
            if (stillSame) this.checked = !checked;
            showToast(r?.err || t("err.failed"));
          }
        } finally {
          if (currentMgDetail && currentMgDetail.pkg === target.pkg) {
            this.disabled = !!currentMgDetail.protected;
          }
        }
      });
    };
    bindOpChk("chk-mg-bg", "run_bg");
    bindOpChk("chk-mg-clip", "clipboard");
    bindOpChk("chk-mg-loc", "location");
    bindOpChk("chk-mg-wake", "wakelock");
    $("btn-mg-debloat")?.addEventListener("click", async function () {
      const target = currentMgDetail;
      if (!target || this.disabled) return;
      const act = target.disabled ? "enable" : "disable";
      this.disabled = true;
      try {
        const r = await ctl("appctrl_debloat", target.pkg, act);
        const stillSame = currentMgDetail && currentMgDetail.pkg === target.pkg;
        if (r && r.ok) {
          target.disabled = !target.disabled;
          if (stillSame) this.textContent = t(target.disabled ? "guard.enable_pkg" : "guard.disable_pkg");
          loadAppCtrlState(true);
        } else {
          showToast(r?.err || t("err.protected"));
        }
      } finally {
        if (currentMgDetail && currentMgDetail.pkg === target.pkg) {
          this.disabled = !!currentMgDetail.protected && !currentMgDetail.disabled;
        } else {
          this.disabled = false;
        }
      }
    });

    // Sliders (smooth drag + save on change)
    document.querySelectorAll('input[type="range"]').forEach(updateRangeVisual);
    const bindRange = (rid, lid, unit, key, extraChange, onInput) => {
      const el = $(rid);
      if (!el) return;
      el.addEventListener("pointerdown", () => { isInteracting = true; });
      el.addEventListener("pointerup", () => { isInteracting = false; });
      el.addEventListener("pointercancel", () => { isInteracting = false; });
      el.addEventListener("input", () => {
        updateRangeVisual(el);
        setText(lid, `${el.value}${unit}`);
        if (onInput) onInput(Number(el.value), el);
      });
      el.addEventListener("change", async () => {
        isInteracting = false;
        const val = Number(el.value);
        updateRangeVisual(el);
        if (lastStateData?.config) lastStateData.config[key] = val;
        if (extraChange) await extraChange(val);
        else await saveConf(key, val);
      });
    };
    bindRange("rng-saver-pct", "lbl-saver-pct", "%", "battery_saver_auto_pct");
    bindRange("rng-lim-stop", "lbl-lim-stop", "%", "charge_limit_stop", async (rawStop) => {
      const stopV = Math.max(50, rawStop);
      if (stopV !== rawStop && $("rng-lim-stop")) {
        $("rng-lim-stop").value = stopV;
        setText("lbl-lim-stop", `${stopV}%`);
        updateRangeVisual($("rng-lim-stop"));
      }
      if (lastStateData?.config) lastStateData.config.charge_limit_stop = stopV;
      await saveConf("charge_limit_stop", stopV);
      const resEl = $("rng-lim-res");
      const curRes = Number(resEl ? resEl.value : (lastStateData?.config?.charge_limit_resume ?? 70));
      if (curRes > stopV - 2) {
        const fixed = Math.max(20, stopV - 2);
        if (resEl) {
          resEl.value = fixed;
          updateRangeVisual(resEl);
        }
        setText("lbl-lim-res", `${fixed}%`);
        if (lastStateData?.config) lastStateData.config.charge_limit_resume = fixed;
        await saveConf("charge_limit_resume", fixed);
      }
    }, (rawStop, el) => {
      const stopV = Math.max(50, rawStop);
      if (stopV !== rawStop) {
        el.value = stopV;
        setText("lbl-lim-stop", `${stopV}%`);
        updateRangeVisual(el);
      }
      const resEl = $("rng-lim-res");
      if (resEl && Number(resEl.value) > stopV - 2) {
        const fixed = Math.max(20, stopV - 2);
        resEl.value = fixed;
        setText("lbl-lim-res", `${fixed}%`);
        updateRangeVisual(resEl);
      }
    });
    bindRange("rng-lim-res", "lbl-lim-res", "%", "charge_limit_resume", async (resV) => {
      const stopV = Number($("rng-lim-stop")?.value || 80);
      const clamped = Math.min(resV, Math.max(20, stopV - 2));
      if (clamped !== resV && $("rng-lim-res")) {
        $("rng-lim-res").value = clamped;
        setText("lbl-lim-res", `${clamped}%`);
        updateRangeVisual($("rng-lim-res"));
      }
      if (lastStateData?.config) lastStateData.config.charge_limit_resume = clamped;
      await saveConf("charge_limit_resume", clamped);
    }, (resV, el) => {
      const stopV = Number($("rng-lim-stop")?.value || 80);
      const clamped = Math.min(resV, Math.max(20, stopV - 2));
      if (clamped !== resV) {
        el.value = clamped;
        setText("lbl-lim-res", `${clamped}%`);
        updateRangeVisual(el);
      }
    });
    bindRange("rng-tguard", "lbl-tguard", "°C", "charge_temp_limit_c");
    bindRange("rng-twarn", "lbl-twarn", "°C", "temp_warn_c");

    document.querySelectorAll(".rng-step-btn").forEach((btn) => {
      btn.addEventListener("click", () => {
        const rid = btn.getAttribute("data-rng");
        const step = Number(btn.getAttribute("data-step") || 1);
        const el = $(rid);
        if (!el) return;
        const minAttr = Number(el.min || 0);
        const maxAttr = Number(el.max || 100);
        const prev = Number(el.value || minAttr);
        let next = Math.max(minAttr, Math.min(maxAttr, prev + step));
        if (rid === "rng-lim-stop") next = Math.max(50, next);
        if (rid === "rng-lim-res") {
          const stopV = Number($("rng-lim-stop")?.value || 80);
          next = Math.min(next, Math.max(20, stopV - 2));
        }
        if (next === prev) return;
        el.value = String(next);
        updateRangeVisual(el);
        el.dispatchEvent(new Event("input", { bubbles: true }));
        el.dispatchEvent(new Event("change", { bubbles: true }));
      });
    });

    $("inp-sleep-start")?.addEventListener("change", async (e) => {
      if (!e.target.value) return;
      if (lastStateData?.config) lastStateData.config.auto_sleep_start = e.target.value;
      const r = await saveConf("auto_sleep_start", e.target.value);
      if (r && r.ok) showToast(t("sleep.toast_time_saved", { start: e.target.value, end: $("inp-sleep-end")?.value || "06:30" }));
    });
    $("inp-sleep-end")?.addEventListener("change", async (e) => {
      if (!e.target.value) return;
      if (lastStateData?.config) lastStateData.config.auto_sleep_end = e.target.value;
      const r = await saveConf("auto_sleep_end", e.target.value);
      if (r && r.ok) showToast(t("sleep.toast_time_saved", { start: $("inp-sleep-start")?.value || "23:30", end: e.target.value }));
    });

    bindSeg("saver-lvl-seg", "data-slvl", async (v) => {
      if (lastStateData?.config) lastStateData.config.battery_saver_level = v;
      updateSaverDesc();
      syncOverviewAndToggles();
      await saveConf("battery_saver_level", v);
    });
    bindSeg("chg-speed-seg", "data-cma", async (v) => {
      if (lastStateData?.config) lastStateData.config.charge_current_limit_ma = Number(v);
      const r = await saveConf("charge_current_limit_ma", v);
      if (r && r.ok) showToast(`${t("seg.chg_speed")}: ${v === "0" ? t("chg.speed_max") : ((Number(v) / 1000).toFixed(1) + "A")}`);
    });
    bindSeg("hist-filter-seg", "data-hf", (v) => { histFilter = v; renderSessionHistory(lastStateData); });
    bindSeg("gb-prof-seg", "data-gb", async (v) => {
      if (lastStateData?.config) lastStateData.config.game_mode_level = v;
      updateGbDesc();
      syncOverviewAndToggles();
      await saveConf("game_mode_level", v);
    });
    bindSeg("gb-filter-seg", "data-gf", (v) => { gbFilter = v; renderGames(); });
    bindSeg("hib-mode-seg", "data-hmode", async (v) => {
      const prev = lastStateData?.config?.hibernator_mode || "deep";
      if (lastStateData?.config) lastStateData.config.hibernator_mode = v;
      const r = await saveConf("hibernator_mode", v);
      if (r && r.ok) {
        showToast(`${t("seg.hib_mode")}: ${t(v === "soft" ? "hib.mode_soft" : "hib.mode_deep")}`);
      } else {
        if (lastStateData?.config) lastStateData.config.hibernator_mode = prev;
        setActiveSeg("hib-mode-seg", "data-hmode", prev);
      }
    });
    bindSeg("hib-delay-seg", "data-hd", async (v) => {
      if (lastStateData?.config) lastStateData.config.hibernator_delay_min = Number(v);
      syncOverviewAndToggles();
      await saveConf("hibernator_delay_min", v);
    });
    bindSeg("hib-filter-seg", "data-hf", (v) => { hibFilter = v; renderHibApps(); });
    bindSeg("doze-filter-seg", "data-df", (v) => { dozeFilter = v; renderDozeApps(); });
    const SCROLL_LABEL_KEYS = {
      snappy: "scroll.crisp",
      stock: "scroll.stock",
      silky: "scroll.silky",
      smooth: "scroll.fluid",
      long_glide: "scroll.ultra",
    };
    bindSeg("scroll-seg", "data-sc", async (v) => {
      const prev = lastStateData?.config?.scroll_mode || "stock";
      if (lastStateData?.config) lastStateData.config.scroll_mode = v;
      const r = await saveConf("scroll_mode", v);
      if (r && r.ok) {
        showToast(`${t("seg.scroll")}: ${t(SCROLL_LABEL_KEYS[v] || "scroll.stock")}`);
      } else {
        if (lastStateData?.config) lastStateData.config.scroll_mode = prev;
        setActiveSeg("scroll-seg", "data-sc", prev);
      }
    });
    bindSeg("touch-seg", "data-tc", async (v) => {
      const prev = lastStateData?.config?.touch_slop_mode || "stock";
      if (lastStateData?.config) lastStateData.config.touch_slop_mode = v;
      const r = await saveConf("touch_slop_mode", v);
      if (r && r.ok) {
        showToast(`${t("seg.touch")}: ${t(v === "responsive" ? "sys.touch_resp" : "sys.touch_stock")}`);
      } else {
        if (lastStateData?.config) lastStateData.config.touch_slop_mode = prev;
        setActiveSeg("touch-seg", "data-tc", prev);
      }
    });
    bindSeg("anim-seg", "data-an", async (v) => {
      const norm = normAnimScale(v);
      syncAnimUi(norm);
      if (lastStateData?.config) lastStateData.config.anim_scale = norm;
      const r = await saveConf("anim_scale", norm);
      if (r && r.ok) showToast(`${t("seg.anim")}: ${fmtAnimLabel(norm)}`);
    });
    const rngAnim = $("rng-anim");
    if (rngAnim) {
      rngAnim.addEventListener("pointerdown", () => { isInteracting = true; });
      rngAnim.addEventListener("pointerup", () => { isInteracting = false; });
      rngAnim.addEventListener("pointercancel", () => { isInteracting = false; });
      rngAnim.addEventListener("input", () => {
        updateRangeVisual(rngAnim);
        const norm = normAnimScale(Number(rngAnim.value) / 100);
        setActiveSeg("anim-seg", "data-an", norm);
        setText("lbl-anim", fmtAnimLabel(norm));
      });
      rngAnim.addEventListener("change", async () => {
        isInteracting = false;
        const norm = normAnimScale(Number(rngAnim.value) / 100);
        syncAnimUi(norm);
        if (lastStateData?.config) lastStateData.config.anim_scale = norm;
        const r = await saveConf("anim_scale", norm);
        if (r && r.ok) showToast(`${t("seg.anim")}: ${fmtAnimLabel(norm)}`);
      });
    }

    // Actions
    $("btn-full-once")?.addEventListener("click", async () => {
      const fullBtn = $("btn-full-once");
      if (!fullBtn || fullBtn.disabled) return;
      const next = fullOnceActive ? 0 : 1;
      fullBtn.disabled = true;
      try {
        const r = await ctl("charge_full_once", next);
        if (r && r.ok) {
          fullOnceActive = !!r.full_once;
          fullBtn.classList.toggle("active-ok", fullOnceActive);
          fullBtn.textContent = t(fullOnceActive ? "chg.full_once_cancel" : "chg.full_once");
          showToast(t(fullOnceActive ? "chg.full_once_on_toast" : "chg.full_once_off_toast"));
        } else {
          showToast(t("chg.full_once_err"));
        }
      } finally {
        fullBtn.disabled = false;
      }
    });

    $("btn-test-bypass")?.addEventListener("click", async () => {
      const btn = $("btn-test-bypass");
      const box = $("bypass-test-res");
      if (!btn || !box) return;
      btn.disabled = true;
      btn.textContent = t("chg.testing");
      box.className = "result-banner";
      box.textContent = t("chg.probing");
      const r = await ctl("test_bypass");
      btn.disabled = false;
      btn.textContent = t("bypass.test");
      if (!r || !r.ok) {
        if (r?.err === "usb_unplugged") {
          box.className = "result-banner warn";
          box.textContent = r?.msg || t("chg.plug_first");
        } else {
          box.className = "result-banner err";
          box.textContent = t("chg.test_fail", { err: r?.err || "unknown" });
        }
      } else if (r.verdict === "supported") {
        box.className = "result-banner ok";
        box.textContent = t("chg.bp_pass", { node: r.node, before: r.before_ma, during: r.during_ma, status: r.status });
      } else if (r.verdict === "unsupported") {
        box.className = "result-banner err";
        box.textContent = t("bypass.unsupported_note");
      } else {
        box.className = "result-banner warn";
        box.textContent = t("chg.bp_partial", { verdict: String(r.verdict || "partial").toUpperCase(), before: r.before_ma, during: r.during_ma });
      }
    });

    // Wakelock collapse + drain sort
    $("btn-wl-toggle")?.addEventListener("click", () => {
      const col = $("col-wl");
      const isOpen = col?.classList.toggle("open");
      $("wl-chev")?.classList.toggle("open", !!isOpen);
    });
    $("btn-drain-sort")?.addEventListener("click", (e) => {
      e.stopPropagation();
      $("cx-sort-menu")?.classList.add("hidden");
      $("drain-sort-menu")?.classList.toggle("hidden");
    });
    $("drain-sort-menu")?.querySelectorAll("button").forEach((opt) => {
      opt.addEventListener("click", (e) => {
        e.stopPropagation();
        drainSort = opt.getAttribute("data-dsort");
        setText("drain-sort-lbl", opt.textContent);
        $("drain-sort-menu").querySelectorAll("button").forEach((o) => o.classList.toggle("active", o === opt));
        $("drain-sort-menu").classList.add("hidden");
        renderAppDrainList();
      });
    });
    document.addEventListener("click", () => {
      $("drain-sort-menu")?.classList.add("hidden");
      $("cx-sort-menu")?.classList.add("hidden");
    });

    // Kernel Selects
    [
      ["sel-p0-gov", "cpu_little_gov"], ["sel-p0-min", "cpu_little_min"], ["sel-p0-max", "cpu_little_max"],
      ["sel-p6-gov", "cpu_big_gov"], ["sel-p6-min", "cpu_big_min"], ["sel-p6-max", "cpu_big_max"],
      ["sel-gpu-gov", "gpu_gov"], ["sel-gpu-min", "gpu_min"], ["sel-gpu-max", "gpu_max"],
      ["sel-io", "io_sched"], ["sel-tcp", "tcp_cc"],
    ].forEach(([sid, tgt]) => {
      $(sid)?.addEventListener("change", async (e) => {
        const sel = e.target;
        const nextVal = sel.value;
        const prevVal = sel.dataset.lastVal ?? "";
        sel.disabled = true;
        let r = null;
        try {
          r = await ctl("set_kernel", tgt, nextVal);
        } finally {
          sel.disabled = false;
        }
        if (r && r.ok) {
          sel.dataset.lastVal = nextVal;
          if (lastStateData?.config) lastStateData.config.kernel_profile = "custom";
          setText("kern-prof-sub", t("kern.profile_sub", { prof: "custom" }));
          showToast(`${tgt}: ${nextVal}`);
        } else {
          const hasOpt = (v) => Boolean(v) && Array.from(sel.options).some((o) => o.value === v);
          const revertVal = (r && typeof r.live === "string" && hasOpt(r.live))
            ? r.live
            : (hasOpt(prevVal) ? prevVal : (sel.options[0]?.value ?? ""));
          sel.value = revertVal;
          sel.dataset.lastVal = revertVal;
          const errCode = (r && r.err) ? String(r.err) : "";
          const msg = errCode === "kernel_write_denied"
            ? t("kern.err_denied")
            : (errCode === "invalid_kernel_value"
              ? t("kern.err_invalid")
              : (errCode ? `${t("toast.save_failed")} (${errCode})` : t("toast.save_failed")));
          showToast(msg);
        }
      });
    });
    $("btn-restore-kern")?.addEventListener("click", async () => {
      const btn = $("btn-restore-kern");
      if (btn) btn.disabled = true;
      const r = await ctl("restore_flow_kernel");
      if (btn) btn.disabled = false;
      if (r && r.ok) {
        tuningPopulated = false;
        const st = await apiGet("/api/state");
        if (st && st.ok) applyState(st);
        showToast(t("kern.restored"));
      } else {
        showToast(t("toast.save_failed"));
      }
    });

    // KCAL Calibration
    const KCAL_PRESETS = {
      stock: [256, 256, 256, 255, 255, 255],
      vivid: [256, 253, 255, 275, 260, 255],
      warm: [256, 236, 205, 255, 255, 255],
      crisp: [254, 254, 256, 265, 266, 255],
    };
    const kRngs = ["rng-kr", "rng-kg", "rng-kb", "rng-ksat", "rng-kcont", "rng-kval"];
    const kLbls = ["lbl-kr", "lbl-kg", "lbl-kb", "lbl-ksat", "lbl-kcont", "lbl-kval"];
    kRngs.forEach((id, idx) => {
      const el = $(id);
      if (!el) return;
      el.addEventListener("pointerdown", () => { isInteracting = true; });
      el.addEventListener("pointerup", () => { isInteracting = false; });
      el.addEventListener("pointercancel", () => { isInteracting = false; });
      el.addEventListener("input", () => {
        updateRangeVisual(el);
        kcalDirty = true;
        setText(kLbls[idx], el.value);
        setActiveSeg("kcal-preset-seg", "data-kp", "custom");
      });
    });
    const setKcalUiBusy = (busy) => {
      if ($("btn-apply-kcal")) $("btn-apply-kcal").disabled = busy;
      $("kcal-preset-seg")?.querySelectorAll("button").forEach((b) => { b.disabled = busy; });
    };
    let kcalInFlight = false;
    bindSeg("kcal-preset-seg", "data-kp", async (v) => {
      if (kcalInFlight) return;
      kcalInFlight = true;
      setKcalUiBusy(true);
      const p = KCAL_PRESETS[v] || KCAL_PRESETS.stock;
      kcalDirty = false;
      p.forEach((val, idx) => {
        const kel = $(kRngs[idx]);
        if (kel) {
          kel.value = val;
          updateRangeVisual(kel);
        }
        setText(kLbls[idx], val);
      });
      try {
        const r = await ctl("set_kcal", ...p, v);
        if (r && r.ok) showToast(t("kcal.toast_preset", { name: v }));
        else showToast(t((r?.err === "kcal_unsupported" || r?.err === "unsupported") ? "kcal.toast_unsup" : "kcal.toast_err"));
      } finally {
        setKcalUiBusy(false);
        kcalInFlight = false;
      }
    });
    $("btn-apply-kcal")?.addEventListener("click", async () => {
      if (kcalInFlight) return;
      kcalInFlight = true;
      setKcalUiBusy(true);
      const vals = kRngs.map((id) => $(id)?.value || 255);
      kcalDirty = false;
      try {
        const r = await ctl("set_kcal", ...vals, "custom");
        if (r && r.ok) showToast(t("kcal.toast_applied"));
        else showToast(t((r?.err === "kcal_unsupported" || r?.err === "unsupported") ? "kcal.toast_unsup" : "kcal.toast_err"));
      } finally {
        setKcalUiBusy(false);
        kcalInFlight = false;
      }
    });

    // Hibernator Now + Search
    $("btn-hib-now")?.addEventListener("click", async () => {
      const btn = $("btn-hib-now");
      const res = $("hib-now-res");
      if (!btn || !res) return;
      btn.disabled = true;
      res.className = "result-banner";
      res.textContent = t("hib.now_running");
      const modeBtn = $("hib-mode-seg")?.querySelector("button.active");
      const mode = modeBtn ? modeBtn.getAttribute("data-hmode") : "auto";
      const r = await apiPost("/api/hib/now", { mode });
      btn.disabled = false;
      if (r && r.ok) {
        res.className = "result-banner ok";
        res.textContent = t("hib.now_result", {
          n: r.hibernated || 0,
          mode: r.mode || mode,
          fg: r.skipped_fg || 0,
          media: r.skipped_media || 0,
          ms: r.elapsed_ms ?? "-",
        });
        const fresh = await apiGet("/api/hib/state?force=1");
        if (fresh && fresh.ok) hibStateCache = fresh;
        renderHibApps();
      } else {
        res.className = "result-banner err";
        res.textContent = r?.err || t("toast.hib_failed");
      }
    });
    const hibPinBtn = $("btn-hib-pin");
    if (hibPinBtn && HAS_NATIVE && typeof window.FlowNative.pinHibernateShortcut === "function") {
      hibPinBtn.classList.remove("hidden");
      hibPinBtn.addEventListener("click", () => {
        try {
          const ok = !!window.FlowNative.pinHibernateShortcut();
          showToast(t(ok ? "hib.toast_pin_req" : "hib.toast_pin_unsup"));
        } catch (e) {
          showToast(t("hib.toast_pin_unsup"));
        }
      });
    }
    $("gb-search")?.addEventListener("input", debounce(renderGames, 90));
    $("hib-search")?.addEventListener("input", debounce(renderHibApps, 90));
    $("doze-search")?.addEventListener("input", debounce(renderDozeApps, 90));

    // 1-Tap Maintenance
    $("btn-maint")?.addEventListener("click", async () => {
      const btn = $("btn-maint");
      const res = $("maint-res");
      if (!btn || !res) return;
      btn.disabled = true;
      res.className = "result-banner";
      res.textContent = t("maint.running");
      const r = await ctl("maintenance");
      btn.disabled = false;
      if (r && r.ok) {
        res.className = "result-banner ok";
        if (r.f2fs_gc && r.f2fs_gc !== "unsupported") {
          const gcTxt = (r.f2fs_dirty_before > 0 || r.f2fs_dirty_after > 0)
            ? `${r.f2fs_gc} (${r.f2fs_dirty_before}→${r.f2fs_dirty_after})`
            : r.f2fs_gc;
          res.textContent = t("maint.done_f2fs", { compiled: r.compiled || 0, checked: r.checked || 0, fstrim: r.fstrim || "ok", gc: gcTxt });
        } else {
          res.textContent = t("maint.done", { compiled: r.compiled || 0, checked: r.checked || 0, fstrim: r.fstrim || "ok" });
        }
      } else {
        res.className = "result-banner warn";
        res.textContent = r?.err || t("maint.err");
      }
    });

    // Topbar Refresh & Settings / About / Backup / Modals
    $("btn-refresh")?.addEventListener("click", async function () {
      if (refreshInFlight) return;
      refreshInFlight = true;
      const btn = this;
      btn.classList.add("spinning");
      const t0 = performance.now();
      try {
        tuningPopulated = false;
        kcalDirty = false;
        loadAppMeta(true);
        const [st, lv, tel] = await Promise.all([apiGet("/api/state"), apiGet("/api/live"), apiGet("/api/telemetry")]);
        if (tel && (tel.dis || tel.chg)) lastTelData = tel;
        if (st && st.ok) applyState(st);
        if (lv && lv.ts) renderLive(lv);
        const tab = getActiveTabId();
        const sub = getActiveSubId(tab);
        if (tab === "page-power" && (sub === "pwr-live" || !sub) && tel && (tel.dis || tel.chg)) renderTelemetry(tel);
        else if (tab === "page-power" && sub === "pwr-drain") await loadBatteryDetails(true);
        else if (tab === "page-perf" && (sub === "perf-gb" || !sub)) await loadGameSection(true);
        else if (tab === "page-system" && (sub === "sys-hib" || !sub)) await loadHibSection(true);
        else if (tab === "page-system" && sub === "sys-doze") await loadDozeSection(true);
        else if (tab === "page-system" && sub === "sys-guard") await loadGuardSection(true);
        const sec = ((performance.now() - t0) / 1000).toFixed(2);
        showToast(`${t("toast.refreshed")} (${sec}s)`);
      } finally {
        btn.classList.remove("spinning");
        refreshInFlight = false;
      }
    });

    $("btn-settings")?.addEventListener("click", () => $("settings-modal")?.classList.remove("hidden"));
    $("btn-close-settings")?.addEventListener("click", () => $("settings-modal")?.classList.add("hidden"));
    $("btn-bypass-info")?.addEventListener("click", (e) => { e.stopPropagation(); $("bypass-modal")?.classList.remove("hidden"); });
    $("btn-close-bypass")?.addEventListener("click", () => $("bypass-modal")?.classList.add("hidden"));
    $("btn-close-app")?.addEventListener("click", () => $("app-modal")?.classList.add("hidden"));
    $("btn-close-fx")?.addEventListener("click", () => {
      if (!fxOpInFlight) $("fx-modal")?.classList.add("hidden");
    });
    $("btn-close-stor-app")?.addEventListener("click", () => $("modal-stor-app")?.classList.add("hidden"));
    $("btn-close-guard-app")?.addEventListener("click", () => $("modal-guard-app")?.classList.add("hidden"));
    $("btn-close-upd-cl")?.addEventListener("click", () => $("update-changelog-modal")?.classList.add("hidden"));
    $("btn-upd-cl-close")?.addEventListener("click", () => $("update-changelog-modal")?.classList.add("hidden"));
    $("btn-upd-cl-go")?.addEventListener("click", () => openUpdateActionModal());
    $("btn-close-upd-act")?.addEventListener("click", () => $("update-action-modal")?.classList.add("hidden"));
    $("btn-upd-info")?.addEventListener("click", () => openUpdateChangelogModal());
    $("btn-upd-action")?.addEventListener("click", () => openUpdateActionModal());
    $("btn-upd-dismiss")?.addEventListener("click", () => {
      if (latestUpdateInfo) setDismissedUpdateVc(latestUpdateInfo.versionCode);
      $("update-banner")?.classList.add("hidden");
    });
    ["btn-upd-download", "btn-upd-release"].forEach((id) => {
      $(id)?.addEventListener("click", function (e) {
        const href = this.getAttribute("href") || "";
        if (HAS_NATIVE && typeof window.FlowNative.openUrl === "function" && href.startsWith("https://")) {
          e.preventDefault();
          openExternalUrlCompat(href);
        }
      });
    });
    if ($("chk-auto-update")) {
      $("chk-auto-update").checked = isAutoUpdateEnabled();
      $("chk-auto-update").addEventListener("change", function () {
        const on = !!this.checked;
        setAutoUpdateEnabled(on);
        showToast(t(on ? "toast.auto_upd_on" : "toast.auto_upd_off"));
      });
    }
    $("btn-check-update")?.addEventListener("click", () => checkAppUpdate(true));
    ["settings-modal", "bypass-modal", "app-modal", "fx-modal", "modal-stor-app", "modal-guard-app", "update-changelog-modal", "update-action-modal"].forEach((id) => {
      $(id)?.addEventListener("click", function (e) {
        if (e.target === this) {
          if (id === "fx-modal" && fxOpInFlight) return;
          this.classList.add("hidden");
        }
      });
    });

    $("ov-cpu-jump")?.addEventListener("click", () => navigateTo("page-perf", "perf-kernel"));

    syncGuardCollapseButtons();
    $("btn-fw-toggle-list")?.addEventListener("click", () => {
      fwListCollapsed = !fwListCollapsed;
      try { localStorage.setItem("fe_fw_col", fwListCollapsed ? "1" : "0"); } catch (e) {}
      syncGuardCollapseButtons();
    });
    $("btn-ac-toggle-list")?.addEventListener("click", () => {
      acListCollapsed = !acListCollapsed;
      try { localStorage.setItem("fe_ac_col", acListCollapsed ? "1" : "0"); } catch (e) {}
      syncGuardCollapseButtons();
    });

    $("btn-theme")?.addEventListener("click", () => {
      const order = ["dark", "light", "auto"];
      const next = order[(order.indexOf(curTheme) + 1) % order.length];
      applyTheme(next);
      showToast(`${t("set.theme")}: ${t("theme." + next)}`);
    });

    bindSeg("lang-seg", "data-lang", (v) => applyLang(v, true));
    bindSeg("theme-seg", "data-th", (v) => applyTheme(v));

    let backupInFlight = false;
    const setBackupBusy = (busy) => {
      if ($("btn-export")) $("btn-export").disabled = busy;
      if ($("btn-import")) $("btn-import").disabled = busy;
    };
    $("btn-export")?.addEventListener("click", async () => {
      if (backupInFlight) return;
      backupInFlight = true;
      setBackupBusy(true);
      try {
        const r = await ctl("export_config");
        const res = $("backup-result");
        if (res) {
          res.className = "result-banner " + (r && r.ok ? "ok" : "err");
          res.innerHTML = r && r.ok
            ? t("bak.exported", { path: escHtml(r.path || ""), keys: r.keys || 0, games: r.games || 0, hib: r.hib_apps ?? r.hibernator ?? 0 })
            : escHtml(t("bak.export_err", { err: r?.err || "unknown" }));
        }
      } finally {
        setBackupBusy(false);
        backupInFlight = false;
      }
    });
    $("btn-import")?.addEventListener("click", async () => {
      if (backupInFlight) return;
      backupInFlight = true;
      setBackupBusy(true);
      try {
        const r = await ctl("import_config");
        const res = $("backup-result");
        if (res) {
          res.className = "result-banner " + (r && r.ok ? "ok" : "err");
          res.innerHTML = r && r.ok
            ? t("bak.imported", { keys: r.restored_keys || 0, games: r.restored_games || 0, hib: r.restored_hib || 0 })
            : escHtml(t((r?.err === "backup_not_found" || r?.err === "missing") ? "bak.import_missing" : "bak.import_err", { err: r?.err || "unknown" }));
        }
        if (r && r.ok) {
          tuningPopulated = false;
          kcalDirty = false;
          gameStateCache = null;
          hibStateCache = null;
          dozeCache = null;
          guardAdbCache = null;
          guardFwCache = null;
          guardAcCache = null;
          anAppsCache = null;
          cleanScanCache = null;
          storBreakCache = null;
          const st = await apiGet("/api/state");
          if (st && st.ok) applyState(st);
        }
      } finally {
        setBackupBusy(false);
        backupInFlight = false;
      }
    });
    $("btn-copy-diag")?.addEventListener("click", async () => {
      const payload = JSON.stringify({
        version: lastStateData?.version || APP_VERSION_STR,
        device: lastStateData?.device,
        sdk: lastStateData?.sdk_int,
        kernel: lastStateData?.kernel_version,
        daemon_pid: lastLiveData?.daemon_pid,
        transport: HAS_NATIVE ? "FlowNative_127.0.0.1" : "KSU_WebUI",
        battery: lastLiveData?.battery,
        perf: lastLiveData?.perf,
        health_checks: lastStateData?.health_checks,
        capabilities: lastStateData?.capabilities,
      }, null, 2);
      const ok = await copyTextCompat(payload);
      showToast(t(ok ? "toast.diag_copied" : "toast.copy_fail"));
    });

    let exportLogInFlight = false;
    $("btn-export-log")?.addEventListener("click", async function () {
      if (exportLogInFlight) return;
      exportLogInFlight = true;
      this.disabled = true;
      this.textContent = t("set.exporting_log");
      try {
        const r = await ctl("export_error_log");
        const box = $("diag-log-result");
        if (box) {
          box.className = "result-banner " + (r && r.ok ? "ok" : "err");
          box.innerHTML = (r && r.ok)
            ? t("diag.log_saved", {
                path: escHtml(r.path || ""),
                sz: fmtBytes(r.bytes || 0),
                dm: Number(r.dmesg_lines || 0),
                lc: Number(r.logcat_lines || 0),
              })
            : escHtml(t("diag.log_err", { err: r?.err || "unknown" }));
        }
        showToast(t(r && r.ok ? "toast.log_exported" : "toast.log_export_fail"));
      } finally {
        this.disabled = false;
        this.textContent = t("set.export_log");
        exportLogInFlight = false;
      }
    });

    window.addEventListener("resize", () => requestAnimationFrame(drawChart));
    window.addEventListener("pagehide", () => {
      alive = false;
      clearTimeout(liveTimer);
      liveTimer = null;
    });
    try {
      const mq = window.matchMedia && window.matchMedia("(prefers-color-scheme: light)");
      if (mq) {
        const onSysTheme = () => { if (curTheme === "auto") applyTheme("auto"); };
        if (typeof mq.addEventListener === "function") mq.addEventListener("change", onSysTheme);
        else if (typeof mq.addListener === "function") mq.addListener(onSysTheme);
      }
    } catch (e) {}
  }

  /* ---- 1 Hz Non-Overlapping Live Loop ---- */
  let liveTimer = null;
  async function liveTick() {
    if (!alive || document.hidden) return;
    if (!isInteracting && !liveInFlight) {
      liveInFlight = true;
      try {
        const lv = await apiGet("/api/live");
        if (lv && lv.ts) renderLive(lv);
      } finally {
        liveInFlight = false;
      }
    }
    if (!alive || document.hidden) return;
    const intervalMs = HAS_NATIVE ? 1000 : 2000;
    clearTimeout(liveTimer);
    liveTimer = setTimeout(liveTick, intervalMs);
  }

  function onAppForegrounded() {
    alive = true;
    clearTimeout(liveTimer);
    liveTick();
    const now = Date.now();
    if (now - lastVisStateRefreshTs > 3000) {
      lastVisStateRefreshTs = now;
      apiGet("/api/state").then((st) => { if (st && st.ok) applyState(st); }).catch(() => {});
    }
  }

  window.addEventListener("pageshow", (e) => {
    if (e.persisted && !document.hidden) onAppForegrounded();
  });

  document.addEventListener("visibilitychange", () => {
    if (document.hidden) {
      clearTimeout(liveTimer);
      liveTimer = null;
    } else {
      onAppForegrounded();
    }
  });

  /* ---- Boot Initialization ---- */
  async function init() {
    let savedTheme = "dark";
    try { savedTheme = localStorage.getItem(CACHE_KEY_THEME) || "dark"; } catch (e) {}
    applyTheme(savedTheme);
    if (!HAS_NATIVE) {
      try {
        const cs = getComputedStyle(document.documentElement);
        const wTop = cs.getPropertyValue("--window-inset-top").trim();
        const wBot = cs.getPropertyValue("--window-inset-bottom").trim();
        if (wTop && wTop !== "0px") document.documentElement.style.setProperty("--sat", wTop);
        if (wBot && wBot !== "0px") document.documentElement.style.setProperty("--sab", wBot);
      } catch (e) {}
    }
    applyLang(i18n.getLang(), false);
    bindUi();

    // Instant cached state hydration (0ms cold start)
    try {
      const cached = JSON.parse(localStorage.getItem(CACHE_KEY_INIT) || "null");
      if (cached && cached.ok) applyState(cached, true);
    } catch (e) {}

    loadAppMeta(false);

    // Live authoritative initial fetch
    const [st, tel] = await Promise.all([apiGet("/api/state"), apiGet("/api/telemetry")]);
    if (tel && (tel.dis || tel.chg)) lastTelData = tel;
    if (st && st.ok) applyState(st);

    let navDone = false;
    if (HAS_NATIVE && typeof window.FlowNative.getInitialTab === "function") {
      try {
        const initRoute = window.FlowNative.getInitialTab();
        if (initRoute) {
          window.__flowNavigate(initRoute);
          navDone = true;
        }
      } catch (e) {}
    }
    if (!navDone) {
      try {
        const rawRt = sessionStorage.getItem("fe_last_route");
        if (rawRt) {
          const parsed = JSON.parse(rawRt);
          if (parsed && parsed.tab && parsed.ts && (Date.now() - Number(parsed.ts) < 15000) && $(parsed.tab)) {
            navigateTo(parsed.tab, parsed.sub || "");
          }
        }
      } catch (e) {}
    }

    liveTick();
    setTimeout(() => { if (alive) checkAppUpdate(false); }, 600);
  }

  init();
})();
