# Flow Engine — Universal Root Performance, Power, Storage & Guard Ecosystem

All-in-one systemless root companion module (`arm64-v8a`, Android 11–17) for **Magisk**, **KernelSU**, **BakaSU**, and **APatch** — natively synced with **[Flow 2.5 Helios](https://github.com/bagaasadit/Flow-Kernel)** on `miatoll`, while automatically discovering hardware interfaces on other Android devices.

---

## Download & OTA Support

* **Latest Release (`v2.5.9`):** [`Flow-Engine-v2.5.9.zip`](https://github.com/bagaasadit/Flow-Engine/releases/download/v2.5.9/Flow-Engine-v2.5.9.zip) (`719,082 bytes`)
  * **SHA-256:** `da11a2d93109c270d4c1dbdad4ec80608da2d39dcdb83b9ac7d714e23eb663c7`
* **OTA Auto-Update:** Built into `module.prop` via `update.json` for direct updates inside Magisk / KernelSU / BakaSU / APatch, paired with a non-intrusive in-app update banner (UI-only, 12h cache, offline-safe).

---

## Compatibility Warning — Do Not Stack Modules

> [!WARNING]
> **Do NOT stack Flow Engine with other performance, charging, thermal, or AIO tweak modules.**
>
> Flow Engine already governs CPU/GPU/I/O tuning, Game Booster, hardware Bypass Charging, Charge Limit/Current, Thermal Charge Guard, Doze/Hibernator, and optional System Adblock. Stacking it alongside other tweak modules (such as **Project Raco**, **Encore**, **ACC**, **Fast Charge mods**, **Thermal Mods**, or similar AIO performance/battery modules) causes sysfs write contention, locked CPU/GPU governors, broken charge-current limits, thermal loop conflicts, and unpredictable stutter or drain.
>
> Likewise, **do not enable Flow Engine's System Adblock at the same time as AdAway or Bindhosts** — both manage `/system/etc/hosts` and will conflict. Keep only one active at a time.

---

## Features at a Glance

| Pillar | What You Actually Get |
|---|---|
| **Battery & Charging Protection** | Hardware Bypass Charging (auto-enabled in games), Charge Limit (`stop` / `resume`), Thermal Cooldown limit, Custom Charging Speed (`mA`), 1 Hz live `mA / W / °C` & steady hardware-grounded ETA graphs, plus Cycle & Battery Health tracking |
| **Deep Sleep & 1-Tap Hibernator** | `CLOCK_BOOTTIME_ALARM`-backed Aggressive Deep Doze, Scheduled Auto-Sleep, Android 17 Battery Saver (`Daily` / `Extreme`), dedicated 1-tap **`Hibernate Now`** Quick Settings tile + headless Homescreen Shortcut |
| **Storage Explorer & 5-Engine Smart Cleaner** | Multi-volume Explorer (Internal + SD Card), real photo/APK thumbnails, Recycle Bin, Disk & App Analyzer, plus native AppCleaner, CorpseFinder, SystemCleaner, safe byte-exact Deduplicator, and Unused Apps cleaner |
| **System Guard (`OFF` by Default)** | Dual-Mode System Adblock (**Private DNS** default `dns.adguard-dns.com` + banking-safe **Local Hosts** via SUSFS/umount + StevenBlack + whitelist), Per-App Wi-Fi & Cellular Firewall (`iptables`, zero VPN slot used), and App Control (`BOOT_COMPLETED` blocker, `AppOps`, safe Debloater) |
| **Gaming, Performance & Display** | Game Booster (per-app profiles, render downscale, low-latency gaming network, failsafe Thermal Unlock), live CPU & Memory Inspector, F2FS Smart GC, KCAL presets, Animation Scale slider (`0.00x–1.50x`), and runtime fabricated Scroll/Touch overlays (zero `/product/overlay` files) |
| **Privacy-First & Zero-Trace** | Adaptive + Themed Icons, `Dark / Light / Auto`, `EN / ID`, Root Manager WebUI; requests **only `INTERNET`** (`127.0.0.1` loopback IPC + opt-out in-app update check via `raw.githubusercontent.com` on UI open, 12h cache, disableable in Settings) & **`POST_NOTIFICATIONS`**, zero storage permission, leaves kernel defaults untouched unless Custom, clean zero-trace uninstall |

---

## Core Architecture & Features (`v2.5.9`)

1. **Zero-Root Companion App (`Flow` / `com.flow.app`), Adaptive Icons & 6 Quick Settings Tiles**
   * Automatically installs `com.flow.app` (`Flow`) on `user 0` with full-bleed Android Adaptive Icons (plus Android 13–17 `<monochrome>` Themed Icons) and zero `/system` or `/product` mount footprint (`SKIPMOUNT=true`).
   * Requests **only `INTERNET` and `POST_NOTIFICATIONS`**: `INTERNET` is used for `127.0.0.1` loopback IPC (authenticated with a per-boot 256-bit token) plus the opt-out in-app update check (`raw.githubusercontent.com` on UI open, 12h cache, disableable in Settings); `POST_NOTIFICATIONS` powers Android 13+ notification alerts with split customizable channels — zero storage permissions required.
   * Also accessible directly inside KernelSU / BakaSU / Magisk WebUI.
   * Quick Settings Tiles: **Bypass Charging**, **Battery Saver**, **Scroll Feel**, **Hibernator**, **Hibernate Now** (1-tap action tile), and **Game Booster**, plus a headless 1-tap **`Hibernate Now`** App Shortcut / Homescreen pin.
2. **Power & 1 Hz Live Battery Intelligence**
   * Live current (`mA`), power (`W`), temperature (`CPU` / `Battery` / `Skin`), and hardware-grounded steady ETA (coulomb-counter + slow EMA) graphs with automatic **Charging / Discharging auto-switch** on USB plug and unplug.
   * Adaptive Hardware Bypass Charging (auto-activates during games if enabled), configurable Charge Limit (`stop` / `resume`), Thermal Cooldown limit, Custom Charging Speed (`mA`), Android 17 Battery Saver policy (`Daily` Adaptive / `Extreme`), `CLOCK_BOOTTIME_ALARM`-backed Deep Sleep Doze / Scheduled Auto-Sleep / Hibernator timers, and persistent Cycle (`>= 10%` unplug reset) / Charge / Health history logs.
3. **Storage & File Explorer (`Browse` / `Analyze` / `Clean`)**
   * Donut gauge summary with **Local** (Internal Storage, removable SD Card auto-detection, Downloads, Apps, Recycle Bin with inline ON/OFF toggle) and **Library** (Images, Audio, Videos, Documents, New Files, APKs, Archives) views.
   * Built-in real photo thumbnails and APK icon previews (`FlowAppMeta`), private `FlowFileProvider` native file opening, Action Sheet (`Install APK`, `Open` / `Open with App`, `Open Folder`, `Rename`, `Delete`) across Browse & Analyze, and root APK installer.
   * **Analyze:** Proportional folder/file size bars with drill-down, **Apps** breakdown (live native C on-disk scan via `/data/system/packages.list` & `pm list packages -f` — Open Data Folder, Clear Cache, Freeze/Unfreeze, Force Stop, Export APK), and **Large Files (`>= 10 MB`)**.
   * **Smart Cleaner (5 Engines + Optional Auto-Clean):** Native in-daemon execution with concurrency lock covering real on-disk AppCleaner caches (matching clean targets 1:1), CorpseFinder orphaned folders, multi-volume SystemCleaner junk (`.tmp`, `.temp`, thumbnails, crash dumps — preserving personal `.bak` backups), safe opt-in byte-exact Deduplicator (user media/docs/archives/APKs with explicit `KEEP` / `DUPLICATE` full paths, preserving originals & game/emulator assets), Unused Apps (`>= 30d`), and scheduled auto-clean while idle charging (default `OFF`).
4. **System Guard (`System > Guard`, All Blockers Default `OFF`)**
   * **Dual-Mode System Adblock:** Defaults to **Private DNS** (`dns.adguard-dns.com`, with AdGuard / Mullvad / ControlD presets and validated custom hostname support, zero mount footprint), plus optional **Local Hosts** filtering for `/system/etc/hosts` — uses zero-mount SUSFS `open_redirect` (with daemon inode-pinning against icache eviction, via `ksu_susfs` or integrated `ksud susfs`, UID scheme `1` for `netd` via `/data/misc/net/hosts_cache`, zero `/proc/self/mountinfo` entry) when `CONFIG_KSU_SUSFS_OPEN_REDIRECT` is available, with staged `/data/misc/net/hosts_cache` + live `ksud kernel umount` & persistent `ksud umount-config` (`MNT_DETACH`) fallback on non-SUSFS root, built-in starter hosts, online StevenBlack hosts update, and custom domain whitelist.
   * **Per-App Firewall:** Blocks Wi-Fi and Cellular (`iptables` / `ip6tables` `flow_fw` chain) per package without occupying Android's VPN slot.
   * **App Control:** Toggle `BOOT_COMPLETED` receivers, manage `AppOps` (`RUN_ANY_IN_BACKGROUND`, `READ_CLIPBOARD`, `LOCATION`, `WAKE_LOCK`), and safely freeze/disable bloatware with core system package protection.
5. **Performance, Memory Inspector, Display & AOSP Physics**
   * Overview **Realtime CPU Load Monitor** (1s SVG waveform & per-core MHz), Live Memory Inspector (`Foreground` / `Service` / `Cached` / `Paused (OS)` cgroup freezer / `Frozen`), Game Booster (per-app profiles, resolution downscale, Gaming Network Low-Latency, opt-in Thermal Unlock with failsafe), F2FS Smart GC (1-Tap Maintenance & optional idle-charging GC), Hibernator & Doze Whitelist, Kernel tuning (`FKM` / GPU / I/O / TCP) that leaves Flow kernel defaults untouched unless set to Custom, calibrated KCAL presets, custom Animation Scale (`1.0x | 0.75x | 0.5x | 0.25x | Off` + `0.00x – 1.50x` slider), and runtime fabricated AOSP Scroll/Touch overlays (Android 12+, zero `/product/overlay` APKs).
   * Monochrome **Flow-X × NexUX** Companion UI (`Dark` default / `Light` / `Auto`), bilingual **English / Bahasa Indonesia** localization, on-demand sanitized **`Export Error Log`** (`/sdcard/Download/Flow-Engine-Logs-*.txt`, zero background disk logging), and full JSON config backup/restore.

---

## Installation & Uninstallation

1. Download [`Flow-Engine-v2.5.9.zip`](https://github.com/bagaasadit/Flow-Engine/releases/download/v2.5.9/Flow-Engine-v2.5.9.zip).
2. Flash in **Magisk**, **KernelSU**, **BakaSU**, or **APatch** and **Reboot** once.
3. Open the **Flow** app from your launcher (or via your root manager WebUI).
4. **Clean Uninstall:** Removing the module cleanly restores charging nodes, resets F2FS `gc_urgent` and Game Booster thermal/network state, restores saved `private_dns_snap.conf` Private DNS settings, cleans up `/system/etc/hosts` adblock redirect/mount & `ksud umount-config`, deletes `flow_fw` `iptables`/`ip6tables` chains, unregisters fabricated overlays and legacy RROs, and removes `com.flow.app` (plus any legacy `com.flow.monitor.ui`) on reboot.

---

## Building from Source

Requires Android Termux toolchain (`clang`, `ecj`, `dx`, `aapt2`, `python3`) and device framework resources:

```sh
python3 build_zip.py
```

`build_zip.py` compiles `bin/flow_engined`, `bin/flow_notify.dex`, builds & APK-v2-signs `app/Flow.apk` (auto-generating local signing keys under `tools/keys/` on first run), lints shell scripts with `sh -n`, verifies zero `/system` or `/product` ZIP entries, and packages `Flow-Engine-<version>.zip`.
