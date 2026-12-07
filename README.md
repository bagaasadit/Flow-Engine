# Flow Engine — Universal Root Performance, Power, Storage & Guard Ecosystem

All-in-one systemless root companion module (`arm64-v8a`, Android 11–17) for **Magisk**, **KernelSU**, **BakaSU**, and **APatch** — natively synced with **[Flow X](https://github.com/bagaasadit/Flow-X)** on `miatoll`, while automatically discovering hardware interfaces on other Android devices.

---

## Download & OTA Support

* **Latest Release (`v2.5.3`):** [`Flow-Engine-v2.5.3.zip`](https://github.com/bagaasadit/Flow-Engine/releases/download/v2.5.3/Flow-Engine-v2.5.3.zip) (`509,170 bytes`)
  * **SHA-256:** `4a56783fccb66f71e4c89ed511397b3cd1748fb4449c8b5715120d4773f88597`
* **OTA Auto-Update:** Built into `module.prop` via `update.json` for direct updates inside Magisk / KernelSU / BakaSU / APatch.

---

## Core Architecture & Features (`v2.5.3`)

1. **Zero-Root Companion App & 5 Quick Settings Tiles**
   * Automatically installs `com.flow.monitor.ui` without touching `/system` partitions.
   * Requests **only `INTERNET` and `POST_NOTIFICATIONS`** (Android 13+ notification alerts with split customizable channels) to talk over `127.0.0.1` loopback IPC authenticated with a per-boot 256-bit token — zero storage permissions required.
   * Also accessible directly inside KernelSU / BakaSU / Magisk WebUI.
   * Quick Settings Tiles: **Bypass Charging**, **Battery Saver**, **AOSP Physics**, **Hibernator**, and **Game Booster**.
2. **Power & 1 Hz Live Battery Intelligence**
   * Live current (`mA`), power (`W`), temperature (`CPU` / `Battery` / `Skin`), and ETA graphs with automatic **Charging / Discharging auto-switch** on USB plug and unplug.
   * Adaptive Hardware Bypass Charging (auto-activates during games if enabled), configurable Charge Limit (`stop` / `resume`), Thermal Cooldown limit, Custom Charging Speed (`mA`), Battery Saver (`Daily` / `Extreme`), Scheduled Auto-Sleep, and persistent Cycle / Charge / Health history logs.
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
   * Live Memory Inspector (`Foreground` / `Service` / `Cached` / `Paused (OS)` cgroup freezer / `Frozen`), Game Booster (per-app profiles & resolution downscale), Flow Hibernator & Doze Whitelist, Kernel tuning (`FKM` / GPU / I/O / TCP) that leaves Flow kernel defaults untouched unless set to Custom, calibrated KCAL presets, custom Animation Scale (`1.0x | 0.75x | 0.5x | 0.25x | Off` + `0.00x – 1.50x` slider), and AOSP Scroll/Touch RRO overlays.
   * Bilingual **English / Bahasa Indonesia** UI, **Auto / Dark / Light** Material You themes, and full JSON config backup/restore.

---

## Installation & Uninstallation

1. Download [`Flow-Engine-v2.5.3.zip`](https://github.com/bagaasadit/Flow-Engine/releases/download/v2.5.3/Flow-Engine-v2.5.3.zip).
2. Flash in **Magisk**, **KernelSU**, **BakaSU**, or **APatch** and **Reboot** once.
3. Open the **Flow Engine** app from your launcher (or via your root manager WebUI).
4. **Clean Uninstall:** Removing the module cleanly restores charging nodes, unmounts `/system/etc/hosts`, deletes `flow_fw` `iptables`/`ip6tables` chains, resets ROM settings/overlays, and removes the Companion App on reboot.

---

## Building from Source

Requires Android Termux toolchain (`clang`, `ecj`, `dx`, `aapt2`, `python3`) and device framework resources:

```sh
python3 build_zip.py
```

`build_zip.py` compiles `bin/flow_engined`, `bin/flow_notify.dex`, builds & APK-v2-signs `app/FlowEngine.apk` (auto-generating local signing keys under `tools/keys/` on first run), lints shell scripts with `sh -n`, and packages `Flow-Engine-<version>.zip`.
