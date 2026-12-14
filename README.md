# Flow Engine — Universal Root Performance, Power, Storage & Guard Ecosystem

All-in-one systemless root companion module (`arm64-v8a`, Android 11–17) for **Magisk**, **KernelSU**, **BakaSU**, and **APatch** — natively synced with **[Flow 2.0 Aphelion](https://github.com/bagaasadit/Flow-Kernel)** on `miatoll`, while automatically discovering hardware interfaces on other Android devices.

---

## Download & OTA Support

* **Latest Release (`v2.5.6`):** [`Flow-Engine-v2.5.6.zip`](https://github.com/bagaasadit/Flow-Engine/releases/download/v2.5.6/Flow-Engine-v2.5.6.zip) (`692,311 bytes`)
  * **SHA-256:** `a987878a7835b2a7a02d80797f8d2fee5a27226bfd8ce886d41445d0400ce5c7`
* **OTA Auto-Update:** Built into `module.prop` via `update.json` for direct updates inside Magisk / KernelSU / BakaSU / APatch.

---

## Why Install Flow Engine? (Features at a Glance)

Replace 6+ bloated root apps with a **single lightweight native C daemon** (`~3 MB` RAM, `< 0.5%` idle CPU), a **zero-root Companion App**, and **6 Quick Settings tiles** — with automatic hardware discovery on any `arm64-v8a` Android 11–17 device:

| Pillar | What You Actually Get |
|---|---|
| **Battery & Charging Protection** | Hardware Bypass Charging (auto-enabled in games), Charge Limit (`stop` / `resume`), Thermal Cooldown limit, Custom Charging Speed (`mA`), 1 Hz live `mA / W / °C` & steady hardware-grounded ETA graphs, plus Cycle & Battery Health tracking |
| **Deep Sleep & 1-Tap Hibernator** | `CLOCK_BOOTTIME_ALARM`-backed Aggressive Deep Doze, Scheduled Auto-Sleep, Android 17 Battery Saver (`Daily` / `Extreme`), dedicated 1-tap **`Hibernate Now`** Quick Settings tile + headless Homescreen Shortcut |
| **Storage Explorer & 5-Engine Smart Cleaner** | Multi-volume Explorer (Internal + SD Card), real photo/APK thumbnails, Recycle Bin, Disk & App Analyzer, plus native AppCleaner, CorpseFinder, SystemCleaner, safe byte-exact Deduplicator, and Unused Apps cleaner |
| **System Guard (`OFF` by Default)** | 1-Tap System Adblock (`/system/etc/hosts` + StevenBlack + whitelist), Per-App Wi-Fi & Cellular Firewall (`iptables`, zero VPN slot used), and App Control (`BOOT_COMPLETED` blocker, `AppOps`, safe Debloater) |
| **Gaming, Performance & Display** | Game Booster (per-app profiles, render downscale, low-latency gaming network, failsafe Thermal Unlock), live CPU & Memory Inspector, F2FS Smart GC, KCAL presets, Animation Scale slider (`0.00x–1.50x`), and AOSP Scroll/Touch RRO overlays |
| **Privacy-First & Zero-Trace** | Adaptive + Themed Icons, `Dark / Light / Auto`, `EN / ID`, Root Manager WebUI; requests **only `INTERNET` & `POST_NOTIFICATIONS`** via `127.0.0.1` loopback IPC, zero storage permission, leaves kernel defaults untouched unless Custom, clean zero-trace uninstall |

---

## Core Architecture & Features (`v2.5.6`)

1. **Zero-Root Companion App, Adaptive Icons & 6 Quick Settings Tiles**
   * Automatically installs `com.flow.monitor.ui` with full-bleed Android Adaptive Icons (plus Android 13–17 `<monochrome>` Themed Icons) without touching `/system` partitions.
   * Requests **only `INTERNET` and `POST_NOTIFICATIONS`** (Android 13+ notification alerts with split customizable channels) to talk over `127.0.0.1` loopback IPC authenticated with a per-boot 256-bit token — zero storage permissions required.
   * Also accessible directly inside KernelSU / BakaSU / Magisk WebUI.
   * Quick Settings Tiles: **Bypass Charging**, **Battery Saver**, **AOSP Physics**, **Hibernator**, **Hibernate Now** (1-tap action tile), and **Game Booster**, plus a headless 1-tap **`Hibernate Now`** App Shortcut / Homescreen pin.
2. **Power & 1 Hz Live Battery Intelligence**
   * Live current (`mA`), power (`W`), temperature (`CPU` / `Battery` / `Skin`), and hardware-grounded steady ETA (coulomb-counter + slow EMA) graphs with automatic **Charging / Discharging auto-switch** on USB plug and unplug.
   * Adaptive Hardware Bypass Charging (auto-activates during games if enabled), configurable Charge Limit (`stop` / `resume`), Thermal Cooldown limit, Custom Charging Speed (`mA`), Android 17 Battery Saver policy (`Daily` Adaptive / `Extreme`), `CLOCK_BOOTTIME_ALARM`-backed Deep Sleep Doze / Scheduled Auto-Sleep / Hibernator timers, and persistent Cycle (`>= 10%` unplug reset) / Charge / Health history logs.
3. **Storage & File Explorer (`Browse` / `Analyze` / `Clean`)**
   * Donut gauge summary with **Local** (Internal Storage, removable SD Card auto-detection, Downloads, Apps, Recycle Bin with inline ON/OFF toggle) and **Library** (Images, Audio, Videos, Documents, New Files, APKs, Archives) views.
   * Built-in real photo thumbnails and APK icon previews (`FlowAppMeta`), private `FlowFileProvider` native file opening, Action Sheet (`Install APK`, `Open` / `Open with App`, `Open Folder`, `Rename`, `Delete`) across Browse & Analyze, and root APK installer.
   * **Analyze:** Proportional folder/file size bars with drill-down, **Apps** breakdown (live native C on-disk scan via `/data/system/packages.list` & `pm list packages -f` — Open Data Folder, Clear Cache, Freeze/Unfreeze, Force Stop, Export APK), and **Large Files (`>= 10 MB`)**.
   * **Smart Cleaner (5 Engines + Optional Auto-Clean):** Native in-daemon execution with concurrency lock covering real on-disk AppCleaner caches (matching clean targets 1:1), CorpseFinder orphaned folders, multi-volume SystemCleaner junk (`.tmp`, `.temp`, thumbnails, crash dumps — preserving personal `.bak` backups), safe opt-in byte-exact Deduplicator (user media/docs/archives/APKs with explicit `KEEP` / `DUPLICATE` full paths, preserving originals & game/emulator assets), Unused Apps (`>= 30d`), and scheduled auto-clean while idle charging (default `OFF`).
4. **System Guard (`System > Guard`, All Blockers Default `OFF`)**
   * **1-Tap System Adblock:** Bind-mounts filtered `/data/adb/flow_engine/adblock/hosts` onto `/system/etc/hosts` with built-in starter hosts, online StevenBlack hosts update, and custom domain whitelist.
   * **Per-App Firewall:** Blocks Wi-Fi and Cellular (`iptables` / `ip6tables` `flow_fw` chain) per package without occupying Android's VPN slot.
   * **App Control:** Toggle `BOOT_COMPLETED` receivers, manage `AppOps` (`RUN_ANY_IN_BACKGROUND`, `READ_CLIPBOARD`, `LOCATION`, `WAKE_LOCK`), and safely freeze/disable bloatware with core system package protection.
5. **Performance, Memory Inspector, Display & AOSP Physics**
   * Overview **Realtime CPU Load Monitor** (1s SVG waveform & per-core MHz), Live Memory Inspector (`Foreground` / `Service` / `Cached` / `Paused (OS)` cgroup freezer / `Frozen`), Game Booster (per-app profiles, resolution downscale, Gaming Network Low-Latency, opt-in Thermal Unlock with failsafe), F2FS Smart GC (1-Tap Maintenance & optional idle-charging GC), Flow Hibernator & Doze Whitelist, Kernel tuning (`FKM` / GPU / I/O / TCP) that leaves Flow kernel defaults untouched unless set to Custom, calibrated KCAL presets, custom Animation Scale (`1.0x | 0.75x | 0.5x | 0.25x | Off` + `0.00x – 1.50x` slider), and AOSP Scroll/Touch RRO overlays.
   * Monochrome **Flow-X × NexUX** Companion UI (`Dark` default / `Light` / `Auto`), bilingual **English / Bahasa Indonesia** localization, and full JSON config backup/restore.

---

## Installation & Uninstallation

1. Download [`Flow-Engine-v2.5.6.zip`](https://github.com/bagaasadit/Flow-Engine/releases/download/v2.5.6/Flow-Engine-v2.5.6.zip).
2. Flash in **Magisk**, **KernelSU**, **BakaSU**, or **APatch** and **Reboot** once.
3. Open the **Flow Engine** app from your launcher (or via your root manager WebUI).
4. **Clean Uninstall:** Removing the module cleanly restores charging nodes, resets F2FS `gc_urgent` and Game Booster thermal/network state, unmounts `/system/etc/hosts`, deletes `flow_fw` `iptables`/`ip6tables` chains, resets ROM settings/overlays, and removes the Companion App on reboot.

---

## Building from Source

Requires Android Termux toolchain (`clang`, `ecj`, `dx`, `aapt2`, `python3`) and device framework resources:

```sh
python3 build_zip.py
```

`build_zip.py` compiles `bin/flow_engined`, `bin/flow_notify.dex`, builds & APK-v2-signs `app/FlowEngine.apk` (auto-generating local signing keys under `tools/keys/` on first run), lints shell scripts with `sh -n`, and packages `Flow-Engine-<version>.zip`.
