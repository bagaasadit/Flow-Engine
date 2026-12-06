# Changelog

## v2.4.2
- **Tweaks (`Animation Scale`):** Added **`0.25x`** quick preset pill (`1.0x | 0.75x | 0.5x | 0.25x | Off`) and a fine-grained **custom Animation Scale slider (`0.00x – 1.50x`, step `0.05`)** supporting values like `0.20x` across `window_animation_scale`, `transition_animation_scale`, and `animator_duration_scale` with reboot persistence.
- **Backend (`flow_ctl.sh`):** Added POSIX/`mksh`-safe `norm_anim_scale()` validation (`0.00`–`1.50`, max 2 decimal places) in `set_conf` and config import.

## v2.4.1
- **Fix (WebUI Guard / Analyze / Cleaner):** Replace missing `makeAppIconHtml` references with `renderAppAvatarHtml` so Firewall (apps), App Control, Analyze > Apps, and Smart Cleaner lists render immediately.
- **Fix (WebUI Layout):** Fix `.subtab-bar` column sizing so all 4 System tabs (`Hibernator | Doze | Tweaks | Guard`) sit cleanly on a single row; fix `.cx-an-row > :not(.cx-an-bar)` z-index stacking in Analyze > Main Storage and display `%` size share per item.
- **Safety & Performance:**
  - Protect personal `.bak` backups in both Smart Cleaner (`flow_engined`) and Auto-Clean (`flow_ctl.sh`).
  - Speed up `/api/clean/scan` (~5x faster: bounded directory walk budget, 64 KB min duplicate threshold, head/mid/tail quick FNV-1a sampling, largest-first duplicate sorting keeping the newest copy).
  - Replace O(N^2) awk loops in `firewall_state` (~0.26s) and `appctrl_state` (~0.35s) with `LC_ALL=C sort`.
  - Fix toggle status race on Adblock/Firewall switches and improve search placeholders / error messages.

## v2.4.0
- **Power Live Telemetry:** Automatic Charging <-> Discharging mode switch when plugging/unplugging USB.
- **Storage & File Explorer Overhaul:** Cx-style Donut overview, multi-volume Local + Library tabs, inline Recycle Bin toggle + Restore/Empty Bin, 96px photo thumbnails & APK icons, private `FlowFileProvider` file open + root APK install, Analyze visual bars & App storage actions, and Large Files (`>= 10 MB`).
- **Smart Cleaner (5 Engines):** AppCleaner, CorpseFinder, SystemCleaner, byte-exact Deduplicator, Unused Apps (`>= 30d`), and optional Scheduled Auto-Clean (`OFF` by default).
- **System > Guard:** 1-Tap System Adblock (`/system/etc/hosts` bind mount + StevenBlack update + whitelist), Per-App Firewall (`iptables`/`ip6tables`, Wi-Fi & Cellular toggles), and App Control (`BOOT_COMPLETED` blocker, AppOps, protected Debloater) — all blockers `OFF` by default.

## v2.3.0
- Initial public Companion App architecture (`com.flow.monitor.ui`) over token-authenticated `127.0.0.1` loopback IPC, 5 Quick Settings Tiles, 1 Hz live telemetry, Memory Inspector, Storage Explorer, Flow Hibernator, Adaptive Bypass Charging, Battery Saver, and RRO Physics.
