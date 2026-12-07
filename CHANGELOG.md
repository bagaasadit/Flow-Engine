# Changelog

## v2.5.3
- **Power, Charging & Notifications (`flow_engined.c`, `flow_ctl.sh`, `FlowAlertReceiver.java`):**
  - Fixed Battery Health Tracker charge integration regression by updating `above_peak` current accumulation when capacity remains equal to peak at equal or higher `charge_counter`.
  - Added `/sys/class/qcom-battery/restrict_chg` + `restrict_cur` (`qcom_restrict`) priority backend with strict `stat` write-permission checks so Charge Current Limit (`4.5A / 3.0A / 1.5A`) functions accurately when `constant_charge_current_max` is read-only.
  - Added Thermal Charge Guard notification trigger/clear with 3°C hysteresis, eliminated double Limit Reached + Bypass notifications, routed `bypass`, `saver`, and `thermal_guard` alerts through `FlowAlertReceiver` with distinct vector icons (`ic_notif_bypass`, `ic_notif_saver`, `ic_notif_thermal_guard`), added full `ui_lang` localization (`EN`/`ID`), and removed `(0 mA)` and `"Safe to unplug"` / `"Aman dicabut"` copy.
- **Storage, ROM Tweaks & System Integrity (`flow_engined.c`, `flow_ctl.sh`, `customize.sh`, `uninstall.sh`):**
  - Replaced stale `dumpsys diskstats` in **Storage > Analyze > Apps** with a bounded native C `openat`/`fstatat` scan of live installed packages (`/data/system/packages.list` + `pm list packages -f`), eliminating phantom Play Store sizes and uninstalled entries.
  - Synchronized `disable_blurs`, `anim_scale`, and `mobile_data_always_on` from live Android settings on install, boot, and WebUI foreground resume without overwriting user ROM preferences; ignored `FallbackHome` (`com.android.settings`) when shielding the real launcher (`memory.low`).
  - Added `android:category="com.flow.engine.category.scroll"` to scroll RRO overlays (`build_rro.py`) and switched `apply_scroll_overlay` / `apply_touch_overlay` to synchronous atomic `enable-exclusive --category` activation without the 6s pending delay.
- **Game Booster, QS Tiles & WebUI (`FlowAppMeta.java`, `index.html`, `style.css`, `app.js`, `i18n.js`):**
  - Classified real Android games (`CATEGORY_GAME` / `FLAG_IS_GAME` -> `game_pkgs.txt`), hid render scaling dropdowns on non-game apps, added `not_a_game` error feedback plus Unity scaling restart caveat, and aligned QS tile labels (`BypassTileService`, `PhysicsTileService`, `GameBoosterTileService`, `BaseFlowTileService`).
  - Added custom Material You range sliders, synced Charge Limit Stop/Resume horizontal tracks with `−`/`+` stepper buttons (`Stop >= 50%`, `Resume <= Stop - 2%`), `fe_last_route` preservation across RRO Activity recreation, About credits (`bagaasadit` + clickable GitHub profile & repository links), and a full EN/ID WebUI copy cleanup.

## v2.5.2
- **Smart Cleaner Real On-Disk Accuracy (`flow_engined.c`, `app.js`):** Replaced stale Android `diskstats` estimates in AppCleaner with live recursive disk scanning (`scan_real_app_caches_native`) synchronized 1:1 with `native_clear_app_cache()` (including `!is_run` `code_cache` and multi-volume `Android/data` scanning/cleaning), ensuring header pill & button (`safe_reclaim_bytes` = `cache + system`) match **`Clean Safe Junk`** byte-for-byte and drop cleanly to `0 B` after cleaning.
- **Deduplicator Whitelist & Clarity:** Restricted Deduplicator candidates to safe user media/document/archive/APK extensions while skipping game/emulator/backup directories (`Joiplay`, `renpy`, `PPSSPP`, `RetroArch`, backups, etc.), switched duplicate copy checkboxes to opt-in (unchecked by default), and redesigned groups with distinct **`KEEP`** / **`DUPLICATE`** badges and full wrapped file paths so originals vs copies are unmistakable.
- **Companion Temp Cache Cleanup (`MainActivity.java`, `flow_engined.c`):** Added automatic pruning of `cache/open` temporary opens in `MainActivity.onCreate()` / `openFile()` (retaining at most 2 recent / <15m copies) and in `native_clean_all_safe()` (>10m entries), eliminating multi-hundred-MB buildup from external file opens.

## v2.5.1
- **Smart Cleaner Lock & Native Execution:** Replaced subshell clean pipelines with bounded native C operations inside `flow_engined` (`<2s` completion) with mutex + HTTP `409 clean_in_progress` gating, empty `"pkgs": []` safe guard, WebUI button locking (`Cleaning...` progress + partial-completion reporting), and orphan-safe execution.
- **Practical Storage & APK UX (`#fx-modal` Action Sheet):** Tapping `.apk` anywhere, any file in **Analyze > Main Storage / Large Files**, or `⋯` / long-press on Browse rows now opens a full Action Sheet (`Install APK`, `Open` / `Open with App`, `Open Folder`, `Rename`, `Delete`) supporting both `Browse` and `Analyze` refreshes; split bundles (`.xapk`/`.apks`/`.apkm`) open via `Open with App` and root APK installs stream reliably across `/data/local/tmp` fallback.
- **Memory Inspector (`Paused (OS)` Clarification):** Distinguished Android OS Cached App Freezer (`凍結` / `cgroup.freeze == 1`) as **`Paused (OS)` / `Dijeda OS`** (included under `Cached`, showing `Freeze` for user apps instead of misleading `Unfreeze`), appended `:suffix` for multi-process services (e.g. `:screenshot`), and sped up 30s cached `pm -3` user-app classification.
- **Companion App, Daemon & IPC Hardening:** Eliminated C/HTTP UAF, buffer, integer-truncation, and multi-thread races (`g_heavy_ctl_mu`, `g_state_gen`, bounded process-group `SIGKILL` timeouts, 8 MB capture caps, newest-512 Trash ring), added `WindowInsets` IME handling, unique per-launch `FileProvider` cleanup, dynamic `home_launcher`/`ime_pkg` refresh, KSU WebUI single-Back exit, `pageshow`/`visibilitychange` sync, and atomic staging firewall/adblock/config guards (`iptables-restore --noflush`, `nsenter -t 1 -m --`, `/proc/1/mounts`, SDK 33 downscale fix).

## v2.5.0
- **Notification Routing (`FlowAlertReceiver` & `FlowNotify` v2):** Routed Charge Limit, Battery Full, and Overheat alerts through the Companion App (`com.flow.monitor.ui`) with auto-granted `POST_NOTIFICATIONS` and split channels (`flow_charge_alerts`, `flow_temp_alerts`) so notification sounds and ringtones are customizable per category, falling back cleanly to `FlowNotify` v2 when needed.
- **P0 Safety & Security Hardening:** Fixed empty-directory pruning in `auto_clean_run()`, expanded protected package safeguards across App Control and Hibernator (`is_debloat_protected`, `is_hib_protected`), hardened IPC/path validation in `MainActivity` and `FlowFileProvider` (multi-segment safe resolution + `mime_type`), and set `0600` permissions on local build signing keys.
- **Native Daemon & Controller (`flow_engined.c`, `flow_ctl.sh`):** Normalized mAh units and calibrated 5-sample hardware caps in battery tracking, bounded thermal sensor reads and writable current-limit probing, added 45s/120s exec timeouts (`poll` + `SIGKILL`), protected deduplicator hardlinks and original files (`keep` oldest), moved firewall/adblock updates to atomic staging chains (`flow_fw_new`, `nsenter`), and hardened `export_config`/`import_config` parsing.
- **WebUI Telemetry & Top App Drain Parity:** Fixed centi-watt (`/100`) and deci-°C (`/10`) chart scaling with Y/X axis ticks and gradient fills, restored `v2.1.1` Top App Drain cards (`Foreground {dur}`, launches, `pct_hr`, BG/Service + FGS + data bytes, `Launches` sort, 12-field `#app-modal`), synced live health calibration & compat-mode checks, added `Auto` theme with system listener + 2%-gap Charge Limit clamping, and cleaned deduplicator double-counting.
- **Companion App, EXIF & Build Pipeline:** Eliminated `ecj` compiler warnings (`FlowAlertReceiver`, `MainActivity` API 30+ `WindowInsetsController` / API 33+ `OnBackInvokedCallback`), added `0.8s` QS tile snapshot caching with toggle revert on failure, added EXIF orientation rotation in `FlowAppMeta.doThumb()` and aspect-ratio icon centering, aligned `.png`/`classes.dex`/`resources.arsc` as `ZIP_STORED` in APK builds, and unified version parity checks across `tools/build_app.py` and `build_zip.py`.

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
