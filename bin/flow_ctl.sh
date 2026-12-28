#!/system/bin/sh
# Flow Engine Control CLI — invoked by WebUI (ksu.exec), service.sh, and action.sh

export PATH="/system/bin:/vendor/bin:/system/xbin:/data/adb/ksu/bin:/data/adb/ap/bin:/data/adb/magisk:${PATH}"
umask 022
if ! command -v awk >/dev/null 2>&1; then
    for _bb in /data/adb/ksu/bin/busybox /data/adb/ap/bin/busybox /data/adb/magisk/busybox /system/xbin/busybox; do
        if [ -x "$_bb" ]; then
            awk() { "$_bb" awk "$@"; }
            break
        fi
    done
fi

SCRIPT_DIR="${0%/*}"
MODDIR="$(cd "$SCRIPT_DIR/.." 2>/dev/null && pwd)"
[ -n "$MODDIR" ] || MODDIR="/data/adb/modules/flow_engine"
SYS_PS="/system/bin/ps"
[ -x "$SYS_PS" ] || SYS_PS="ps"

DATA_ROOT="/data/adb/flow_engine"
CONF="$DATA_ROOT/config.conf"
GLIST="$DATA_ROOT/gamelist.txt"
HIBLIST="$DATA_ROOT/hibernatelist.txt"
DATA_DIR="$DATA_ROOT/data"
RUN_DIR="$DATA_ROOT/run"
RT_DIR="/dev/.flow_engine_rt"
LIVE_JSON="$RT_DIR/live.json"
LEGACY_LIVE_JSON="$DATA_DIR/live.json"
PENDING_OV="$RUN_DIR/pending_overlay"
FULL_ONCE="$RUN_DIR/charge_full_once"
ROOT_MGR_CACHE="$RUN_DIR/root_mgr.cache"
HIB_LAST="$RUN_DIR/hib_last.txt"
CLEAN_LAST="$RUN_DIR/clean_last.txt"
THUMBS_DIR="$RUN_DIR/thumbs"
FW_RULES="$DATA_ROOT/firewall_rules.tsv"
ADB_DIR="$DATA_ROOT/adblock"
ADB_BASE="$ADB_DIR/base.hosts"
ADB_WL="$ADB_DIR/whitelist.txt"
ADB_HOSTS="$ADB_DIR/hosts"
ADB_META="$ADB_DIR/meta.txt"
ADB_DNS_SNAP="$ADB_DIR/private_dns_snap.conf"
ADB_UMOUNT_MARK="$ADB_DIR/umount_managed"
ADB_KUMOUNT_MARK="$RT_DIR/adblock_kumount.managed"
ADB_LIVE_DIR="/data/misc/net"
ADB_LIVE_HOSTS="$ADB_LIVE_DIR/hosts_cache"
ADB_SUSFS_MARK="$RT_DIR/adblock_susfs.active"
ADB_SUSFS_REG="$RT_DIR/adblock_susfs.registered"
AUTOSTART_LIST="$DATA_ROOT/autostart_blocked.list"
APP_LABELS_JSON="$RUN_DIR/app_labels.json"
GAME_PKGS_FILE="$RUN_DIR/game_pkgs.txt"
PKG_META_STAMP="$RUN_DIR/packages_meta.stamp"
APP_ICONS_DIR="$RUN_DIR/icons"
SAVER_SNAP="$RUN_DIR/saver_snap.conf"
SLEEP_SNAP="$RUN_DIR/sleep_snap.conf"
CYCLE_HIST="$DATA_DIR/cycle_history.csv"
CHARGE_HIST="$DATA_DIR/charge_history.csv"
HEALTH_CSV="$DATA_DIR/health_sessions.csv"
BACKUP_DEFAULT="/storage/emulated/0/Download/Flow-Engine-Backup.json"
DAEMON_BIN="$MODDIR/bin/flow_engined"
PID_FILE="$RUN_DIR/flow_engined.pid"
NOTIFY_DEX="$MODDIR/bin/flow_notify.dex"
STAGE_DEX="/data/local/tmp/.flow_notify.dex"
APP_PROC="/system/bin/app_process64"
[ -x "$APP_PROC" ] || APP_PROC="/system/bin/app_process"

BATT_UEVENT="/sys/class/power_supply/battery/uevent"
STOCK_CHG_CUR="/dev/.flow_engine_stock_chg_ua"
HW_CAPS_ENV="/dev/.flow_engine_hw_caps.env"
STOCK_TUNING="/dev/.flow_engine_stock_tuning.conf"
KGSL_DIR="/sys/class/kgsl/kgsl-3d0"
KCAL_DIR="/sys/devices/platform/kcal_ctrl.0"

ensure_runtime_files() {
    mkdir -p "$DATA_ROOT" "$DATA_DIR" "$RUN_DIR" "$RT_DIR" 2>/dev/null
    chmod 0755 "$RT_DIR" 2>/dev/null || true
    if [ ! -f "$CONF" ] && [ -f "$MODDIR/config/default.conf" ]; then
        cp "$MODDIR/config/default.conf" "$CONF"
        chmod 644 "$CONF"
    fi
    if [ ! -f "$GLIST" ]; then
        printf '# Flow Game Booster List (one package per line)\n' > "$GLIST"
        chmod 644 "$GLIST"
    fi
    if [ ! -f "$HIBLIST" ]; then
        printf '# Flow Hibernator App List (one package per line)\n' > "$HIBLIST"
        chmod 644 "$HIBLIST"
    fi
}

cfg_lock() {
    mkdir -p "$RUN_DIR" 2>/dev/null
    _lk_dir="$RUN_DIR/.cfg.lock"
    _lk_i=0
    while ! mkdir "$_lk_dir" 2>/dev/null; do
        if [ -r "$_lk_dir/pid" ]; then
            _lk_p="$(cat "$_lk_dir/pid" 2>/dev/null | tr -dc '0-9')"
            if [ -n "$_lk_p" ] && ! kill -0 "$_lk_p" 2>/dev/null; then
                rm -rf "$_lk_dir" 2>/dev/null
                continue
            fi
        fi
        _lk_i=$((_lk_i + 1))
        if [ "$_lk_i" -ge 150 ]; then
            _lk_p=""
            [ -r "$_lk_dir/pid" ] && _lk_p="$(cat "$_lk_dir/pid" 2>/dev/null | tr -dc '0-9')"
            if [ -z "$_lk_p" ] || ! kill -0 "$_lk_p" 2>/dev/null; then
                rm -rf "$_lk_dir" 2>/dev/null
                mkdir "$_lk_dir" 2>/dev/null && break
            fi
            return 1
        fi
        sleep 0.1 2>/dev/null || sleep 1
    done
    printf '%s\n' "$$" > "$_lk_dir/pid" 2>/dev/null || true
    return 0
}

cfg_unlock() {
    rm -rf "$RUN_DIR/.cfg.lock" 2>/dev/null
}

prune_uninstalled_lists() {
    ensure_runtime_files
    [ -f "$HIBLIST" ] || [ -f "$GLIST" ] || return 0
    _pm_all="$(pm list packages 2>/dev/null | sed 's/^package://; s/\r$//')"
    _pm_cnt="$(printf '%s\n' "$_pm_all" | awk 'NF>0{c++} END{print c+0}')"
    [ "${_pm_cnt:-0}" -ge 20 ] || return 0

    cfg_lock
    for _plist in "$HIBLIST" "$GLIST"; do
        [ -f "$_plist" ] || continue
        {
            printf '%s\n' "$_pm_all"
            echo "===FLOW_LST==="
            cat "$_plist" 2>/dev/null
        } | awk '
            BEGIN { ph = 0; dropped = 0 }
            $0 == "===FLOW_LST===" { ph = 1; next }
            ph == 0 { gsub(/\r/, ""); if ($1 != "") inst[$1] = 1; next }
            ph == 1 {
                line = $0; gsub(/\r/, "", line)
                if (line ~ /^[[:space:]]*#/ || line ~ /^[[:space:]]*$/) {
                    print line
                    next
                }
                pkg = line
                sub(/#.*/, "", pkg)
                gsub(/^[[:space:]]+|[[:space:]]+$/, "", pkg)
                sub(/:.*/, "", pkg)
                if (pkg == "" || (pkg in inst)) {
                    print line
                } else {
                    dropped++
                }
            }
            END { if (dropped > 0) exit 42; exit 0 }
        ' > "${_plist}.tmp.$$"
        _rc=$?
        if [ "$_rc" -eq 42 ] && [ -f "${_plist}.tmp.$$" ]; then
            mv -f "${_plist}.tmp.$$" "$_plist"
            chmod 644 "$_plist" 2>/dev/null || true
        else
            rm -f "${_plist}.tmp.$$" 2>/dev/null
        fi
    done
    cfg_unlock
}

json_esc() {
    printf '%s' "$1" | awk '
        BEGIN { ORS = "" }
        {
            gsub(/\\/, "\\\\")
            gsub(/"/, "\\\"")
            gsub(/\r/, "")
            gsub(/\n/, "")
            gsub(/\t/, " ")
            gsub(/[\001-\037]/, "")
            print $0
        }'
}

sh_sq() {
    printf '%s' "$1" | sed "s/'/'\\\\''/g"
}

read_str() {
    if [ -r "$1" ]; then
        cat "$1" 2>/dev/null | tr -d '\r\n'
    fi
}

read_num() {
    v="$(read_str "$1")"
    awk -v s="$v" -v d="${2:-0}" 'BEGIN {
        gsub(/^[ \t]+|[ \t]+$/, "", s)
        if (s ~ /^0[xX][0-9a-fA-F]+$/) {
            s = tolower(substr(s, 3))
            val = 0
            for (i = 1; i <= length(s); i++) {
                c = index("0123456789abcdef", substr(s, i, 1)) - 1
                val = val * 16 + c
            }
            printf "%.0f\n", val
            exit
        }
        split(s, a, /[ \t]+/)
        if (a[1] ~ /^-?[0-9]+(\.[0-9]+)?$/) {
            print a[1]
        } else {
            print d
        }
    }'
}

has_word_in_file() {
    [ -r "$2" ] || return 1
    awk -v w="$1" '{for(i=1;i<=NF;i++){t=$i; gsub(/^\[|\]$/,"",t); if(t==w){found=1; exit}}} END{exit !found}' "$2" 2>/dev/null
}

_condense_cpus_lbl() {
    _tag="$1"
    _raw="$(printf '%s' "$2" | tr ' ' ',' | sed 's/,,*/,/g; s/^,//; s/,$//')"
    if [ -z "$_raw" ]; then
        echo "${_tag} Cluster"
        return
    fi
    _lbl="$(printf '%s' "$_raw" | awk -F, -v tag="$_tag" '
        {
            lo = -1; hi = -1; ok = 1
            for (i = 1; i <= NF; i++) {
                v = $i + 0
                if ($i ~ /^[0-9]+$/) {
                    if (lo < 0) { lo = v; hi = v }
                    else if (v == hi + 1) hi = v
                    else ok = 0
                } else ok = 0
            }
            if (ok && lo >= 0 && hi > lo) printf "%s (CPU %d-%d)", tag, lo, hi
            else printf "%s (CPU %s)", tag, $0
        }
    ')"
    [ -n "$_lbl" ] && echo "$_lbl" || echo "${_tag} Cluster"
}

is_sysfs_writable() {
    _swp="$1"
    [ -n "$_swp" ] && [ -e "$_swp" ] || return 1
    case "$(stat -c '%a' "$_swp" 2>/dev/null)" in
        *[2367]*) [ -w "$_swp" ] ;;
        *) return 1 ;;
    esac
}

probe_hw_caps_sh() {
    DEVICE_NAME=""
    IS_MIATOLL=0
    for _dp in ro.product.vendor.device ro.product.device ro.build.product ro.product.system.device; do
        _dv="$(getprop "$_dp" 2>/dev/null | tr -d '\r\n')"
        if [ -n "$_dv" ]; then
            [ -n "$DEVICE_NAME" ] || DEVICE_NAME="$_dv"
            _dv_lc="$(printf '%s' "$_dv" | tr 'A-Z' 'a-z')"
            case "$_dv_lc" in
                curtana|curtana_*|joyeuse|joyeuse_*|excalibur|excalibur_*|gram|gram_*|miatoll) IS_MIATOLL=1 ;;
            esac
        fi
    done
    [ -n "$DEVICE_NAME" ] || DEVICE_NAME="unknown"

    case "$(uname -r 2>/dev/null)" in
        *Flow*) IS_FLOW_KERNEL=1 ;;
        *)      IS_FLOW_KERNEL=0 ;;
    esac

    SDK_INT="$(getprop ro.build.version.sdk 2>/dev/null | tr -d '\r\n')"
    case "$SDK_INT" in ''|*[!0-9]*) SDK_INT=0 ;; esac

    MEM_TOTAL_MB="$(awk '/^MemTotal:/{printf "%d", int($2/1024); exit}' /proc/meminfo 2>/dev/null)"
    case "$MEM_TOTAL_MB" in ''|*[!0-9]*) MEM_TOTAL_MB=0 ;; esac

    HOME_LAUNCHER="$(cmd package resolve-activity --brief -a android.intent.action.MAIN -c android.intent.category.HOME 2>/dev/null | awk -F/ '/\//{gsub(/^[ \t]+|[ \t\r]+$/, "", $1); if (index($1, ".") > 0 && $1 != "com.android.settings" && $1 != "android") { print $1; exit }}')"
    IME_PKG="$(settings get secure default_input_method 2>/dev/null | cut -d/ -f1 | tr -d '\r\n')"
    case "$IME_PKG" in *.*) ;; *) IME_PKG="" ;; esac

    CPU_CLUSTERS=0; CPU_LITTLE_DIR=""; CPU_BIG_DIR=""
    for _pid in 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do
        _pd="/sys/devices/system/cpu/cpufreq/policy$_pid"
        [ -r "$_pd/scaling_governor" ] || continue
        [ -n "$CPU_LITTLE_DIR" ] || CPU_LITTLE_DIR="$_pd"
        CPU_BIG_DIR="$_pd"
        CPU_CLUSTERS=$((CPU_CLUSTERS + 1))
    done
    if [ "$CPU_CLUSTERS" -le 1 ]; then
        CPU_BIG_DIR=""
    fi
    if [ -n "$CPU_LITTLE_DIR" ]; then
        CPU_LITTLE_LABEL="$(_condense_cpus_lbl "LITTLE" "$(read_str "$CPU_LITTLE_DIR/related_cpus")")"
    else
        CPU_LITTLE_LABEL="LITTLE Cluster"
    fi
    if [ -n "$CPU_BIG_DIR" ]; then
        _btag="BIG"
        [ "$CPU_CLUSTERS" -ge 3 ] && _btag="Prime"
        CPU_BIG_LABEL="$(_condense_cpus_lbl "$_btag" "$(read_str "$CPU_BIG_DIR/related_cpus")")"
    else
        CPU_BIG_LABEL="BIG Cluster"
    fi

    GPU_AVAILABLE=0; GPU_BACKEND="none"; GPU_LABEL="GPU"
    GPU_GOV_PATH=""; GPU_MIN_PATH=""; GPU_MAX_PATH=""; GPU_CUR_PATH=""
    GPU_FREQ_DIV=1000000; HAS_KGSL_KNOBS=0
    if [ -r "$KGSL_DIR/devfreq/governor" ] || [ -r "$KGSL_DIR/gpuclk" ]; then
        GPU_AVAILABLE=1; GPU_BACKEND="kgsl"; GPU_LABEL="Adreno GPU"
        GPU_GOV_PATH="$KGSL_DIR/devfreq/governor"
        GPU_MIN_PATH="$KGSL_DIR/devfreq/min_freq"
        GPU_MAX_PATH="$KGSL_DIR/devfreq/max_freq"
        if [ -r "$KGSL_DIR/devfreq/cur_freq" ]; then
            GPU_CUR_PATH="$KGSL_DIR/devfreq/cur_freq"
        elif [ -r "$KGSL_DIR/gpuclk" ]; then
            GPU_CUR_PATH="$KGSL_DIR/gpuclk"
        fi
        [ -w "$KGSL_DIR/force_bus_on" ] && HAS_KGSL_KNOBS=1
    elif [ -r /sys/kernel/gpu/gpu_clock ] || [ -r /sys/kernel/gpu/gpu_available_clock ]; then
        GPU_AVAILABLE=1; GPU_BACKEND="sys_gpu"; GPU_LABEL="GPU"
        GPU_GOV_PATH="/sys/kernel/gpu/gpu_governor"
        GPU_MIN_PATH="/sys/kernel/gpu/gpu_min_clock"
        GPU_MAX_PATH="/sys/kernel/gpu/gpu_max_clock"
        GPU_CUR_PATH="/sys/kernel/gpu/gpu_clock"
        _topf="$(awk '{for(i=1;i<=NF;i++) if(($i+0)>m) m=$i+0} END{printf "%.0f", m}' /sys/kernel/gpu/gpu_available_clock /sys/kernel/gpu/gpu_freq_table 2>/dev/null)"
        case "$_topf" in ''|0) _topf="$(read_num "$GPU_MAX_PATH" 0)" ;; esac
        if [ "${_topf:-0}" -gt 10000000 ] 2>/dev/null; then
            GPU_FREQ_DIV=1000000
        elif [ "${_topf:-0}" -gt 10000 ] 2>/dev/null; then
            GPU_FREQ_DIV=1000
        else
            GPU_FREQ_DIV=1
        fi
    else
        for _df in /sys/class/devfreq/*; do
            [ -d "$_df" ] || continue
            _dfn="$(printf '%s' "${_df##*/}" | tr 'A-Z' 'a-z')"
            case "$_dfn" in
                *ddr*|*lat*|*l3*|*bw*|*ufs*) continue ;;
                *mali*|*sgpu*|*pvr*|*panfrost*|*gpu*) ;;
                *) continue ;;
            esac
            [ -r "$_df/available_frequencies" ] || [ -r "$_df/cur_freq" ] || continue
            GPU_AVAILABLE=1; GPU_BACKEND="devfreq"
            case "$_dfn" in
                *mali*) GPU_LABEL="Mali GPU" ;;
                *sgpu*) GPU_LABEL="Xclipse GPU" ;;
                *)      GPU_LABEL="GPU" ;;
            esac
            GPU_GOV_PATH="$_df/governor"
            GPU_MIN_PATH="$_df/min_freq"
            GPU_MAX_PATH="$_df/max_freq"
            GPU_CUR_PATH="$_df/cur_freq"
            _topf="$(awk '{for(i=1;i<=NF;i++) if(($i+0)>m) m=$i+0} END{printf "%.0f", m}' "$_df/available_frequencies" 2>/dev/null)"
            case "$_topf" in ''|0) _topf="$(read_num "$GPU_MAX_PATH" 0)" ;; esac
            if [ "${_topf:-0}" -gt 10000000 ] 2>/dev/null; then
                GPU_FREQ_DIV=1000000
            elif [ "${_topf:-0}" -gt 10000 ] 2>/dev/null; then
                GPU_FREQ_DIV=1000
            else
                GPU_FREQ_DIV=1
            fi
            break
        done
    fi

    IO_SCHED_PATH=""; IO_WBT_PATH=""
    for _bd in sda mmcblk0 sdb nvme0n1; do
        _ip="/sys/block/$_bd/queue/scheduler"
        [ -r "$_ip" ] || continue
        _ir="$(read_str "$_ip")"
        if [ -n "$_ir" ] && [ "$_ir" != "none" ] && [ "$_ir" != "[none]" ]; then
            IO_SCHED_PATH="$_ip"
            [ -w "/sys/block/$_bd/queue/wbt_lat_usec" ] && IO_WBT_PATH="/sys/block/$_bd/queue/wbt_lat_usec"
            break
        fi
    done

    BACKLIGHT_PATH=""
    for _bl in /sys/class/backlight/panel0-backlight/brightness /sys/class/backlight/lcd-backlight/brightness /sys/class/backlight/*/brightness; do
        [ -r "$_bl" ] || continue
        _mb="$(read_num "${_bl%/brightness}/max_brightness" 0)"
        if [ "${_mb:-0}" -gt 0 ] 2>/dev/null; then
            BACKLIGHT_PATH="$_bl"
            break
        fi
    done

    DRM_DPMS_PATH=""
    for _dp in /sys/class/drm/*/dpms; do
        [ -r "$_dp" ] || continue
        case "$_dp" in *Virtual*) continue ;; esac
        DRM_DPMS_PATH="$_dp"
        break
    done

    CHG_SW_PATH=""; CHG_SW_EN=""; CHG_SW_DIS=""; CHG_SW_LABEL="none"; BYPASS_SUPPORTED=0
    for _entry in \
        "/sys/class/power_supply/battery/charging_enabled:1:0:battery/charging_enabled" \
        "/sys/class/power_supply/battery/charge_enabled:1:0:battery/charge_enabled" \
        "/sys/class/power_supply/battery/input_suspend:0:1:battery/input_suspend" \
        "/sys/class/power_supply/battery/charge_disable:0:1:battery/charge_disable" \
        "/sys/class/power_supply/battery/batt_slate_mode:0:1:battery/batt_slate_mode" \
        "/sys/class/power_supply/battery/store_mode:0:1:battery/store_mode" \
        "/sys/class/power_supply/mtk-master-charger/charging_enabled:1:0:mtk-master-charger/charging_enabled" \
        "/sys/class/power_supply/google,charger/charge_disable:0:1:google,charger/charge_disable" \
        "/sys/class/oplus_chg/battery/mmi_charging_enable:1:0:oplus_chg/mmi_charging_enable" \
        "/sys/class/qcom-battery/input_suspend:0:1:qcom-battery/input_suspend"
    do
        _p="${_entry%%:*}"; _r="${_entry#*:}"
        _e="${_r%%:*}"; _r="${_r#*:}"
        _d="${_r%%:*}"; _l="${_r#*:}"
        if [ -w "$_p" ]; then
            CHG_SW_PATH="$_p"; CHG_SW_EN="$_e"; CHG_SW_DIS="$_d"
            CHG_SW_LABEL="$_l"; BYPASS_SUPPORTED=1
            break
        fi
    done

    STOCK_CHARGE_MAX_UA="$(read_num "$STOCK_CHG_CUR" 0)"
    if [ "${STOCK_CHARGE_MAX_UA:-0}" -lt 500000 ] 2>/dev/null; then
        for _scp in /sys/class/power_supply/battery/constant_charge_current_max /sys/class/power_supply/main/constant_charge_current_max; do
            _scv="$(read_num "$_scp" 0)"
            if [ "${_scv:-0}" -ge 500000 ] 2>/dev/null; then
                STOCK_CHARGE_MAX_UA="$_scv"
                break
            fi
        done
    fi

    CUR_MAX_PATH=""; CUR_EN_PATH=""; CUR_LIMIT_MODE="none"; CUR_LIMIT_SUPPORTED=0
    if is_sysfs_writable /sys/class/qcom-battery/restrict_chg && is_sysfs_writable /sys/class/qcom-battery/restrict_cur; then
        CUR_EN_PATH="/sys/class/qcom-battery/restrict_chg"
        CUR_MAX_PATH="/sys/class/qcom-battery/restrict_cur"
        CUR_LIMIT_MODE="qcom_restrict"
        CUR_LIMIT_SUPPORTED=1
    else
        for _cp in /sys/class/power_supply/battery/constant_charge_current_max /sys/class/power_supply/main/constant_charge_current_max; do
            if is_sysfs_writable "$_cp"; then
                _cv="$(read_num "$_cp" 0)"
                CUR_MAX_PATH="$_cp"; CUR_LIMIT_MODE="sysfs_fcc"; CUR_LIMIT_SUPPORTED=1
                if [ "${STOCK_CHARGE_MAX_UA:-0}" -lt 500000 ] 2>/dev/null && [ "${_cv:-0}" -ge 500000 ] 2>/dev/null; then
                    STOCK_CHARGE_MAX_UA="$_cv"
                fi
                break
            fi
        done
    fi

    CUR_DIV=1000
    if [ "$IS_MIATOLL" = "1" ]; then
        CUR_INVERT=1
    else
        CUR_INVERT=1
        _bst="$(awk -F= '$1=="POWER_SUPPLY_STATUS"{print $2}' "$BATT_UEVENT" 2>/dev/null | tr -d '\r\n')"
        _bcap="$(awk -F= '$1=="POWER_SUPPLY_CAPACITY"{print $2+0}' "$BATT_UEVENT" 2>/dev/null)"
        _bcur="$(awk -F= '$1=="POWER_SUPPLY_CURRENT_NOW"{print $2+0}' "$BATT_UEVENT" 2>/dev/null)"
        _abs="${_bcur#-}"
        if [ "$_bst" = "Charging" ] && [ "${_bcap:-50}" -lt 95 ] && [ "${_abs:-0}" -ge 100 ] && [ "${_abs:-0}" -le 12000 ]; then
            CUR_DIV=1
        fi
        if [ "$_bst" = "Charging" ] && [ "${_bcur:-0}" -gt 0 ] 2>/dev/null; then
            CUR_INVERT=0
        elif [ "$_bst" = "Discharging" ] && [ "${_bcur:-0}" -lt 0 ] 2>/dev/null; then
            CUR_INVERT=0
        fi
    fi

    [ -d "$KCAL_DIR" ] && KCAL_AVAILABLE=1 || KCAL_AVAILABLE=0
    if [ "${SDK_INT:-0}" -eq 0 ] || [ "${SDK_INT:-0}" -ge 31 ]; then
        RRO_AVAILABLE=1
    else
        RRO_AVAILABLE=0
    fi
    ([ "${SDK_INT:-0}" -eq 0 ] || [ "${SDK_INT:-0}" -ge 31 ]) && GAME_MODE_SUPPORTED=1 || GAME_MODE_SUPPORTED=0
    ([ "${SDK_INT:-0}" -eq 0 ] || [ "${SDK_INT:-0}" -ge 33 ]) && GAME_DOWNSCALE_SUPPORTED=1 || GAME_DOWNSCALE_SUPPORTED=0
    ([ "${SDK_INT:-0}" -eq 0 ] || [ "${SDK_INT:-0}" -ge 35 ]) && SOFT_HIB_NATIVE=1 || SOFT_HIB_NATIVE=0
    F2FS_AVAILABLE="${F2FS_AVAILABLE:-0}"
    F2FS_SYSFS_DIR="${F2FS_SYSFS_DIR:-}"
    THERMAL_SVC="${THERMAL_SVC:-}"
    CPU_CORE_COUNT="${CPU_CORE_COUNT:-8}"
}

load_hw_caps() {
    if [ -r "$HW_CAPS_ENV" ]; then
        . "$HW_CAPS_ENV"
    else
        probe_hw_caps_sh
    fi
    F2FS_AVAILABLE="${F2FS_AVAILABLE:-0}"
    F2FS_SYSFS_DIR="${F2FS_SYSFS_DIR:-}"
    THERMAL_SVC="${THERMAL_SVC:-}"
    CPU_CORE_COUNT="${CPU_CORE_COUNT:-8}"
    if [ -n "$GPU_GOV_PATH" ]; then
        GPU_DIR="${GPU_GOV_PATH%/*}"
    else
        GPU_DIR=""
    fi
    GPU_AVAIL_GOVS_PATH=""
    GPU_AVAIL_FREQS_PATH=""
    if [ "$GPU_BACKEND" = "sys_gpu" ] || [ "$GPU_DIR" = "/sys/kernel/gpu" ]; then
        [ -r /sys/kernel/gpu/gpu_available_governor ] && GPU_AVAIL_GOVS_PATH="/sys/kernel/gpu/gpu_available_governor"
        if [ -r /sys/kernel/gpu/gpu_available_clock ]; then
            GPU_AVAIL_FREQS_PATH="/sys/kernel/gpu/gpu_available_clock"
        elif [ -r /sys/kernel/gpu/gpu_freq_table ]; then
            GPU_AVAIL_FREQS_PATH="/sys/kernel/gpu/gpu_freq_table"
        fi
    elif [ -n "$GPU_DIR" ]; then
        [ -r "$GPU_DIR/available_governors" ] && GPU_AVAIL_GOVS_PATH="$GPU_DIR/available_governors"
        [ -r "$GPU_DIR/available_frequencies" ] && GPU_AVAIL_FREQS_PATH="$GPU_DIR/available_frequencies"
    fi
    if [ -z "$CPUSET_BG_CPUS" ] || [ ! -r "$CPUSET_BG_CPUS" ]; then
        [ -r /dev/cpuset/background/cpus ] && CPUSET_BG_CPUS="/dev/cpuset/background/cpus" || CPUSET_BG_CPUS="/sys/fs/cgroup/background/cpus"
    fi
    if [ -z "$TOP_APP_PROCS" ] || [ ! -r "$TOP_APP_PROCS" ]; then
        [ -r /dev/cpuset/top-app/cgroup.procs ] && TOP_APP_PROCS="/dev/cpuset/top-app/cgroup.procs" || TOP_APP_PROCS="/sys/fs/cgroup/top-app/cgroup.procs"
    fi
    [ -n "$DEVICE_NAME" ] || DEVICE_NAME="unknown"
    [ -n "$CPU_LITTLE_LABEL" ] || CPU_LITTLE_LABEL="LITTLE Cluster"
    [ -n "$CPU_BIG_LABEL" ] || CPU_BIG_LABEL="BIG Cluster"
    [ -n "$GPU_LABEL" ] || GPU_LABEL="GPU"
    [ -n "$CHG_SW_LABEL" ] || CHG_SW_LABEL="none"
    if [ -z "$CUR_LIMIT_MODE" ]; then
        case "$CUR_MAX_PATH" in
            */qcom-battery/restrict_cur) CUR_LIMIT_MODE="qcom_restrict" ;;
            ?*) CUR_LIMIT_MODE="sysfs_fcc" ;;
            *) CUR_LIMIT_MODE="none" ;;
        esac
    fi
    if [ "$HOME_LAUNCHER" = "com.android.settings" ] || [ "$HOME_LAUNCHER" = "android" ]; then
        HOME_LAUNCHER=""
    fi
    [ -n "$GAME_MODE_SUPPORTED" ] || { ([ "${SDK_INT:-0}" -eq 0 ] || [ "${SDK_INT:-0}" -ge 31 ]) && GAME_MODE_SUPPORTED=1 || GAME_MODE_SUPPORTED=0; }
    [ -n "$GAME_DOWNSCALE_SUPPORTED" ] || { ([ "${SDK_INT:-0}" -eq 0 ] || [ "${SDK_INT:-0}" -ge 33 ]) && GAME_DOWNSCALE_SUPPORTED=1 || GAME_DOWNSCALE_SUPPORTED=0; }
    [ -n "$SOFT_HIB_NATIVE" ] || { ([ "${SDK_INT:-0}" -eq 0 ] || [ "${SDK_INT:-0}" -ge 35 ]) && SOFT_HIB_NATIVE=1 || SOFT_HIB_NATIVE=0; }
}

load_hw_caps

is_usb_online_sh() {
    if [ "$(read_num /sys/class/power_supply/usb/online 0)" = "1" ]; then
        echo "1"
        return 0
    fi
    for _op in /sys/class/power_supply/*/online; do
        [ -r "$_op" ] || continue
        _sd="${_op%/online}"
        _sn="${_sd##*/}"
        case "$_sn" in battery|bms|main) continue ;; esac
        if [ "$(read_num "$_op" 0)" = "1" ]; then
            _st="$(read_str "$_sd/type")"
            case "$_st" in Battery|BMS|battery|bms) continue ;; esac
            echo "1"
            return 0
        fi
    done
    case "$CHG_SW_PATH" in
        *input_suspend*)
            if [ "$(read_num /sys/class/power_supply/usb/present 0)" = "1" ]; then
                echo "1"
                return 0
            fi
            for _pp in /sys/class/power_supply/*/present; do
                [ -r "$_pp" ] || continue
                _sd="${_pp%/present}"
                _sn="${_sd##*/}"
                case "$_sn" in battery|bms|main) continue ;; esac
                if [ "$(read_num "$_pp" 0)" = "1" ]; then
                    _st="$(read_str "$_sd/type")"
                    case "$_st" in Battery|BMS|battery|bms) continue ;; esac
                    echo "1"
                    return 0
                fi
            done
            ;;
    esac
    _bs="$(awk -F= '$1=="POWER_SUPPLY_STATUS"{print $2}' "$BATT_UEVENT" 2>/dev/null | tr -d '\r\n')"
    if [ "$_bs" = "Charging" ] || [ "$_bs" = "Full" ]; then
        echo "1"
        return 0
    fi
    echo "0"
}

set_charging_enabled_sh() {
    [ "$BYPASS_SUPPORTED" = "1" ] && [ -n "$CHG_SW_PATH" ] && [ -w "$CHG_SW_PATH" ] || return 1
    if [ "$1" = "1" ]; then
        echo "${CHG_SW_EN:-1}" > "$CHG_SW_PATH" 2>/dev/null
    else
        echo "${CHG_SW_DIS:-0}" > "$CHG_SW_PATH" 2>/dev/null
    fi
}

read_signed_ma_sh() {
    awk -F= -v inv="${CUR_INVERT:-1}" -v div="${CUR_DIV:-1000}" '
        $1=="POWER_SUPPLY_CURRENT_NOW" {
            v = $2 + 0
            if (div <= 0) div = 1000
            if (inv == 1) v = -v
            printf "%d", int(v / div)
        }
    ' "$BATT_UEVENT" 2>/dev/null
}

_sanitize_stock_ua() {
    _su="${1:-0}"
    case "$_su" in
        ''|*[!0-9]*) printf '0\n'; return ;;
    esac
    if [ "$_su" -ge 500000 ] 2>/dev/null && [ "$_su" -le 20000000 ] 2>/dev/null; then
        printf '%s\n' "$_su"
    else
        printf '0\n'
    fi
}

snapshot_stock_charge_cur() {
    [ "$CUR_LIMIT_SUPPORTED" = "1" ] || return 0
    _cur="$(_sanitize_stock_ua "$(read_num "$STOCK_CHG_CUR" 0)")"
    _best="$(_sanitize_stock_ua "${STOCK_CHARGE_MAX_UA:-0}")"
    [ "$_cur" -gt "$_best" ] 2>/dev/null && _best="$_cur"
    if [ "${CUR_LIMIT_MODE:-}" = "qcom_restrict" ]; then
        for _scp in /sys/class/power_supply/battery/constant_charge_current_max /sys/class/power_supply/main/constant_charge_current_max; do
            [ -r "$_scp" ] || continue
            _sv="$(_sanitize_stock_ua "$(read_num "$_scp" 0)")"
            [ "$_sv" -gt "$_best" ] 2>/dev/null && _best="$_sv"
        done
    elif [ -n "$CUR_MAX_PATH" ] && [ -r "$CUR_MAX_PATH" ]; then
        _sv="$(_sanitize_stock_ua "$(read_num "$CUR_MAX_PATH" 0)")"
        [ "$_sv" -gt "$_best" ] 2>/dev/null && _best="$_sv"
    fi
    if [ "$_best" -ge 500000 ] 2>/dev/null; then
        STOCK_CHARGE_MAX_UA="$_best"
        if [ ! -f "$STOCK_CHG_CUR" ] || [ "$_best" -gt "$_cur" ] 2>/dev/null; then
            _stmp="$STOCK_CHG_CUR.tmp.$$"
            if printf '%s\n' "$_best" > "$_stmp" 2>/dev/null; then
                chmod 644 "$_stmp" 2>/dev/null || true
                mv -f "$_stmp" "$STOCK_CHG_CUR" 2>/dev/null || rm -f "$_stmp" 2>/dev/null
            fi
        fi
    fi
}

get_stock_charge_cur() {
    _g_file="$(_sanitize_stock_ua "$(read_num "$STOCK_CHG_CUR" 0)")"
    _g_env="$(_sanitize_stock_ua "${STOCK_CHARGE_MAX_UA:-0}")"
    if [ "$_g_file" -ge "$_g_env" ] 2>/dev/null; then
        echo "$_g_file"
    else
        echo "$_g_env"
    fi
}

restore_stock_charge_cur() {
    if [ "${CUR_LIMIT_MODE:-}" = "qcom_restrict" ]; then
        [ -n "$CUR_EN_PATH" ] && is_sysfs_writable "$CUR_EN_PATH" && echo 0 > "$CUR_EN_PATH" 2>/dev/null
        return 0
    fi
    _sv="$(get_stock_charge_cur)"
    if [ "${_sv:-0}" -ge 500000 ] 2>/dev/null && [ -n "$CUR_MAX_PATH" ] && is_sysfs_writable "$CUR_MAX_PATH"; then
        echo "$_sv" > "$CUR_MAX_PATH" 2>/dev/null
    fi
}

get_conf() {
    _gc_k="$1"
    _gc_d="$2"
    [ -f "$CONF" ] || { printf '%s\n' "$_gc_d"; return; }
    _gc_v="$(GC_K="$_gc_k" awk -F= 'BEGIN{k=ENVIRON["GC_K"]} $1==k {v=substr($0, length(k)+2)} END {if (v!="") print v}' "$CONF" 2>/dev/null)"
    if [ -n "$_gc_v" ]; then
        printf '%s\n' "$_gc_v"
    else
        printf '%s\n' "$_gc_d"
    fi
}

put_conf() {
    _pc_k="$1"
    _pc_v="$2"
    ensure_runtime_files
    cfg_lock || return 1
    if PC_K="$_pc_k" PC_V="$_pc_v" awk -F= '
        BEGIN { k=ENVIRON["PC_K"]; v=ENVIRON["PC_V"]; done=0 }
        $1 == k { print k "=" v; done=1; next }
        { print $0 }
        END { if (!done) print k "=" v }
    ' "$CONF" > "$CONF.tmp.$$" && [ -s "$CONF.tmp.$$" ]; then
        mv -f "$CONF.tmp.$$" "$CONF"
        chmod 644 "$CONF" 2>/dev/null
        cfg_unlock
        return 0
    fi
    rm -f "$CONF.tmp.$$" 2>/dev/null
    cfg_unlock
    return 1
}

daemon_pid() {
    if [ -f "$PID_FILE" ]; then
        p="$(cat "$PID_FILE" 2>/dev/null | tr -d '\r\n')"
        if [ -n "$p" ] && kill -0 "$p" 2>/dev/null; then
            echo "$p"
            return 0
        fi
    fi
    p="$(pidof flow_engined 2>/dev/null | awk '{print $1}')"
    if [ -n "$p" ]; then
        echo "$p"
        return 0
    fi
    echo "0"
    return 1
}

overlays_registered() {
    if [ "${SDK_INT:-0}" -eq 0 ] || [ "${SDK_INT:-0}" -ge 31 ]; then
        return 0
    fi
    cmd overlay list android 2>/dev/null | grep -qE "android:aosp_scroll_|com\.flow\.engine\.overlay\.scroll\.long_glide"
}

_disable_legacy_scroll_overlays() {
    _ov_in="$1"
    for _lop in \
        com.flow.engine.overlay.scroll.long_glide \
        com.flow.engine.overlay.scroll.smooth \
        com.flow.engine.overlay.scroll.silky \
        com.flow.engine.overlay.scroll.snappy
    do
        case "$_ov_in" in
            *"[x] $_lop"*) cmd overlay disable "$_lop" >/dev/null 2>&1 || true ;;
        esac
    done
}

apply_scroll_overlay() {
    mode="${1:-stock}"
    case "$mode" in
        stock|long_glide|smooth|silky|snappy) ;;
        *) mode="stock" ;;
    esac
    _ov_list="$(cmd overlay list android 2>/dev/null)"
    _disable_legacy_scroll_overlays "$_ov_list"

    if [ "$mode" = "stock" ]; then
        case "$_ov_list" in
            *"android:aosp_scroll_"*) ;;
            *) echo "false"; return 0 ;;
        esac
    else
        _want_fab="android:aosp_scroll_${mode}"
        _cur_fab="$(printf '%s\n' "$_ov_list" | awk '/android:aosp_scroll_/ && /\[x\]/{gsub(/^.*\] /, ""); print}')"
        _all_fab="$(printf '%s\n' "$_ov_list" | awk '/android:aosp_scroll_/{gsub(/^.*\] /, ""); print}')"
        if [ "$_cur_fab" = "$_want_fab" ] && [ "$_all_fab" = "$_want_fab" ]; then
            echo "false"
            return 0
        fi
    fi

    if [ -x "$APP_PROC" ] && stage_notify_dex; then
        if ! CLASSPATH="$STAGE_DEX" "$APP_PROC" /system/bin FlowOverlay scroll "$mode" >/dev/null 2>&1; then
            if [ "$mode" = "stock" ]; then
                for _fop in aosp_scroll_long_glide aosp_scroll_smooth aosp_scroll_silky aosp_scroll_snappy; do
                    cmd overlay disable "android:${_fop}" >/dev/null 2>&1 || true
                done
            else
                echo "false"
                return 1
            fi
        fi
    elif [ "$mode" = "stock" ]; then
        for _fop in aosp_scroll_long_glide aosp_scroll_smooth aosp_scroll_silky aosp_scroll_snappy; do
            cmd overlay disable "android:${_fop}" >/dev/null 2>&1 || true
        done
    else
        echo "false"
        return 1
    fi
    echo "false"
}

apply_touch_overlay() {
    mode="${1:-stock}"
    case "$mode" in
        stock|responsive) ;;
        *) mode="stock" ;;
    esac
    _ov_list="$(cmd overlay list android 2>/dev/null)"
    case "$_ov_list" in
        *"[x] com.flow.engine.overlay.touch.responsive"*)
            cmd overlay disable com.flow.engine.overlay.touch.responsive >/dev/null 2>&1 || true
            ;;
    esac

    if [ "$mode" = "stock" ]; then
        case "$_ov_list" in
            *"android:aosp_touch_responsive"*) ;;
            *) echo "false"; return 0 ;;
        esac
    else
        case "$_ov_list" in
            *"[x] android:aosp_touch_responsive"*)
                echo "false"
                return 0
                ;;
        esac
    fi

    if [ -x "$APP_PROC" ] && stage_notify_dex; then
        if ! CLASSPATH="$STAGE_DEX" "$APP_PROC" /system/bin FlowOverlay touch "$mode" >/dev/null 2>&1; then
            if [ "$mode" = "stock" ]; then
                cmd overlay disable android:aosp_touch_responsive >/dev/null 2>&1 || true
            else
                echo "false"
                return 1
            fi
        fi
    elif [ "$mode" = "stock" ]; then
        cmd overlay disable android:aosp_touch_responsive >/dev/null 2>&1 || true
    else
        echo "false"
        return 1
    fi
    echo "false"
}

# Validate strict non-negative base-10 integer (no arithmetic expr, no leading zeros, <= 9 digits) in [min, max].
is_uint_range() {
    case "$1" in
        0) ;;
        ''|0*|*[!0-9]*) return 1 ;;
        *) [ "${#1}" -le 9 ] || return 1 ;;
    esac
    [ "$1" -ge "$2" ] && [ "$1" -le "$3" ]
}

# Validate & normalize animation scale in [0.00, 1.50] (max 2 decimal places).
# Prints canonical string (e.g. 0.0, 0.2, 0.25, 0.5, 0.75, 1.0, 1.5) and returns 0 if valid.
norm_anim_scale() {
    _in="$1"
    case "$_in" in
        [0-9]|[0-9].[0-9]|[0-9].[0-9][0-9]) ;;
        *) return 1 ;;
    esac
    case "$_in" in
        *.*)
            _ip="${_in%%.*}"
            _fp="${_in#*.}"
            [ "${#_fp}" -eq 1 ] && _fp="${_fp}0"
            ;;
        *)
            _ip="$_in"
            _fp="00"
            ;;
    esac
    # Strip leading zero so mksh does not treat 08/09 as octal.
    _fp_n="${_fp#0}"
    [ -z "$_fp_n" ] && _fp_n=0
    _cent=$(( _ip * 100 + _fp_n ))
    if [ "$_cent" -lt 0 ] || [ "$_cent" -gt 150 ]; then return 1; fi
    _oi=$(( _cent / 100 ))
    _of=$(( _cent % 100 ))
    if [ "$_of" -eq 0 ]; then
        printf '%d.0' "$_oi"
    elif [ $(( _of % 10 )) -eq 0 ]; then
        printf '%d.%d' "$_oi" $(( _of / 10 ))
    elif [ "$_of" -lt 10 ]; then
        printf '%d.0%d' "$_oi" "$_of"
    else
        printf '%d.%d' "$_oi" "$_of"
    fi
    return 0
}

apply_rom_key() {
    k="$1"
    v="$2"
    pending="false"
    case "$k" in
        bypass_charging)
            usb="$(is_usb_online_sh)"
            cap="$(awk -F= '$1=="POWER_SUPPLY_CAPACITY"{print $2}' "$BATT_UEVENT" 2>/dev/null)"
            [ -n "$cap" ] || cap=50
            if [ "$usb" = "1" ] && [ "$cap" -gt 5 ]; then
                if [ "$v" = "1" ]; then
                    set_charging_enabled_sh 0
                else
                    set_charging_enabled_sh 1
                fi
            fi
            ;;
        charge_current_limit_ma)
            if [ "${CUR_LIMIT_MODE:-}" = "qcom_restrict" ] || [ "$v" = "0" ] || [ ! -f "$STOCK_CHG_CUR" ]; then
                snapshot_stock_charge_cur
            fi
            if [ "$v" = "0" ]; then
                restore_stock_charge_cur
            elif [ "$CUR_LIMIT_SUPPORTED" = "1" ] && [ -n "$CUR_MAX_PATH" ] && is_sysfs_writable "$CUR_MAX_PATH"; then
                _target_ma="$v"
                case "$_target_ma" in
                    ''|*[!0-9]*) _target_ma=0 ;;
                esac
                if [ "$_target_ma" -gt 0 ] 2>/dev/null; then
                    [ "$_target_ma" -lt 500 ] && _target_ma=500
                    [ "$_target_ma" -gt 12000 ] && _target_ma=12000
                    _target_ua=$((_target_ma * 1000))
                    if [ "${CUR_LIMIT_MODE:-}" != "qcom_restrict" ]; then
                        _stock_ua="$(get_stock_charge_cur)"
                        if [ "${_stock_ua:-0}" -ge 500000 ] 2>/dev/null && [ "$_target_ua" -gt "$_stock_ua" ] 2>/dev/null; then
                            _target_ua="$_stock_ua"
                        fi
                    fi
                    echo "$_target_ua" > "$CUR_MAX_PATH" 2>/dev/null
                    if [ "${CUR_LIMIT_MODE:-}" = "qcom_restrict" ] && [ -n "$CUR_EN_PATH" ] && is_sysfs_writable "$CUR_EN_PATH"; then
                        echo 1 > "$CUR_EN_PATH" 2>/dev/null
                    fi
                fi
            fi
            ;;
        mobile_data_always_on)
            settings put global mobile_data_always_on "$v" >/dev/null 2>&1
            ;;
        anim_scale)
            settings put global window_animation_scale "$v" >/dev/null 2>&1
            settings put global transition_animation_scale "$v" >/dev/null 2>&1
            settings put global animator_duration_scale "$v" >/dev/null 2>&1
            ;;
        disable_blurs)
            if command -v resetprop >/dev/null 2>&1; then
                [ "$v" = "0" ] && resetprop -p --delete persist.sys.sf.disable_blurs >/dev/null 2>&1 || true
                resetprop -n persist.sys.sf.disable_blurs "$v" >/dev/null 2>&1
            else
                setprop persist.sys.sf.disable_blurs "$v" >/dev/null 2>&1
            fi
            settings put global disable_window_blurs "$v" >/dev/null 2>&1
            ;;
        auto_restrict_bg)
            if [ "$v" = "1" ]; then b="true"; else b="false"; fi
            device_config put activity_manager bg_current_drain_auto_restrict_abusive_apps_enabled "$b" >/dev/null 2>&1
            ;;
        app_freezer)
            if [ "$v" = "1" ]; then s="enabled"; else s="disabled"; fi
            settings put global cached_apps_freezer "$s" >/dev/null 2>&1
            ;;
        scroll_mode)
            rm -f "$PENDING_OV" 2>/dev/null
            if ! pending="$(apply_scroll_overlay "$v")"; then
                echo "false"
                return 1
            fi
            ;;
        touch_slop_mode)
            rm -f "$PENDING_OV" 2>/dev/null
            if ! pending="$(apply_touch_overlay "$v")"; then
                echo "false"
                return 1
            fi
            ;;
    esac
    echo "$pending"
}

write_kcal_values() {
    r="$1"; g="$2"; b="$3"; sat="$4"; cont="$5"; val="$6"
    [ -d "$KCAL_DIR" ] || return 1
    echo 1 > "$KCAL_DIR/kcal_enable" 2>/dev/null
    echo "$r $g $b" > "$KCAL_DIR/kcal" 2>/dev/null
    echo "$sat" > "$KCAL_DIR/kcal_sat" 2>/dev/null
    echo "$cont" > "$KCAL_DIR/kcal_cont" 2>/dev/null
    echo "$val" > "$KCAL_DIR/kcal_val" 2>/dev/null
    return 0
}

write_sysfs_unlock() {
    _ws_path="$1"
    _ws_val="$2"
    [ -n "$_ws_path" ] && [ -e "$_ws_path" ] || return 2
    if ! is_sysfs_writable "$_ws_path"; then
        chmod 644 "$_ws_path" 2>/dev/null || true
    fi
    if printf '%s\n' "$_ws_val" > "$_ws_path" 2>/dev/null; then
        return 0
    fi
    chmod 644 "$_ws_path" 2>/dev/null || true
    printf '%s\n' "$_ws_val" > "$_ws_path" 2>/dev/null || return 2
    return 0
}

write_kernel_target() {
    target="$1"
    val="$2"
    case "$target" in
        cpu_little_gov)
            [ -n "$CPU_LITTLE_DIR" ] && [ -r "$CPU_LITTLE_DIR/scaling_available_governors" ] || return 1
            has_word_in_file "$val" "$CPU_LITTLE_DIR/scaling_available_governors" || return 1
            write_sysfs_unlock "$CPU_LITTLE_DIR/scaling_governor" "$val" || return 2
            [ "$(read_str "$CPU_LITTLE_DIR/scaling_governor")" = "$val" ] || return 2
            return 0
            ;;
        cpu_little_min)
            [ -n "$CPU_LITTLE_DIR" ] && [ -r "$CPU_LITTLE_DIR/scaling_available_frequencies" ] || return 1
            has_word_in_file "$val" "$CPU_LITTLE_DIR/scaling_available_frequencies" || return 1
            write_sysfs_unlock "$CPU_LITTLE_DIR/scaling_min_freq" "$val" || return 2
            ;;
        cpu_little_max)
            [ -n "$CPU_LITTLE_DIR" ] && [ -r "$CPU_LITTLE_DIR/scaling_available_frequencies" ] || return 1
            has_word_in_file "$val" "$CPU_LITTLE_DIR/scaling_available_frequencies" || return 1
            write_sysfs_unlock "$CPU_LITTLE_DIR/scaling_max_freq" "$val" || return 2
            ;;
        cpu_big_gov)
            [ -n "$CPU_BIG_DIR" ] && [ -r "$CPU_BIG_DIR/scaling_available_governors" ] || return 1
            has_word_in_file "$val" "$CPU_BIG_DIR/scaling_available_governors" || return 1
            write_sysfs_unlock "$CPU_BIG_DIR/scaling_governor" "$val" || return 2
            [ "$(read_str "$CPU_BIG_DIR/scaling_governor")" = "$val" ] || return 2
            return 0
            ;;
        cpu_big_min)
            [ -n "$CPU_BIG_DIR" ] && [ -r "$CPU_BIG_DIR/scaling_available_frequencies" ] || return 1
            has_word_in_file "$val" "$CPU_BIG_DIR/scaling_available_frequencies" || return 1
            write_sysfs_unlock "$CPU_BIG_DIR/scaling_min_freq" "$val" || return 2
            ;;
        cpu_big_max)
            [ -n "$CPU_BIG_DIR" ] && [ -r "$CPU_BIG_DIR/scaling_available_frequencies" ] || return 1
            has_word_in_file "$val" "$CPU_BIG_DIR/scaling_available_frequencies" || return 1
            write_sysfs_unlock "$CPU_BIG_DIR/scaling_max_freq" "$val" || return 2
            ;;
        gpu_gov)
            [ "$GPU_AVAILABLE" = "1" ] && [ -n "$GPU_AVAIL_GOVS_PATH" ] && [ -r "$GPU_AVAIL_GOVS_PATH" ] && [ -n "$GPU_GOV_PATH" ] || return 1
            has_word_in_file "$val" "$GPU_AVAIL_GOVS_PATH" || return 1
            write_sysfs_unlock "$GPU_GOV_PATH" "$val" || return 2
            [ "$(read_str "$GPU_GOV_PATH")" = "$val" ] || return 2
            if [ "$HAS_KGSL_KNOBS" = "1" ]; then
                if [ "$val" = "performance" ]; then
                    echo 1 > "$KGSL_DIR/force_bus_on" 2>/dev/null || true
                    echo 1 > "$KGSL_DIR/force_clk_on" 2>/dev/null || true
                else
                    echo 0 > "$KGSL_DIR/force_bus_on" 2>/dev/null || true
                    echo 0 > "$KGSL_DIR/force_clk_on" 2>/dev/null || true
                fi
            fi
            return 0
            ;;
        gpu_min)
            [ "$GPU_AVAILABLE" = "1" ] && [ -n "$GPU_AVAIL_FREQS_PATH" ] && [ -r "$GPU_AVAIL_FREQS_PATH" ] && [ -n "$GPU_MIN_PATH" ] || return 1
            has_word_in_file "$val" "$GPU_AVAIL_FREQS_PATH" || return 1
            write_sysfs_unlock "$GPU_MIN_PATH" "$val" || return 2
            ;;
        gpu_max)
            [ "$GPU_AVAILABLE" = "1" ] && [ -n "$GPU_AVAIL_FREQS_PATH" ] && [ -r "$GPU_AVAIL_FREQS_PATH" ] && [ -n "$GPU_MAX_PATH" ] || return 1
            has_word_in_file "$val" "$GPU_AVAIL_FREQS_PATH" || return 1
            write_sysfs_unlock "$GPU_MAX_PATH" "$val" || return 2
            ;;
        io_sched)
            [ -n "$IO_SCHED_PATH" ] && [ -r "$IO_SCHED_PATH" ] || return 1
            has_word_in_file "$val" "$IO_SCHED_PATH" || return 1
            write_sysfs_unlock "$IO_SCHED_PATH" "$val" || return 2
            ;;
        tcp_cc)
            has_word_in_file "$val" /proc/sys/net/ipv4/tcp_available_congestion_control || return 1
            write_sysfs_unlock /proc/sys/net/ipv4/tcp_congestion_control "$val" || return 2
            ;;
        *)
            return 1
            ;;
    esac
}

cmd_status() {
    ensure_runtime_files
    dpid="$(daemon_pid)"
    if [ "$1" != "force_shell" ] && [ "$dpid" != "0" ] && [ -s "$RT_DIR/state.json" ]; then
        cat "$RT_DIR/state.json"
        return 0
    fi
    if [ "$dpid" = "0" ] && [ -x "$DAEMON_BIN" ]; then
        "$DAEMON_BIN" --once >/dev/null 2>&1
    fi
    live_payload="$(cat "$LIVE_JSON" 2>/dev/null)"
    [ -n "$live_payload" ] || live_payload="$(cat "$LEGACY_LIVE_JSON" 2>/dev/null)"
    [ -n "$live_payload" ] || live_payload="{}"

    kver="$(uname -r)"
    case "$kver" in
        *Flow*) is_flow="true" ;;
        *)      is_flow="false" ;;
    esac

    zram_bytes="$(read_num /sys/block/zram0/disksize 0)"
    zram_alg_raw="$(read_str /sys/block/zram0/comp_algorithm)"
    zram_alg="$(printf '%s' "$zram_alg_raw" | sed -nE 's/.*\[([^]]+)\].*/\1/p')"
    mglru="$(read_num /sys/kernel/mm/lru_gen/enabled 0)"
    tcp_cur="$(read_str /proc/sys/net/ipv4/tcp_congestion_control)"
    tcp_avail="$(read_str /proc/sys/net/ipv4/tcp_available_congestion_control)"
    io_raw=""; io_cur=""; io_avail=""; wbt_us=-1
    if [ -n "$IO_SCHED_PATH" ] && [ -r "$IO_SCHED_PATH" ]; then
        io_raw="$(read_str "$IO_SCHED_PATH")"
        io_cur="$(printf '%s' "$io_raw" | sed -nE 's/.*\[([^]]+)\].*/\1/p')"
        io_avail="$(printf '%s' "$io_raw" | tr -d '[]' | xargs)"
    fi
    [ -n "$IO_WBT_PATH" ] && wbt_us="$(read_num "$IO_WBT_PATH" -1)"
    sched_up=-1; sched_down0=-1; sched_down6=-1
    if [ -n "$CPU_LITTLE_DIR" ]; then
        sched_up="$(read_num "$CPU_LITTLE_DIR/schedutil/up_rate_limit_us" -1)"
        sched_down0="$(read_num "$CPU_LITTLE_DIR/schedutil/down_rate_limit_us" -1)"
    fi
    [ -n "$CPU_BIG_DIR" ] && sched_down6="$(read_num "$CPU_BIG_DIR/schedutil/down_rate_limit_us" -1)"
    uclamp_rt="$(read_num /proc/sys/kernel/sched_util_clamp_min_rt_default -1)"
    sched_upmig="$(read_num /proc/sys/kernel/sched_upmigrate -1)"
    sched_downmig="$(read_num /proc/sys/kernel/sched_downmigrate -1)"
    cproact="$(read_num /proc/sys/vm/compaction_proactiveness -1)"
    compact_stall="$(awk '$1=="compact_stall"{print $2}' /proc/vmstat 2>/dev/null)"
    [ -n "$compact_stall" ] || compact_stall=-1
    cpuset_bg=""
    [ -n "$CPUSET_BG_CPUS" ] && cpuset_bg="$(read_str "$CPUSET_BG_CPUS")"
    lmk_swap="$(getprop ro.lmk.swap_free_low_percentage 2>/dev/null | tr -d '\r\n')"
    usap_en="$(getprop dalvik.vm.usap_pool_enabled 2>/dev/null | tr -d '\r\n')"
    traced_en="$(getprop persist.traced.enable 2>/dev/null | tr -d '\r\n')"

    mem_vals="$(awk '
        /^MemTotal:/ {mt=$2}
        /^MemAvailable:/ {ma=$2}
        /^SwapTotal:/ {st=$2}
        /^SwapFree:/ {sf=$2}
        END {
            printf "%d %d %d %d", int(mt/1024), int(ma/1024), int(st/1024), int(sf/1024)
        }' /proc/meminfo)"
    set -- $mem_vals
    mem_total_mb="${1:-0}"; mem_avail_mb="${2:-0}"; swap_total_mb="${3:-0}"; swap_free_mb="${4:-0}"

    df_vals="$(df -Pk /data | awk 'NR==2 {printf "%.1f %.1f %.1f %s", $2/1048576, $3/1048576, $4/1048576, $5}' | tr -d '%')"
    set -- $df_vals
    stor_total_gb="${1:-0}"; stor_used_gb="${2:-0}"; stor_free_gb="${3:-0}"; stor_pct="${4:-0}"

    p0_gov=""; p0_min=0; p0_max=0; p0_govs=""; p0_freqs=""
    if [ -n "$CPU_LITTLE_DIR" ]; then
        p0_gov="$(read_str "$CPU_LITTLE_DIR/scaling_governor")"
        p0_min="$(read_num "$CPU_LITTLE_DIR/scaling_min_freq" 0)"
        p0_max="$(read_num "$CPU_LITTLE_DIR/scaling_max_freq" 0)"
        p0_govs="$(read_str "$CPU_LITTLE_DIR/scaling_available_governors")"
        p0_freqs="$(read_str "$CPU_LITTLE_DIR/scaling_available_frequencies")"
    fi

    p6_gov=""; p6_min=0; p6_max=0; p6_govs=""; p6_freqs=""
    if [ -n "$CPU_BIG_DIR" ]; then
        p6_gov="$(read_str "$CPU_BIG_DIR/scaling_governor")"
        p6_min="$(read_num "$CPU_BIG_DIR/scaling_min_freq" 0)"
        p6_max="$(read_num "$CPU_BIG_DIR/scaling_max_freq" 0)"
        p6_govs="$(read_str "$CPU_BIG_DIR/scaling_available_governors")"
        p6_freqs="$(read_str "$CPU_BIG_DIR/scaling_available_frequencies")"
    fi

    gpu_gov=""; gpu_min=0; gpu_max=0; gpu_govs=""; gpu_freqs=""
    if [ "$GPU_AVAILABLE" = "1" ]; then
        [ -n "$GPU_GOV_PATH" ] && gpu_gov="$(read_str "$GPU_GOV_PATH")"
        [ -n "$GPU_MIN_PATH" ] && gpu_min="$(read_num "$GPU_MIN_PATH" 0)"
        [ -n "$GPU_MAX_PATH" ] && gpu_max="$(read_num "$GPU_MAX_PATH" 0)"
        [ -n "$GPU_AVAIL_GOVS_PATH" ] && gpu_govs="$(read_str "$GPU_AVAIL_GOVS_PATH")"
        [ -n "$GPU_AVAIL_FREQS_PATH" ] && gpu_freqs="$(read_str "$GPU_AVAIL_FREQS_PATH")"
    fi

    kcal_avail="false"
    kcal_r=256; kcal_g=256; kcal_b=256; kcal_sat=255; kcal_cont=255; kcal_val=255
    if [ -d "$KCAL_DIR" ]; then
        kcal_avail="true"
        krgb="$(read_str "$KCAL_DIR/kcal")"
        set -- $krgb
        kcal_r="${1:-256}"; kcal_g="${2:-256}"; kcal_b="${3:-256}"
        kcal_sat="$(read_num "$KCAL_DIR/kcal_sat" 255)"
        kcal_cont="$(read_num "$KCAL_DIR/kcal_cont" 255)"
        kcal_val="$(read_num "$KCAL_DIR/kcal_val" 255)"
    fi

    g_vals="$(settings list global 2>/dev/null | cat | awk -F= '
        BEGIN { m="1"; a="1.0"; f="null" }
        { gsub(/\r/, "") }
        $1=="mobile_data_always_on" { m=substr($0,23) }
        $1=="window_animation_scale" { a=substr($0,24) }
        $1=="cached_apps_freezer" { f=substr($0,21) }
        END { printf "%s %s %s", m, a, f }
    ')"
    set -- $g_vals
    mob_live="${1:-1}"
    anim_live="${2:-1.0}"
    frz_live="${3:-null}"
    bgr_live="$(device_config get activity_manager bg_current_drain_auto_restrict_abusive_apps_enabled 2>/dev/null | tr -d '\r\n')"
    blur_live="$(getprop persist.sys.sf.disable_blurs 2>/dev/null | tr -d '\r\n')"

    ov_list="$(cmd overlay list android 2>/dev/null)"
    if [ "$RRO_AVAILABLE" = "1" ] || printf '%s' "$ov_list" | grep -qE "android:aosp_scroll_|com\.flow\.engine\.overlay\.scroll\.long_glide"; then
        ov_reg="true"
    else
        ov_reg="false"
    fi
    scroll_live="stock"
    if printf '%s' "$ov_list" | grep -qE "\[x\] (android:aosp_scroll_long_glide|com\.flow\.engine\.overlay\.scroll\.long_glide)"; then scroll_live="long_glide"
    elif printf '%s' "$ov_list" | grep -qE "\[x\] (android:aosp_scroll_smooth|com\.flow\.engine\.overlay\.scroll\.smooth)"; then scroll_live="smooth"
    elif printf '%s' "$ov_list" | grep -qE "\[x\] (android:aosp_scroll_silky|com\.flow\.engine\.overlay\.scroll\.silky)"; then scroll_live="silky"
    elif printf '%s' "$ov_list" | grep -qE "\[x\] (android:aosp_scroll_snappy|com\.flow\.engine\.overlay\.scroll\.snappy)"; then scroll_live="snappy"
    fi
    touch_live="stock"
    if printf '%s' "$ov_list" | grep -qE "\[x\] (android:aosp_touch_responsive|com\.flow\.engine\.overlay\.touch\.responsive)"; then touch_live="responsive"; fi

    c_bypass="$(get_conf bypass_charging 0)"
    c_lim_en="$(get_conf charge_limit_enabled 0)"
    c_lim_stop="$(get_conf charge_limit_stop 80)"
    c_lim_res="$(get_conf charge_limit_resume 70)"
    c_tmp_en="$(get_conf charge_temp_limit_enabled 1)"
    c_tmp_c="$(get_conf charge_temp_limit_c 42)"
    c_cur_ma="$(get_conf charge_current_limit_ma 0)"
    c_auto_bp="$(get_conf auto_bypass_game 1)"
    c_bp_not="$(get_conf bypass_notify 1)"
    c_cfull_not="$(get_conf charge_full_notify 1)"
    c_clim_not="$(get_conf charge_limit_notify 1)"
    c_bp_off="$(get_conf bypass_auto_off_unplug 1)"
    c_twarn_en="$(get_conf temp_warn_enabled 1)"
    c_twarn_c="$(get_conf temp_warn_c 43)"
    c_ui_lang="$(get_conf ui_lang en)"
    c_gb_en="$(get_conf game_booster_enabled 1)"
    c_gb_lvl="$(get_conf game_mode_level balanced_plus)"
    [ "$c_gb_lvl" = "max" ] && c_gb_lvl="competitive"
    c_gb_dnd="$(get_conf game_auto_dnd 0)"
    c_gb_brt="$(get_conf game_lock_brightness 1)"
    c_gb_therm="$(get_conf game_thermal_unlock 0)"
    c_gb_net="$(get_conf game_net_boost 1)"
    c_kprof="$(get_conf kernel_profile flow_default)"
    c_kpres="$(get_conf kcal_preset stock)"
    c_mob="$(get_conf mobile_data_always_on 0)"
    c_anim="$(get_conf anim_scale 1.0)"
    c_scrl="$(get_conf scroll_mode stock)"
    c_tslp="$(get_conf touch_slop_mode stock)"
    c_blur="$(get_conf disable_blurs 1)"
    c_bgr="$(get_conf auto_restrict_bg 1)"
    c_frz="$(get_conf app_freezer 1)"
    c_bs_en="$(get_conf battery_saver_enabled 0)"
    c_bs_lvl="$(get_conf battery_saver_level daily)"
    c_bs_auto="$(get_conf battery_saver_auto_enabled 0)"
    c_bs_pct="$(get_conf battery_saver_auto_pct 20)"
    c_bs_doze="$(get_conf battery_saver_agg_doze 1)"
    c_hib_en="$(get_conf hibernator_enabled 0)"
    c_hib_mode="$(get_conf hibernator_mode deep)"
    c_hib_del="$(get_conf hibernator_delay_min 3)"
    c_hib_med="$(get_conf hibernator_skip_media 1)"
    c_as_en="$(get_conf auto_sleep_enabled 0)"
    c_as_start="$(get_conf auto_sleep_start 23:00)"
    c_as_end="$(get_conf auto_sleep_end 06:00)"
    c_as_rad="$(get_conf auto_sleep_radios 0)"
    c_rec_bin="$(get_conf recycle_bin_enabled 1)"
    c_cln_en="$(get_conf clean_sched_enabled 0)"
    c_cln_days="$(get_conf clean_sched_days 7)"
    c_f2fs_gc="$(get_conf f2fs_idle_gc_enabled 0)"
    c_fw_en="$(get_conf firewall_enabled 0)"
    c_adb_en="$(get_conf adblock_enabled 0)"
    c_adb_mode="$(_adblock_effective_mode)"
    c_adb_dns="$(_adblock_dns_host 2>/dev/null)"
    [ -n "$c_adb_dns" ] || c_adb_dns="dns.adguard-dns.com"

    [ -r "$ROOT_MGR_CACHE" ] || detect_root_manager
    root_mgr_lbl="Flow Engine"
    _rm_p=""
    if [ -r "$ROOT_MGR_CACHE" ]; then
        IFS='|' read -r _rm_p _rm_c _rm_l < "$ROOT_MGR_CACHE"
        [ -n "$_rm_l" ] && root_mgr_lbl="$_rm_l"
    fi
    if [ -z "$IME_PKG" ]; then
        IME_PKG="$(settings get secure default_input_method 2>/dev/null | cut -d/ -f1 | tr -d '\r\n')"
        case "$IME_PKG" in *.*) ;; *) IME_PKG="" ;; esac
    fi

    [ "$IS_MIATOLL" = "1" ] && cap_miatoll="true" || cap_miatoll="false"
    [ -n "$CPU_BIG_DIR" ] && cap_has_big="true" || cap_has_big="false"
    [ "$GPU_AVAILABLE" = "1" ] && cap_gpu_avail="true" || cap_gpu_avail="false"
    [ "$HAS_KGSL_KNOBS" = "1" ] && cap_kgsl="true" || cap_kgsl="false"
    [ -n "$IO_SCHED_PATH" ] && cap_io="true" || cap_io="false"
    [ "$BYPASS_SUPPORTED" = "1" ] && cap_bypass="true" || cap_bypass="false"
    [ "$CUR_LIMIT_SUPPORTED" = "1" ] && cap_curlim="true" || cap_curlim="false"
    [ "$RRO_AVAILABLE" = "1" ] && cap_rro="true" || cap_rro="false"
    [ "$GAME_MODE_SUPPORTED" = "1" ] && cap_gmode="true" || cap_gmode="false"
    [ "$GAME_DOWNSCALE_SUPPORTED" = "1" ] && cap_gds="true" || cap_gds="false"
    [ "$SOFT_HIB_NATIVE" = "1" ] && cap_shib="true" || cap_shib="false"
    [ -n "$THERMAL_SVC" ] && cap_therm="true" || cap_therm="false"
    [ "$F2FS_AVAILABLE" = "1" ] && cap_f2fs="true" || cap_f2fs="false"
    _stock_ua="$(get_stock_charge_cur)"
    _stock_ma=$((_stock_ua / 1000))

    cycle_hist_json="[]"
    if [ -f "$CYCLE_HIST" ]; then
        cycle_hist_json="$(awk -F, '
            !/^#/ && (NF==9 || NF==13) { lines[++n]=$0 }
            END {
                printf "["
                start = (n > 15) ? n - 14 : 1
                first = 1
                for (i = start; i <= n; i++) {
                    nf = split(lines[i], a, ",")
                    ds = (a[5]+0 > 5) ? (a[6]*100.0/a[5]) : 0.0
                    if (ds > 100.0) ds = 100.0
                    st_ts = (nf >= 13) ? a[10] : "0"
                    sph   = (nf >= 13) ? a[11] : "-1.00"
                    oph   = (nf >= 13) ? a[12] : "-1.00"
                    um    = (nf >= 13) ? a[13] : "0"
                    if (!first) printf ","
                    first = 0
                    printf "{\"ts\":%s,\"start_ts\":%s,\"start_soc\":%s,\"end_soc\":%s,\"sot_sec\":%s,\"screen_off_sec\":%s,\"deep_sleep_sec\":%s,\"deep_sleep_pct\":%.1f,\"sot_pct_hr\":%s,\"off_pct_hr\":%s,\"avg_sot_ma\":%s,\"avg_off_ma\":%s,\"used_mah\":%s,\"peak_temp_c\":%s}", a[1], st_ts, a[2], a[3], a[4], a[5], a[6], ds, sph, oph, a[7], a[8], um, a[9]
                }
                printf "]"
            }' "$CYCLE_HIST")"
        [ -n "$cycle_hist_json" ] || cycle_hist_json="[]"
    fi

    charge_hist_json="[]"
    if [ -f "$CHARGE_HIST" ]; then
        charge_hist_json="$(awk -F, '
            function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
            !/^#/ && NF==12 { lines[++n]=$0 }
            END {
                printf "["
                start = (n > 15) ? n - 14 : 1
                first = 1
                for (i = start; i <= n; i++) {
                    split(lines[i], a, ",")
                    if (!first) printf ","
                    first = 0
                    printf "{\"start_ts\":%s,\"end_ts\":%s,\"start_soc\":%s,\"end_soc\":%s,\"dur_sec\":%s,\"mah_gained\":%s,\"avg_ma\":%s,\"avg_w\":%s,\"peak_w\":%s,\"peak_temp_c\":%s,\"usb_type\":\"%s\",\"end_tag\":\"%s\"}", a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], jesc(a[11]), jesc(a[12])
                }
                printf "]"
            }' "$CHARGE_HIST")"
        [ -n "$charge_hist_json" ] || charge_hist_json="[]"
    fi

    cat <<EOF
{
  "ok": true,
  "version": "v2.5.9",
  "daemon_pid": $dpid,
  "device": "$(json_esc "$DEVICE_NAME")",
  "sdk_int": ${SDK_INT:-0},
  "kernel_version": "$(json_esc "$kver")",
  "is_flow_kernel": $is_flow,
  "capabilities": {
    "device": "$(json_esc "$DEVICE_NAME")",
    "root_mgr_label": "$(json_esc "$root_mgr_lbl")",
    "root_mgr_pkg": "$(json_esc "${_rm_p:-}")",
    "home_launcher": "$(json_esc "$HOME_LAUNCHER")",
    "ime_pkg": "$(json_esc "$IME_PKG")",
    "is_miatoll": $cap_miatoll,
    "is_flow_kernel": $is_flow,
    "sdk_int": ${SDK_INT:-0},
    "mem_total_mb": $mem_total_mb,
    "cpu_clusters": ${CPU_CLUSTERS:-0},
    "little_label": "$(json_esc "$CPU_LITTLE_LABEL")",
    "big_label": "$(json_esc "$CPU_BIG_LABEL")",
    "has_big_cluster": $cap_has_big,
    "gpu_available": $cap_gpu_avail,
    "gpu_backend": "$(json_esc "${GPU_BACKEND:-none}")",
    "gpu_label": "$(json_esc "$GPU_LABEL")",
    "gpu_freq_div": ${GPU_FREQ_DIV:-1000000},
    "has_kgsl_knobs": $cap_kgsl,
    "io_available": $cap_io,
    "bypass_supported": $cap_bypass,
    "bypass_method": "$(json_esc "$CHG_SW_LABEL")",
    "cur_limit_supported": $cap_curlim,
    "cur_limit_mode": "$(json_esc "${CUR_LIMIT_MODE:-none}")",
    "stock_charge_max_ma": $_stock_ma,
    "kcal_available": $kcal_avail,
    "rro_available": $cap_rro,
    "game_mode_supported": $cap_gmode,
    "game_downscale_supported": $cap_gds,
    "soft_hib_native": $cap_shib,
    "thermal_unlock_supported": $cap_therm,
    "f2fs_available": $cap_f2fs
  },
  "live": $live_payload,
  "memory": {
    "mem_total_mb": $mem_total_mb,
    "mem_avail_mb": $mem_avail_mb,
    "swap_total_mb": $swap_total_mb,
    "swap_free_mb": $swap_free_mb
  },
  "storage": {
    "total_gb": $stor_total_gb,
    "used_gb": $stor_used_gb,
    "free_gb": $stor_free_gb,
    "used_pct": $stor_pct
  },
  "health_checks": {
    "zram_bytes": $zram_bytes,
    "zram_alg": "$(json_esc "$zram_alg")",
    "mglru": $mglru,
    "tcp_cc": "$(json_esc "$tcp_cur")",
    "io_sched": "$(json_esc "$io_cur")",
    "wbt_us": $wbt_us,
    "schedutil_up_us": $sched_up,
    "schedutil_down0_us": $sched_down0,
    "schedutil_down6_us": $sched_down6,
    "cpuset_bg": "$(json_esc "$cpuset_bg")",
    "lmk_swap_free_low_pct": "$(json_esc "$lmk_swap")",
    "usap_pool_enabled": "$(json_esc "$usap_en")",
    "traced_enabled": "$(json_esc "$traced_en")",
    "uclamp_rt": $uclamp_rt,
    "sched_upmigrate": $sched_upmig,
    "sched_downmigrate": $sched_downmig,
    "compaction_proact": $cproact,
    "compact_stall": $compact_stall
  },
  "tuning": {
    "cpu_little": {
      "gov": "$(json_esc "$p0_gov")",
      "min": $p0_min,
      "max": $p0_max,
      "avail_govs": "$(json_esc "$p0_govs")",
      "avail_freqs": "$(json_esc "$p0_freqs")"
    },
    "cpu_big": {
      "gov": "$(json_esc "$p6_gov")",
      "min": $p6_min,
      "max": $p6_max,
      "avail_govs": "$(json_esc "$p6_govs")",
      "avail_freqs": "$(json_esc "$p6_freqs")"
    },
    "gpu": {
      "gov": "$(json_esc "$gpu_gov")",
      "min": $gpu_min,
      "max": $gpu_max,
      "avail_govs": "$(json_esc "$gpu_govs")",
      "avail_freqs": "$(json_esc "$gpu_freqs")"
    },
    "io_cur": "$(json_esc "$io_cur")",
    "io_avail": "$(json_esc "$io_avail")",
    "tcp_cur": "$(json_esc "$tcp_cur")",
    "tcp_avail": "$(json_esc "$tcp_avail")"
  },
  "kcal": {
    "available": $kcal_avail,
    "r": $kcal_r,
    "g": $kcal_g,
    "b": $kcal_b,
    "sat": $kcal_sat,
    "cont": $kcal_cont,
    "val": $kcal_val
  },
  "rom_live": {
    "mobile_data_always_on": "$(json_esc "$mob_live")",
    "anim_scale": "$(json_esc "$anim_live")",
    "cached_apps_freezer": "$(json_esc "$frz_live")",
    "auto_restrict_bg": "$(json_esc "$bgr_live")",
    "disable_blurs": "$(json_esc "$blur_live")",
    "overlays_registered": $ov_reg,
    "scroll_live": "$scroll_live",
    "touch_live": "$touch_live"
  },
  "cycle_history": $cycle_hist_json,
  "charge_history": $charge_hist_json,
  "config": {
    "bypass_charging": $c_bypass,
    "charge_limit_enabled": $c_lim_en,
    "charge_limit_stop": $c_lim_stop,
    "charge_limit_resume": $c_lim_res,
    "charge_temp_limit_enabled": $c_tmp_en,
    "charge_temp_limit_c": $c_tmp_c,
    "charge_current_limit_ma": $c_cur_ma,
    "auto_bypass_game": $c_auto_bp,
    "bypass_notify": $c_bp_not,
    "charge_full_notify": $c_cfull_not,
    "charge_limit_notify": $c_clim_not,
    "bypass_auto_off_unplug": $c_bp_off,
    "temp_warn_enabled": $c_twarn_en,
    "temp_warn_c": $c_twarn_c,
    "ui_lang": "$(json_esc "$c_ui_lang")",
    "game_booster_enabled": $c_gb_en,
    "game_mode_level": "$(json_esc "$c_gb_lvl")",
    "game_auto_dnd": $c_gb_dnd,
    "game_lock_brightness": $c_gb_brt,
    "game_thermal_unlock": $c_gb_therm,
    "game_net_boost": $c_gb_net,
    "kernel_profile": "$(json_esc "$c_kprof")",
    "kcal_preset": "$(json_esc "$c_kpres")",
    "mobile_data_always_on": $c_mob,
    "anim_scale": "$(json_esc "$c_anim")",
    "scroll_mode": "$(json_esc "$c_scrl")",
    "touch_slop_mode": "$(json_esc "$c_tslp")",
    "disable_blurs": $c_blur,
    "auto_restrict_bg": $c_bgr,
    "app_freezer": $c_frz,
    "battery_saver_enabled": $c_bs_en,
    "battery_saver_level": "$(json_esc "$c_bs_lvl")",
    "battery_saver_auto_enabled": $c_bs_auto,
    "battery_saver_auto_pct": $c_bs_pct,
    "battery_saver_agg_doze": $c_bs_doze,
    "hibernator_enabled": $c_hib_en,
    "hibernator_mode": "$(json_esc "$c_hib_mode")",
    "hibernator_delay_min": $c_hib_del,
    "hibernator_skip_media": $c_hib_med,
    "auto_sleep_enabled": $c_as_en,
    "auto_sleep_start": "$(json_esc "$c_as_start")",
    "auto_sleep_end": "$(json_esc "$c_as_end")",
    "auto_sleep_radios": $c_as_rad,
    "recycle_bin_enabled": $c_rec_bin,
    "clean_sched_enabled": $c_cln_en,
    "clean_sched_days": $c_cln_days,
    "f2fs_idle_gc_enabled": $c_f2fs_gc,
    "firewall_enabled": $c_fw_en,
    "adblock_enabled": $c_adb_en,
    "adblock_mode": "$(json_esc "$c_adb_mode")",
    "adblock_dns_host": "$(json_esc "$c_adb_dns")"
  }
}
EOF
}

cmd_battery_details() {
    ensure_runtime_files
    # 1. Recorded real health sessions (last 10)
    sessions_json="[]"
    if [ -f "$HEALTH_CSV" ]; then
        sessions_json="$(awk -F, '
            !/^#/ && NF==5 { lines[++n]=$0 }
            END {
                printf "["
                start = (n > 10) ? n - 9 : 1
                first = 1
                for (i = start; i <= n; i++) {
                    split(lines[i], a, ",")
                    if (!first) printf ","
                    first = 0
                    printf "{\"ts\":%s,\"start_soc\":%s,\"peak_soc\":%s,\"delta_mah\":%s,\"est_full_mah\":%s}", a[1], a[2], a[3], a[4], a[5]
                }
                printf "]"
            }' "$HEALTH_CSV")"
    fi

    # 2. Top 10 kernel hardware wakeup sources (read without subshell forks)
    hw_json="$(
        for d in /sys/class/wakeup/wakeup*; do
            [ -d "$d" ] || continue
            read -r wname < "$d/name" 2>/dev/null || continue
            [ -n "$wname" ] || continue
            read -r wt < "$d/total_time_ms" 2>/dev/null || wt=0
            read -r wc < "$d/wakeup_count" 2>/dev/null || wc=0
            read -r wa < "$d/active_count" 2>/dev/null || wa=0
            [ "$wt" -gt 0 ] 2>/dev/null || continue
            printf '%s|%s|%s|%s\n' "$wt" "$wname" "$wc" "$wa"
        done | sort -t'|' -k1,1nr | head -n 10 | awk -F'|' '
            BEGIN { printf "["; first=1 }
            {
                gsub(/\\/, "\\\\", $2); gsub(/"/, "\\\"", $2)
                if (!first) printf ","
                first=0
                printf "{\"name\":\"%s\",\"total_ms\":%s,\"wakeup_count\":%s,\"active_count\":%s}", $2, $1, $3, $4
            }
            END { printf "]" }'
    )"
    [ -n "$sessions_json" ] || sessions_json="[]"
    [ -n "$hw_json" ] || hw_json="[]"

    _design_mah="$(awk -F= '$1=="POWER_SUPPLY_CHARGE_FULL_DESIGN"{v=$2+0; if(v>0 && v<30000) v*=1000; printf "%.0f", v/1000.0; exit}' "$BATT_UEVENT" 2>/dev/null)"
    [ "${_design_mah:-0}" -gt 0 ] 2>/dev/null || _design_mah=5000

    # 3. UID map + Android batterystats via anonymous pipes (never pass /data/adb FD to Binder)
    bs_json="$({
        pm list packages -U 2>/dev/null | cat
        echo "===FLOW_SPLIT==="
        dumpsys batterystats --charged 2>/dev/null | cat
    } | awk -v fallback_cap="${_design_mah}" '
        function jesc(s) {
            gsub(/\\/, "\\\\", s)
            gsub(/"/, "\\\"", s)
            gsub(/\t/, " ", s)
            gsub(/\r/, "", s)
            return s
        }
        function parse_dur(s,   arr,n,i,v,t) {
            t = 0
            n = split(s, arr, " ")
            for (i = 1; i <= n; i++) {
                if (arr[i] ~ /^[0-9]+d$/) { v = arr[i]; sub(/d$/, "", v); t += v * 86400 }
                else if (arr[i] ~ /^[0-9]+h$/) { v = arr[i]; sub(/h$/, "", v); t += v * 3600 }
                else if (arr[i] ~ /^[0-9]+m$/) { v = arr[i]; sub(/m$/, "", v); t += v * 60 }
                else if (arr[i] ~ /^[0-9]+s$/) { v = arr[i]; sub(/s$/, "", v); t += v }
                else if (arr[i] ~ /^[0-9]+ms$/) { v = arr[i]; sub(/ms$/, "", v); t += v / 1000.0 }
            }
            return t
        }
        function parse_bytes(val,   num) {
            num = val + 0
            if (val ~ /GB$/) return num * 1073741824
            if (val ~ /MB$/) return num * 1048576
            if (val ~ /KB$/) return num * 1024
            return num
        }
        BEGIN {
            in_pm = 1
            in_pow = 0
            in_wl = 0
            cur = ""
            p_cnt = 0
            w_cnt = 0
            on_batt = 0
            cap_mah = fallback_cap + 0
            act_mah = 0
            umap["0"] = "root"
            umap["1000"] = "android.system"
            umap["1001"] = "com.android.phone"
            umap["1010"] = "android.wifi"
            umap["1041"] = "audioserver"
            umap["2000"] = "adb.shell"
        }
        $0 == "===FLOW_SPLIT===" { in_pm = 0; next }
        in_pm == 1 && /^package:/ {
            split($0, parts, " ")
            pkg = parts[1]; sub(/^package:/, "", pkg)
            uid_s = parts[2]; sub(/^uid:/, "", uid_s)
            uid = uid_s + 0
            if (uid >= 10000) {
                key = "u0a" (uid - 10000)
            } else {
                key = uid ""
            }
            if (!(key in umap)) umap[key] = pkg
            else if (index(umap[key], pkg) == 0 && length(umap[key]) < 96) umap[key] = umap[key] ", " pkg
            next
        }
        /^  Time on battery:/ {
            s = $0; sub(/^  Time on battery: /, "", s); sub(/ \(.*/, "", s)
            on_batt = parse_dur(s)
            next
        }
        /Capacity:/ {
            if (match($0, /Capacity: [0-9.]+/)) cap_mah = substr($0, RSTART + 10, RLENGTH - 10) + 0
            if (match($0, /actual drain: [0-9.]+/)) act_mah = substr($0, RSTART + 14, RLENGTH - 14) + 0
            next
        }
        /^  Estimated power use \(mAh\):/ { in_pow = 1; in_wl = 0; cur = ""; next }
        /^  All partial wake locks:/ { in_wl = 1; in_pow = 0; cur = ""; next }
        in_pow == 1 && (/^  UID / || /^    Uid /) {
            line = $0
            sub(/^  UID |^    Uid /, "", line)
            colon = index(line, ":")
            if (colon > 0) {
                ukey = substr(line, 1, colon - 1)
                rest = substr(line, colon + 2)
                split(rest, f, " ")
                mah = f[1] + 0
                if (mah >= 0) {
                    est[ukey] = mah
                    seen[ukey] = 1
                }
            }
            next
        }
        in_wl == 1 && /^  Wake lock / {
            if (w_cnt >= 10) next
            line = $0
            sub(/^  Wake lock /, "", line)
            sp = index(line, " ")
            if (sp > 0) {
                ukey = substr(line, 1, sp - 1)
                rest = substr(line, sp + 1)
                cpos = index(rest, ": ")
                if (cpos > 0) {
                    tag = substr(rest, 1, cpos - 1)
                    after = substr(rest, cpos + 2)
                    ppos = index(after, " (")
                    dur = (ppos > 0) ? substr(after, 1, ppos - 1) : after
                    times = 0
                    if (ppos > 0) {
                        tstr = substr(after, ppos + 2)
                        times = tstr + 0
                    }
                    pkg = (ukey in umap) ? umap[ukey] : ukey
                    w_cnt++
                    wl_pkg[w_cnt] = pkg
                    wl_tag[w_cnt] = tag
                    wl_dur[w_cnt] = dur
                    wl_times[w_cnt] = times
                }
            }
            next
        }
        in_pow == 1 && (/^$/ || /^[^ ]/) { in_pow = 0 }
        in_wl == 1 && (/^$/ || /^[^ ]/ || /^  [^ ]/) { in_wl = 0 }
        /^  (u0a[0-9]+|[0-9]+):$/ {
            cur = $1; sub(/:$/, "", cur)
            seen[cur] = 1
            next
        }
        cur != "" && /^[^ ]/ { cur = "" }
        cur != "" {
            if ($0 ~ /^    Wi-Fi network:/) {
                wifi[cur] += parse_bytes($3) + parse_bytes($5)
            } else if ($0 ~ /^    Mobile network:/) {
                mob[cur] += parse_bytes($3) + parse_bytes($5)
            } else if ($0 ~ /^    Foreground activities:/) {
                s = $0; sub(/^    Foreground activities: /, "", s); sub(/ realtime.*/, "", s)
                fg_act[cur] = parse_dur(s)
                if (match($0, /\([0-9]+ times\)/)) {
                    lstr = substr($0, RSTART + 1, RLENGTH - 2)
                    launches[cur] = lstr + 0
                }
            } else if ($0 ~ /^    Top for:/) {
                s = $0; sub(/^    Top for: /, "", s)
                fg_top[cur] = parse_dur(s)
            } else if ($0 ~ /^    Foreground services:/) {
                s = $0; sub(/^    Foreground services: /, "", s); sub(/ realtime.*/, "", s)
                fgs[cur] = parse_dur(s)
            } else if ($0 ~ /^    Background for:/) {
                s = $0; sub(/^    Background for: /, "", s)
                bg_only[cur] = parse_dur(s)
            } else if ($0 ~ /^    Total cpu time:/) {
                s = $0; sub(/^    Total cpu time: /, "", s)
                sub(/u=/, "", s); gsub(/s=/, "", s)
                cpu_s[cur] = parse_dur(s)
            } else if ($0 ~ /^    Total cpu time per freq:/) {
                w = 0
                for (i = 6; i <= NF; i++) {
                    ms = $i + 0
                    if (i <= 16) w += ms * (0.2 + (i - 5) * 0.12)
                    else w += ms * (1.2 + (i - 16) * 0.45)
                }
                cpu_w[cur] = w
            }
            next
        }
        END {
            sum_u_mah = 0
            sum_launches = 0
            sum_data_b = 0

            for (u in seen) {
                if (!(u ~ /^u0a/)) continue
                bmah = est[u] + 0
                fgt = (fg_top[u] > 0) ? fg_top[u] : (fg_act[u] + 0)
                fgst = fgs[u] + 0
                bgo = bg_only[u] + 0
                bgt = fgst + bgo
                wb = wifi[u] + 0
                mb = mob[u] + 0
                db = wb + mb
                ln = launches[u] + 0
                if (ln == 0 && fgt >= 5) ln = 1

                sum_u_mah += bmah
                sum_launches += ln
                sum_data_b += db

                if (bmah >= 5 || fgt >= 30 || db >= 1048576 || ln > 0) {
                    pct = (cap_mah > 0) ? (bmah * 100.0 / cap_mah) : 0
                    pct_hr = 0
                    if (fgt >= 600 || (fgt >= 60 && bgt <= fgt * 3)) {
                        pct_hr = pct / (fgt / 3600.0)
                    } else if ((fgt + bgt) >= 300) {
                        pct_hr = pct / ((fgt + bgt) / 3600.0)
                    }
                    p_cnt++
                    pow_uid[p_cnt] = u
                    pow_pkg[p_cnt] = (u in umap) ? umap[u] : u
                    pow_mah[p_cnt] = bmah
                    pow_pct[p_cnt] = pct
                    pow_phr[p_cnt] = pct_hr
                    pow_fg[p_cnt] = fgt
                    pow_bg[p_cnt] = bgt
                    pow_fgs[p_cnt] = fgst
                    pow_bgo[p_cnt] = bgo
                    pow_ln[p_cnt] = ln
                    pow_wb[p_cnt] = wb
                    pow_mb[p_cnt] = mb
                    pow_db[p_cnt] = db
                    pow_cpu[p_cnt] = cpu_s[u] + 0
                }
            }

            for (i = 1; i <= p_cnt; i++) {
                for (j = i + 1; j <= p_cnt; j++) {
                    if (pow_mah[j] > pow_mah[i]) {
                        tu = pow_uid[i]; pow_uid[i] = pow_uid[j]; pow_uid[j] = tu
                        tp = pow_pkg[i]; pow_pkg[i] = pow_pkg[j]; pow_pkg[j] = tp
                        t = pow_mah[i]; pow_mah[i] = pow_mah[j]; pow_mah[j] = t
                        t = pow_pct[i]; pow_pct[i] = pow_pct[j]; pow_pct[j] = t
                        t = pow_phr[i]; pow_phr[i] = pow_phr[j]; pow_phr[j] = t
                        t = pow_fg[i]; pow_fg[i] = pow_fg[j]; pow_fg[j] = t
                        t = pow_bg[i]; pow_bg[i] = pow_bg[j]; pow_bg[j] = t
                        t = pow_fgs[i]; pow_fgs[i] = pow_fgs[j]; pow_fgs[j] = t
                        t = pow_bgo[i]; pow_bgo[i] = pow_bgo[j]; pow_bgo[j] = t
                        t = pow_ln[i]; pow_ln[i] = pow_ln[j]; pow_ln[j] = t
                        t = pow_wb[i]; pow_wb[i] = pow_wb[j]; pow_wb[j] = t
                        t = pow_mb[i]; pow_mb[i] = pow_mb[j]; pow_mb[j] = t
                        t = pow_db[i]; pow_db[i] = pow_db[j]; pow_db[j] = t
                        t = pow_cpu[i]; pow_cpu[i] = pow_cpu[j]; pow_cpu[j] = t
                    }
                }
            }

            other_mah = (act_mah > sum_u_mah) ? (act_mah - sum_u_mah) : 0
            printf "\"app_summary\":{\"since_unplug_sec\":%.0f,\"capacity_mah\":%.0f,\"actual_drain_mah\":%.0f,\"other_drain_mah\":%.0f,\"total_launches\":%d,\"total_data_bytes\":%.0f},", on_batt, cap_mah, act_mah, other_mah, sum_launches, sum_data_b

            top_p = (p_cnt > 30) ? 30 : p_cnt
            printf "\"app_power\":["
            for (i = 1; i <= top_p; i++) {
                if (i > 1) printf ","
                printf "{\"uid\":\"%s\",\"pkg\":\"%s\",\"mah\":%.1f,\"pct\":%.1f,\"pct_hr\":%.1f,\"fg_sec\":%.0f,\"bg_sec\":%.0f,\"fgs_sec\":%.0f,\"bg_only_sec\":%.0f,\"launches\":%d,\"wifi_bytes\":%.0f,\"mobile_bytes\":%.0f,\"data_bytes\":%.0f,\"cpu_sec\":%.0f}", jesc(pow_uid[i]), jesc(pow_pkg[i]), pow_mah[i], pow_pct[i], pow_phr[i], pow_fg[i], pow_bg[i], pow_fgs[i], pow_bgo[i], pow_ln[i], pow_wb[i], pow_mb[i], pow_db[i], pow_cpu[i]
            }
            printf "],\"partial_wakelocks\":["
            for (i = 1; i <= w_cnt; i++) {
                if (i > 1) printf ","
                printf "{\"pkg\":\"%s\",\"tag\":\"%s\",\"duration\":\"%s\",\"times\":%d}", jesc(wl_pkg[i]), jesc(wl_tag[i]), jesc(wl_dur[i]), wl_times[i]
            }
            printf "]"
        }
    ')"
    [ -n "$bs_json" ] || bs_json='"app_summary":{},"app_power":[],"partial_wakelocks":[]'

    cat <<EOF
{
  "ok": true,
  "health_sessions": $sessions_json,
  "hw_wakelocks": $hw_json,
  $bs_json
}
EOF
}

cmd_set_conf() {
    key="$1"; val="$2"
    [ -n "$key" ] && [ -n "$val" ] || { echo '{"ok":false,"err":"missing_args"}'; return 1; }
    valid=0
    case "$key" in
        bypass_charging|charge_limit_enabled|charge_temp_limit_enabled|auto_bypass_game|bypass_notify|charge_full_notify|charge_limit_notify|bypass_auto_off_unplug|temp_warn_enabled|game_booster_enabled|game_auto_dnd|game_lock_brightness|game_thermal_unlock|game_net_boost|mobile_data_always_on|disable_blurs|auto_restrict_bg|app_freezer|battery_saver_enabled|battery_saver_auto_enabled|battery_saver_agg_doze|hibernator_enabled|hibernator_skip_media|auto_sleep_enabled|auto_sleep_radios|recycle_bin_enabled|clean_sched_enabled|f2fs_idle_gc_enabled|firewall_enabled|adblock_enabled)
            [ "$val" = "0" ] || [ "$val" = "1" ] && valid=1
            ;;
        clean_sched_days)
            is_uint_range "$val" 1 30 && valid=1
            ;;
        ui_lang)
            case "$val" in en|id) valid=1 ;; esac
            ;;
        auto_sleep_start|auto_sleep_end)
            if printf '%s' "$val" | grep -qE '^([01][0-9]|2[0-3]):[0-5][0-9]$'; then
                valid=1
            fi
            ;;
        battery_saver_level)
            case "$val" in daily|extreme) valid=1 ;; esac
            ;;
        battery_saver_auto_pct)
            is_uint_range "$val" 10 40 && valid=1
            ;;
        hibernator_mode)
            case "$val" in deep|soft) valid=1 ;; esac
            ;;
        hibernator_delay_min)
            is_uint_range "$val" 1 30 && valid=1
            ;;
        charge_limit_stop)
            is_uint_range "$val" 50 99 && valid=1
            ;;
        charge_limit_resume)
            is_uint_range "$val" 20 98 && valid=1
            ;;
        charge_temp_limit_c)
            is_uint_range "$val" 36 48 && valid=1
            ;;
        temp_warn_c)
            is_uint_range "$val" 38 50 && valid=1
            ;;
        charge_current_limit_ma)
            if [ "$val" = "0" ] || is_uint_range "$val" 500 12000; then valid=1; fi
            ;;
        game_mode_level)
            [ "$val" = "max" ] && val="competitive"
            case "$val" in lite|balanced_plus|competitive) valid=1 ;; esac
            ;;
        anim_scale)
            if _an="$(norm_anim_scale "$val")"; then
                val="$_an"
                valid=1
            fi
            ;;
        scroll_mode)
            case "$val" in stock|long_glide|smooth|silky|snappy) valid=1 ;; esac
            ;;
        touch_slop_mode)
            case "$val" in stock|responsive) valid=1 ;; esac
            ;;
        kernel_profile)
            case "$val" in flow_default|custom) valid=1 ;; esac
            ;;
        adblock_mode)
            case "$val" in dns|hosts) valid=1 ;; esac
            ;;
        adblock_dns_host)
            val="$(printf '%s' "$val" | tr 'A-Z' 'a-z')"
            if [ -n "$val" ] && [ "${#val}" -le 253 ]; then
                case "$val" in
                    *[!a-z0-9.-]*) ;;
                    *)
                        printf '%s\n' "$val" | grep -qE '^[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?(\.[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?)+$' && \
                            printf '%s\n' "$val" | grep -qE '\.[a-z0-9-]*[a-z][a-z0-9-]*$' && valid=1
                        ;;
                esac
            fi
            ;;
    esac
    [ "$valid" = "1" ] || { echo '{"ok":false,"err":"invalid_value"}'; return 1; }
    if [ "$key" = "charge_limit_stop" ]; then
        _cur_res="$(get_conf charge_limit_resume 70)"
        case "$_cur_res" in ''|*[!0-9]*) _cur_res=70 ;; esac
        if [ "$_cur_res" -ge "$val" ] 2>/dev/null; then
            _new_res=$((val - 2))
            [ "$_new_res" -lt 20 ] && _new_res=20
            put_conf "charge_limit_resume" "$_new_res"
        fi
    elif [ "$key" = "charge_limit_resume" ]; then
        _cur_stop="$(get_conf charge_limit_stop 80)"
        case "$_cur_stop" in ''|*[!0-9]*) _cur_stop=80 ;; esac
        if [ "$val" -ge "$_cur_stop" ] 2>/dev/null; then
            val=$((_cur_stop - 2))
            [ "$val" -lt 20 ] && val=20
        fi
    fi
    _prev_val="$(get_conf "$key" "")"
    if [ -z "$_prev_val" ]; then
        case "$key" in
            adblock_mode)
                if command -v _adblock_effective_mode >/dev/null 2>&1; then
                    _prev_val="$(_adblock_effective_mode)"
                else
                    [ "$(get_conf adblock_enabled 0)" = "1" ] && _prev_val="hosts" || _prev_val="dns"
                fi
                ;;
            adblock_dns_host)
                _prev_val="dns.adguard-dns.com"
                ;;
        esac
    fi
    if [ "$key" = "adblock_enabled" ] && [ "$val" = "1" ] && [ "$_prev_val" != "1" ]; then
        if [ -z "$(get_conf adblock_mode "")" ]; then
            put_conf "adblock_mode" "dns" >/dev/null 2>&1 || true
        fi
    fi
    put_conf "$key" "$val"
    if ! pending="$(apply_rom_key "$key" "$val")"; then
        [ -n "$_prev_val" ] && put_conf "$key" "$_prev_val" >/dev/null 2>&1 || true
        printf '%s\n' "{\"ok\":false,\"err\":\"overlay_apply_failed\",\"key\":\"$(json_esc "$key")\"}"
        return 1
    fi
    if [ "$key" = "bypass_notify" ] && [ "$val" = "0" ]; then
        cmd_notify_bypass clear >/dev/null 2>&1
    fi
    if [ "$key" = "charge_full_notify" ] && [ "$val" = "0" ]; then
        cmd_notify_charge_alert clear_full >/dev/null 2>&1
    fi
    if [ "$key" = "charge_limit_notify" ] && [ "$val" = "0" ]; then
        cmd_notify_charge_alert clear_limit >/dev/null 2>&1
    fi
    if [ "$key" = "temp_warn_enabled" ] && [ "$val" = "0" ]; then
        cmd_notify_temp_warn clear >/dev/null 2>&1
    fi
    if [ "$key" = "charge_temp_limit_enabled" ] && [ "$val" = "0" ]; then
        cmd_notify_charge_alert clear_thermal_guard >/dev/null 2>&1
    fi
    if [ "$key" = "firewall_enabled" ]; then
        _apply_out="$(cmd_firewall_apply 2>/dev/null)"
        if [ $? -ne 0 ]; then
            [ "$val" = "1" ] && put_conf "$key" "0" >/dev/null 2>&1 || true
            [ -n "$_apply_out" ] || _apply_out='{"ok":false,"err":"firewall_apply_failed"}'
            printf '%s\n' "$_apply_out"
            return 1
        fi
    fi
    if [ "$key" = "adblock_enabled" ]; then
        _apply_out="$(cmd_adblock_apply 2>/dev/null)"
        if [ $? -ne 0 ]; then
            [ "$val" = "1" ] && put_conf "$key" "0" >/dev/null 2>&1 || true
            [ -n "$_apply_out" ] || _apply_out='{"ok":false,"err":"adblock_apply_failed"}'
            printf '%s\n' "$_apply_out"
            return 1
        fi
    fi
    if [ "$key" = "adblock_mode" ] || [ "$key" = "adblock_dns_host" ]; then
        if [ "$(get_conf adblock_enabled 0)" = "1" ]; then
            _need_adb_apply=1
            if [ "$key" = "adblock_dns_host" ] && command -v _adblock_effective_mode >/dev/null 2>&1 && [ "$(_adblock_effective_mode)" != "dns" ]; then
                _need_adb_apply=0
            fi
            if [ "$_need_adb_apply" = "1" ]; then
                _apply_out="$(cmd_adblock_apply 2>/dev/null)"
                if [ $? -ne 0 ]; then
                    [ -n "$_prev_val" ] && put_conf "$key" "$_prev_val" >/dev/null 2>&1 || true
                    if [ -n "$_prev_val" ] && [ "$_prev_val" != "$val" ]; then
                        cmd_adblock_apply >/dev/null 2>&1 || true
                    fi
                    [ -n "$_apply_out" ] || _apply_out='{"ok":false,"err":"adblock_apply_failed"}'
                    printf '%s\n' "$_apply_out"
                    return 1
                fi
            fi
        fi
    fi
    printf '%s\n' "{\"ok\":true,\"key\":\"$(json_esc "$key")\",\"value\":\"$(json_esc "$val")\",\"pending_reboot\":$pending}"
}

read_kernel_target_live() {
    case "$1" in
        cpu_little_gov) [ -n "$CPU_LITTLE_DIR" ] && [ -r "$CPU_LITTLE_DIR/scaling_governor" ] && read_str "$CPU_LITTLE_DIR/scaling_governor" ;;
        cpu_little_min) [ -n "$CPU_LITTLE_DIR" ] && [ -r "$CPU_LITTLE_DIR/scaling_min_freq" ] && read_num "$CPU_LITTLE_DIR/scaling_min_freq" ;;
        cpu_little_max) [ -n "$CPU_LITTLE_DIR" ] && [ -r "$CPU_LITTLE_DIR/scaling_max_freq" ] && read_num "$CPU_LITTLE_DIR/scaling_max_freq" ;;
        cpu_big_gov)    [ -n "$CPU_BIG_DIR" ] && [ -r "$CPU_BIG_DIR/scaling_governor" ] && read_str "$CPU_BIG_DIR/scaling_governor" ;;
        cpu_big_min)    [ -n "$CPU_BIG_DIR" ] && [ -r "$CPU_BIG_DIR/scaling_min_freq" ] && read_num "$CPU_BIG_DIR/scaling_min_freq" ;;
        cpu_big_max)    [ -n "$CPU_BIG_DIR" ] && [ -r "$CPU_BIG_DIR/scaling_max_freq" ] && read_num "$CPU_BIG_DIR/scaling_max_freq" ;;
        gpu_gov)        [ -n "$GPU_GOV_PATH" ] && [ -r "$GPU_GOV_PATH" ] && read_str "$GPU_GOV_PATH" ;;
        gpu_min)        [ -n "$GPU_MIN_PATH" ] && [ -r "$GPU_MIN_PATH" ] && read_num "$GPU_MIN_PATH" ;;
        gpu_max)        [ -n "$GPU_MAX_PATH" ] && [ -r "$GPU_MAX_PATH" ] && read_num "$GPU_MAX_PATH" ;;
        io_sched)       [ -n "$IO_SCHED_PATH" ] && [ -r "$IO_SCHED_PATH" ] && read_str "$IO_SCHED_PATH" | sed -nE 's/.*\[([^]]+)\].*/\1/p' ;;
        tcp_cc)         [ -r /proc/sys/net/ipv4/tcp_congestion_control ] && read_str /proc/sys/net/ipv4/tcp_congestion_control ;;
    esac
}

cmd_set_kernel() {
    _sk_t="$1"; _sk_v="$2"
    write_kernel_target "$_sk_t" "$_sk_v"
    _sk_rc=$?
    if [ "$_sk_rc" -ne 0 ]; then
        _sk_err="invalid_kernel_value"
        [ "$_sk_rc" -eq 2 ] && _sk_err="kernel_write_denied"
        _sk_live="$(read_kernel_target_live "$_sk_t" 2>/dev/null | tr -d '\r\n')"
        printf '%s\n' "{\"ok\":false,\"err\":\"$_sk_err\",\"target\":\"$(json_esc "$_sk_t")\",\"live\":\"$(json_esc "$_sk_live")\"}"
        return 1
    fi
    if [ "$(get_conf kernel_profile flow_default)" != "custom" ] && [ -r "$STOCK_TUNING" ]; then
        while IFS='=' read -r _stk _stv; do
            [ -n "$_stk" ] && [ -n "$_stv" ] || continue
            case "$_stk" in
                cpu_little_gov|cpu_little_min|cpu_little_max|cpu_big_gov|cpu_big_min|cpu_big_max|gpu_gov|gpu_min|gpu_max|io_sched|tcp_cc)
                    put_conf "$_stk" "$_stv"
                    ;;
            esac
        done < "$STOCK_TUNING"
    fi
    put_conf "kernel_profile" "custom"
    put_conf "$_sk_t" "$_sk_v"
    printf '%s\n' "{\"ok\":true,\"target\":\"$(json_esc "$_sk_t")\",\"value\":\"$(json_esc "$_sk_v")\"}"
}

cmd_restore_flow_kernel() {
    if [ -r "$STOCK_TUNING" ]; then
        for _pass in gov_max min_other; do
            while IFS='=' read -r _sk _sv; do
                [ -n "$_sk" ] && [ -n "$_sv" ] || continue
                if [ "$_pass" = "gov_max" ]; then
                    case "$_sk" in
                        cpu_little_gov|cpu_little_max|cpu_big_gov|cpu_big_max|gpu_gov|gpu_max|io_sched|tcp_cc)
                            write_kernel_target "$_sk" "$_sv" >/dev/null 2>&1 || true
                            put_conf "$_sk" "$_sv"
                            ;;
                    esac
                else
                    case "$_sk" in
                        cpu_little_min|cpu_big_min|gpu_min)
                            write_kernel_target "$_sk" "$_sv" >/dev/null 2>&1 || true
                            put_conf "$_sk" "$_sv"
                            ;;
                    esac
                fi
            done < "$STOCK_TUNING"
        done
        if [ "$HAS_KGSL_KNOBS" = "1" ]; then
            echo 0 > "$KGSL_DIR/force_bus_on" 2>/dev/null || true
            echo 0 > "$KGSL_DIR/force_clk_on" 2>/dev/null || true
        fi
        put_conf kernel_profile flow_default
        echo '{"ok":true}'
        return 0
    fi

    if [ "$IS_MIATOLL" = "1" ]; then
        _lmin=""
        if [ -n "$CPU_LITTLE_DIR" ] && [ -r "$CPU_LITTLE_DIR/scaling_available_frequencies" ]; then
            _lmin="$(awk '{for(i=1;i<=NF;i++){v=$i+0; if($i~/^[0-9]+$/ && v>0 && (m==0 || v<m)) m=v}} END{if(m>0) printf "%.0f", m}' "$CPU_LITTLE_DIR/scaling_available_frequencies" 2>/dev/null)"
        fi
        case "$_lmin" in
            ''|0|*[!0-9]*) _lmin=576000 ;;
        esac
        write_kernel_target cpu_little_gov schedutil
        write_kernel_target cpu_little_min "$_lmin"
        write_kernel_target cpu_little_max 1804800
        write_kernel_target cpu_big_gov schedutil
        write_kernel_target cpu_big_min 652800
        write_kernel_target cpu_big_max 2323200
        write_kernel_target gpu_gov msm-adreno-tz
        write_kernel_target gpu_min 267000000
        write_kernel_target gpu_max 750000000
        if [ "$HAS_KGSL_KNOBS" = "1" ]; then
            echo 0 > "$KGSL_DIR/force_bus_on" 2>/dev/null
            echo 0 > "$KGSL_DIR/force_clk_on" 2>/dev/null
        fi
        write_kernel_target io_sched deadline
        write_kernel_target tcp_cc bbr

        put_conf kernel_profile flow_default
        put_conf cpu_little_gov schedutil
        put_conf cpu_little_min "$_lmin"
        put_conf cpu_little_max 1804800
        put_conf cpu_big_gov schedutil
        put_conf cpu_big_min 652800
        put_conf cpu_big_max 2323200
        put_conf gpu_gov msm-adreno-tz
        put_conf gpu_min 267000000
        put_conf gpu_max 750000000
        put_conf io_sched deadline
        put_conf tcp_cc bbr
    else
        put_conf kernel_profile flow_default
    fi
    echo '{"ok":true}'
}

cmd_set_kcal() {
    r="$1"; g="$2"; b="$3"; sat="$4"; cont="$5"; val="$6"; preset="${7:-custom}"
    case "$preset" in
        stock|vivid|warm|crisp|custom) ;;
        *) printf '%s\n' '{"ok":false,"err":"invalid_preset"}'; return 1 ;;
    esac
    for c in "$r" "$g" "$b"; do
        is_uint_range "$c" 20 256 || { printf '%s\n' '{"ok":false,"err":"invalid_rgb"}'; return 1; }
    done
    for p in "$sat" "$cont" "$val"; do
        is_uint_range "$p" 128 383 || { printf '%s\n' '{"ok":false,"err":"invalid_kcal_param"}'; return 1; }
    done
    write_kcal_values "$r" "$g" "$b" "$sat" "$cont" "$val" || { printf '%s\n' '{"ok":false,"err":"kcal_unsupported"}'; return 1; }
    put_conf kcal_preset "$preset"
    put_conf kcal_r "$r"
    put_conf kcal_g "$g"
    put_conf kcal_b "$b"
    put_conf kcal_sat "$sat"
    put_conf kcal_cont "$cont"
    put_conf kcal_val "$val"
    echo '{"ok":true}'
}

cmd_list_apps() {
    ensure_runtime_files
    {
        awk 'NF>0 && !/^#/ {print "GAME:" $1}' "$GLIST"
        [ -r "$GAME_PKGS_FILE" ] && awk 'NF>0 {print "ISGAME:" $1}' "$GAME_PKGS_FILE"
        dumpsys game 2>/dev/null | cat
        echo "===FLOW_PM==="
        pm list packages -3 2>/dev/null | sed 's/^package://; s/\r$//' | sort
    } | awk -v ds_sup="${GAME_DOWNSCALE_SUPPORTED:-1}" '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        BEGIN { phase = 0; cur_pkg = ""; n = 0 }
        $0 == "===FLOW_PM===" { phase = 1; next }
        phase == 0 && /^GAME:/ {
            split(substr($0, 6), gp, ":")
            if (gp[1] != "") {
                g[gp[1]] = 1
                if (gp[2] != "") {
                    pr[gp[1]] = (gp[2] == "max") ? "competitive" : gp[2]
                }
            }
            next
        }
        phase == 0 && /^ISGAME:/ {
            p = substr($0, 8)
            gsub(/\r/, "", p)
            if (p != "") ig[p] = 1
            next
        }
        phase == 0 && /\[Name:[^ ]+ .*Scaling:[0-9.]+/ {
            line = $0
            sub(/.*\[Name:/, "", line)
            p = line; sub(/ .*/, "", p)
            sub(/.*Scaling:/, "", line)
            sub(/[,}\]].*/, "", line)
            if (p != "" && line != "") { ds[p] = line; ig[p] = 1 }
            next
        }
        phase == 0 && /\[Name:[^ ]+/ {
            line = $0
            sub(/.*\[Name:/, "", line)
            p = line; sub(/[ ,}\]].*/, "", p)
            if (p != "") ig[p] = 1
            next
        }
        phase == 1 && NF > 0 {
            pkg = $1
            n++
            pkgs[n] = pkg
        }
        END {
            printf "{\"ok\":true,\"apps\":["
            for (i = 1; i <= n; i++) {
                p = pkgs[i]
                in_g = (p in g) ? "true" : "false"
                is_g = (p in ig) ? "true" : "false"
                ds_ok = (ds_sup == "1" && (p in ig)) ? "true" : "false"
                pval = (p in pr) ? pr[p] : "default"
                dval = (p in ds) ? ds[p] : "1.0"
                if (i > 1) printf ","
                printf "{\"pkg\":\"%s\",\"in_game\":%s,\"is_game\":%s,\"downscale_ok\":%s,\"profile\":\"%s\",\"downscale\":\"%s\"}", jesc(p), in_g, is_g, ds_ok, jesc(pval), jesc(dval)
            }
            printf "]}"
        }
    '
}

cmd_game_toggle() {
    pkg="$1"; action="$2"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    ensure_runtime_files
    cfg_lock
    if [ "$action" = "add" ]; then
        if ! awk -v p="$pkg" 'NF>0 && !/^#/ && ($1 == p || index($1, p ":") == 1) { found=1 } END { exit !found }' "$GLIST" 2>/dev/null; then
            echo "$pkg" >> "$GLIST"
        fi
    elif [ "$action" = "remove" ]; then
        awk -v p="$pkg" '!($1 == p || index($1, p ":") == 1)' "$GLIST" > "$GLIST.tmp.$$" 2>/dev/null && mv -f "$GLIST.tmp.$$" "$GLIST"
        chmod 644 "$GLIST" 2>/dev/null
        cfg_unlock
        cmd game reset "$pkg" >/dev/null 2>&1
        echo "{\"ok\":true,\"pkg\":\"$pkg\",\"action\":\"$action\"}"
        return 0
    else
        cfg_unlock
        echo '{"ok":false,"err":"invalid_action"}'; return 1
    fi
    cfg_unlock
    echo "{\"ok\":true,\"pkg\":\"$pkg\",\"action\":\"$action\"}"
}

cmd_game_profile() {
    pkg="$1"; prof="$2"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    [ "$prof" = "max" ] && prof="competitive"
    case "$prof" in
        default|lite|balanced_plus|competitive) ;;
        *) echo '{"ok":false,"err":"invalid_profile"}'; return 1 ;;
    esac
    ensure_runtime_files
    new_line="$pkg"
    [ "$prof" != "default" ] && new_line="${pkg}:${prof}"
    cfg_lock
    awk -v p="$pkg" -v nl="$new_line" '
        BEGIN { done=0 }
        NF>0 && !/^#/ && ($1 == p || index($1, p ":") == 1) {
            if (!done) { print nl; done=1 }
            next
        }
        { print $0 }
        END { if (!done) print nl }
    ' "$GLIST" > "$GLIST.tmp.$$" 2>/dev/null && mv -f "$GLIST.tmp.$$" "$GLIST"
    chmod 644 "$GLIST" 2>/dev/null
    cfg_unlock
    echo "{\"ok\":true,\"pkg\":\"$pkg\",\"profile\":\"$prof\"}"
}

cmd_game_downscale() {
    pkg="$1"; scale="$2"
    if [ "${SDK_INT:-0}" -gt 0 ] && [ "${SDK_INT:-0}" -lt 33 ]; then
        echo '{"ok":false,"err":"requires_android_13"}'
        return 1
    fi
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    case "$scale" in
        1.0|disable)
            _gd_out="$(cmd game set --downscale disable "$pkg" 2>&1)"
            if [ $? -ne 0 ]; then
                case "$(printf '%s' "$_gd_out" | tr 'A-Z' 'a-z')" in
                    *"not of game type"*|*"is not a game"*) echo '{"ok":false,"err":"not_a_game"}'; return 1 ;;
                esac
                _gd_out="$(cmd game set --mode performance --downscale disable "$pkg" 2>&1 || true)"
            fi
            _gd_rst="$(cmd game reset "$pkg" 2>&1)" || {
                case "$(printf '%s\n%s' "$_gd_out" "$_gd_rst" | tr 'A-Z' 'a-z')" in
                    *"not of game type"*|*"is not a game"*) echo '{"ok":false,"err":"not_a_game"}' ;;
                    *) echo '{"ok":false,"err":"game_cmd_failed"}' ;;
                esac
                return 1
            }
            ;;
        0.9|0.85|0.8|0.75|0.7|0.65)
            _gd_ok=0
            _gd_out=""
            if [ "${SDK_INT:-0}" -eq 33 ]; then
                _gd_out="$(cmd game set --mode performance --downscale "$scale" "$pkg" 2>&1)" &&
                    cmd game mode performance "$pkg" >/dev/null 2>&1 && _gd_ok=1
            else
                _gd_out="$(cmd game set --downscale "$scale" "$pkg" 2>&1)"
                if [ $? -eq 0 ] && cmd game mode custom "$pkg" >/dev/null 2>&1; then
                    _gd_ok=1
                else
                    case "$(printf '%s' "$_gd_out" | tr 'A-Z' 'a-z')" in
                        *"not of game type"*|*"is not a game"*) echo '{"ok":false,"err":"not_a_game"}'; return 1 ;;
                    esac
                    _gd_out="$(cmd game set --mode performance --downscale "$scale" "$pkg" 2>&1)" &&
                        cmd game mode performance "$pkg" >/dev/null 2>&1 && _gd_ok=1
                fi
            fi
            if [ "$_gd_ok" != "1" ]; then
                case "$(printf '%s' "$_gd_out" | tr 'A-Z' 'a-z')" in
                    *"not of game type"*|*"is not a game"*) echo '{"ok":false,"err":"not_a_game"}' ;;
                    *) echo '{"ok":false,"err":"game_cmd_failed"}' ;;
                esac
                return 1
            fi
            ;;
        *)
            echo '{"ok":false,"err":"invalid_scale"}'; return 1
            ;;
    esac
    echo "{\"ok\":true,\"pkg\":\"$pkg\",\"scale\":\"$scale\"}"
}

detect_f2fs_data_dir() {
    if [ -n "$F2FS_SYSFS_DIR" ] && [ -w "$F2FS_SYSFS_DIR/gc_urgent" ]; then
        printf '%s' "$F2FS_SYSFS_DIR"
        return 0
    fi
    _dev="$(awk '$2=="/data" && $3=="f2fs" {print $1; exit}' /proc/mounts 2>/dev/null)"
    [ -n "$_dev" ] || return 1
    _real="$(readlink -f "$_dev" 2>/dev/null)"
    [ -n "$_real" ] || _real="$_dev"
    _base="${_real##*/}"
    [ -n "$_base" ] && [ -w "/sys/fs/f2fs/$_base/gc_urgent" ] || return 1
    printf '/sys/fs/f2fs/%s' "$_base"
    return 0
}

write_f2fs_gc_sh() {
    _gp="$1"; _gv="$2"
    [ -w "$_gp" ] || return 1
    _gi=0
    while [ "$_gi" -lt 3 ]; do
        if printf '%s\n' "$_gv" > "$_gp" 2>/dev/null; then
            return 0
        fi
        _gi=$((_gi + 1))
        sleep 0.05 2>/dev/null || sleep 1
    done
    return 1
}

read_batt_temp_tenths_sh() {
    _bt="$(awk -F= '$1=="POWER_SUPPLY_TEMP"{print $2+0; exit}' "$BATT_UEVENT" 2>/dev/null)"
    if [ -z "$_bt" ] && [ -r /sys/class/power_supply/battery/temp ]; then
        _bt="$(read_num /sys/class/power_supply/battery/temp 0)"
    fi
    printf '%s' "${_bt:-0}"
}

cmd_maintenance() {
    targets="$({
        pm list packages -3 2>/dev/null | sed 's/^package://'
        echo "===FLOW_DEX==="
        dumpsys package dexopt 2>/dev/null | cat
    } | awk '
        BEGIN { phase = 0 }
        $0 == "===FLOW_DEX===" { phase = 1; next }
        phase == 0 && NF > 0 { p3[$1]=1; next }
        phase == 1 && /^  \[/ {
            cur=$0; sub(/^  \[/, "", cur); sub(/\].*/, "", cur)
            next
        }
        phase == 1 && /status=verify/ && (cur in p3) {
            if (!(cur in seen)) {
                seen[cur]=1
                print cur
            }
        }
    ')"

    total_t=0
    for p in $targets; do total_t=$((total_t + 1)); done
    t0="$(date +%s 2>/dev/null || echo 0)"
    checked=0
    compiled=0
    for p in $targets; do
        [ "$checked" -ge 15 ] && break
        now_t="$(date +%s 2>/dev/null || echo "$t0")"
        [ "$t0" -gt 0 ] && [ $((now_t - t0)) -ge 45 ] && break
        checked=$((checked + 1))
        if cmd package compile -m speed-profile "$p" >/dev/null 2>&1; then
            compiled=$((compiled + 1))
        fi
    done
    remaining=$((total_t - checked))
    [ "$remaining" -lt 0 ] && remaining=0

    fstrim_res="ok"
    sm fstrim >/dev/null 2>&1 || fstrim_res="skipped"

    f2fs_gc="unsupported"
    f2fs_dirty_before=0
    f2fs_dirty_after=0
    _f2fs_dir="$(detect_f2fs_data_dir 2>/dev/null)"
    if [ -n "$_f2fs_dir" ] && [ -w "$_f2fs_dir/gc_urgent" ]; then
        f2fs_dirty_before="$(read_num "$_f2fs_dir/dirty_segments" 0)"
        f2fs_dirty_after="$f2fs_dirty_before"
        _bt_gc="$(read_batt_temp_tenths_sh)"
        if [ "$f2fs_dirty_before" -le 20 ] 2>/dev/null; then
            f2fs_gc="clean"
        elif [ "$_bt_gc" -ge 420 ] 2>/dev/null; then
            f2fs_gc="skipped_temp"
        elif write_f2fs_gc_sh "$_f2fs_dir/gc_urgent" 1; then
            f2fs_gc="done"
            _gc_i=0
            while [ "$_gc_i" -lt 6 ]; do
                sleep 2
                _gc_i=$((_gc_i + 1))
                _cur_d="$(read_num "$_f2fs_dir/dirty_segments" -1)"
                [ "$_cur_d" -ge 0 ] 2>/dev/null && f2fs_dirty_after="$_cur_d"
                if [ "$_cur_d" -ge 0 ] 2>/dev/null && [ "$_cur_d" -le 20 ] 2>/dev/null; then
                    f2fs_gc="clean"
                    break
                fi
                _bt_gc="$(read_batt_temp_tenths_sh)"
                if [ "$_bt_gc" -ge 420 ] 2>/dev/null; then
                    f2fs_gc="aborted_temp"
                    break
                fi
            done
            write_f2fs_gc_sh "$_f2fs_dir/gc_urgent" 0 || true
            _after_d="$(read_num "$_f2fs_dir/dirty_segments" -1)"
            [ "$_after_d" -ge 0 ] 2>/dev/null && f2fs_dirty_after="$_after_d"
        else
            f2fs_gc="skipped"
        fi
    fi

    echo "{\"ok\":true,\"checked\":$checked,\"compiled\":$compiled,\"remaining\":$remaining,\"fstrim\":\"$fstrim_res\",\"f2fs_gc\":\"$f2fs_gc\",\"f2fs_dirty_before\":$f2fs_dirty_before,\"f2fs_dirty_after\":$f2fs_dirty_after}"
}

is_screen_on_sh() {
    if [ -n "$BACKLIGHT_PATH" ] && [ -r "$BACKLIGHT_PATH" ]; then
        _br="$(read_num "$BACKLIGHT_PATH" -1)"
        if [ "$_br" -ge 0 ] 2>/dev/null; then
            [ "$_br" -gt 0 ]
            return $?
        fi
    fi
    if [ -n "$DRM_DPMS_PATH" ] && [ -r "$DRM_DPMS_PATH" ]; then
        _dpms="$(read_str "$DRM_DPMS_PATH")"
        if [ -n "$_dpms" ]; then
            [ "$_dpms" = "On" ] || [ "$_dpms" = "on" ]
            return $?
        fi
    fi
    if dumpsys power 2>/dev/null | grep -qE "mWakefulness=Awake|Display Power: state=ON"; then
        return 0
    fi
    return 1
}

is_media_playing() {
    dumpsys media_session 2>/dev/null | cat | grep -qE "state=PlaybackState \{state=(PLAYING|3[,)])|PlaybackState \{state=3,"
}

is_tethering_active() {
    if dumpsys tethering 2>/dev/null | cat | awk '
        /Upstream wanted: true/ { f = 1 }
        /Current upstream interface\(s\):/ {
            v = $0
            sub(/^.*:[ \t]*/, "", v)
            if (v != "" && v != "null" && v != "[]") f = 1
        }
        END { exit !f }
    '; then
        return 0
    fi
    if ip link show up 2>/dev/null | grep -qE '^[0-9]+: (softap|ap_br_|rndis|bt-pan|ncm)[0-9a-zA-Z_-]*[@:]'; then
        return 0
    fi
    return 1
}

is_in_call() {
    if dumpsys telephony.registry 2>/dev/null | cat | grep -qE 'mCallState=[12]'; then
        return 0
    fi
    if dumpsys audio 2>/dev/null | cat | grep -qE 'mMode=[1234][, \]]|Audio mode: (MODE_RINGTONE|MODE_IN_CALL|MODE_IN_COMMUNICATION|MODE_CALL_SCREENING)'; then
        return 0
    fi
    if dumpsys telecom 2>/dev/null | cat | awk '
        /^  mCalls:/ { c = 1; next }
        c && /^  [A-Za-z]/ { c = 0 }
        c && /(Call\{|TC@)/ { f = 1 }
        END { exit !f }
    '; then
        return 0
    fi
    return 1
}

snap_get_kv() {
    [ -r "$1" ] || return 1
    S_K="$2" awk '{
        i = index($0, "=")
        if (i > 0 && substr($0, 1, i - 1) == ENVIRON["S_K"]) {
            print substr($0, i + 1)
            exit
        }
    }' "$1" 2>/dev/null
}

snap_set_kv() {
    [ -f "$1" ] || return 1
    S_K="$2" S_V="$3" awk '
        BEGIN { done = 0; k = ENVIRON["S_K"]; v = ENVIRON["S_V"] }
        {
            i = index($0, "=")
            if (i > 0 && substr($0, 1, i - 1) == k) {
                print k "=" v
                done = 1
                next
            }
            print
        }
        END { if (!done) print k "=" v }
    ' "$1" > "$1.tmp.$$" 2>/dev/null && mv -f "$1.tmp.$$" "$1" && chmod 600 "$1" 2>/dev/null || true
}

_FE_ADAPTIVE_KEYS="advertise_is_enabled disable_vibration disable_animation defer_full_backup defer_keyvalue_backup enable_firewall enable_datasaver disable_launch_boost enable_brightness_adjustment adjust_brightness_factor location_mode force_all_apps_standby force_background_check disable_optional_sensors disable_aod soundtrigger_mode enable_quick_doze enable_night_mode"

saver_clear_adaptive() {
    cmd power set-adaptive-power-saver-enabled false </dev/null >/dev/null 2>&1 || true
    for _ak in $_FE_ADAPTIVE_KEYS; do
        device_config clear_override battery_saver "${_ak}_adaptive" </dev/null >/dev/null 2>&1 || true
        device_config delete battery_saver "${_ak}_adaptive" </dev/null >/dev/null 2>&1 || true
    done
}

saver_apply_adaptive_daily() {
    _qd_val="${1:-false}"
    device_config put battery_saver advertise_is_enabled_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver disable_vibration_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver disable_animation_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver defer_full_backup_adaptive true </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver defer_keyvalue_backup_adaptive true </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver enable_firewall_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver enable_datasaver_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver disable_launch_boost_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver enable_brightness_adjustment_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver adjust_brightness_factor_adaptive 1.0 </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver location_mode_adaptive 4 </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver force_all_apps_standby_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver force_background_check_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver disable_optional_sensors_adaptive true </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver disable_aod_adaptive false </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver soundtrigger_mode_adaptive 1 </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver enable_quick_doze_adaptive "$_qd_val" </dev/null >/dev/null 2>&1 || true
    device_config put battery_saver enable_night_mode_adaptive false </dev/null >/dev/null 2>&1 || true
    cmd power set-adaptive-power-saver-enabled true </dev/null >/dev/null 2>&1
}

saver_extreme_constants_str() {
    _qd_b="${1:-false}"
    printf 'advertise_is_enabled=true,disable_vibration=false,disable_animation=false,defer_full_backup=true,defer_keyvalue_backup=true,enable_firewall=true,enable_datasaver=false,disable_launch_boost=true,enable_brightness_adjustment=false,adjust_brightness_factor=1.0,location_mode=2,force_all_apps_standby=true,force_background_check=true,disable_optional_sensors=true,disable_aod=true,soundtrigger_mode=2,enable_quick_doze=%s,enable_night_mode=true' "$_qd_b"
}

saver_restore_bs_const() {
    [ -f "$SAVER_SNAP" ] || return 0
    _obsc="$(snap_get_kv "$SAVER_SNAP" orig_bs_const)"
    if [ "$_obsc" = "__NULL__" ] || [ -z "$_obsc" ]; then
        settings delete global battery_saver_constants </dev/null >/dev/null 2>&1 || true
    else
        settings put global battery_saver_constants "$_obsc" </dev/null >/dev/null 2>&1 || true
    fi
}

set_quick_doze_flag() {
    _qd_en="${1:-0}"
    if [ "$_qd_en" = "1" ]; then
        if [ -f "$SAVER_SNAP" ] && [ "$(snap_get_kv "$SAVER_SNAP" did_low_power)" = "1" ]; then
            settings put global battery_saver_constants "$(saver_extreme_constants_str true)" </dev/null >/dev/null 2>&1 || true
        elif [ -f "$SAVER_SNAP" ] && [ "$(snap_get_kv "$SAVER_SNAP" did_adaptive)" = "1" ]; then
            device_config put battery_saver enable_quick_doze_adaptive true </dev/null >/dev/null 2>&1 || true
        else
            cmd deviceidle force-modemanager-quickdoze true </dev/null >/dev/null 2>&1 || true
        fi
        [ -f "$SAVER_SNAP" ] && snap_set_kv "$SAVER_SNAP" did_quick_doze 1
    else
        if [ -f "$SAVER_SNAP" ] && [ "$(snap_get_kv "$SAVER_SNAP" did_low_power)" = "1" ]; then
            settings put global battery_saver_constants "$(saver_extreme_constants_str false)" </dev/null >/dev/null 2>&1 || true
        elif [ -f "$SAVER_SNAP" ] && [ "$(snap_get_kv "$SAVER_SNAP" did_adaptive)" = "1" ]; then
            device_config put battery_saver enable_quick_doze_adaptive false </dev/null >/dev/null 2>&1 || true
        else
            cmd deviceidle force-modemanager-quickdoze false </dev/null >/dev/null 2>&1 || true
        fi
        [ -f "$SAVER_SNAP" ] && snap_set_kv "$SAVER_SNAP" did_quick_doze 0
    fi
}

cmd_saver_apply() {
    ensure_runtime_files
    lvl="${1:-daily}"
    if [ ! -f "$SAVER_SNAP" ]; then
        _ws="$(settings get global wifi_scan_always_enabled 2>/dev/null | tr -d '\r\n')"
        _bs="$(settings get global ble_scan_always_enabled 2>/dev/null | tr -d '\r\n')"
        _md="$(settings get global mobile_data_always_on 2>/dev/null | tr -d '\r\n')"
        _lp="$(settings get global low_power 2>/dev/null | tr -d '\r\n')"
        _bc="$(settings get global battery_saver_constants 2>/dev/null | tr -d '\r\n')"
        case "$_ws" in ''|null|*[!0-9]*) _ws=1 ;; esac
        case "$_bs" in ''|null|*[!0-9]*) _bs=1 ;; esac
        case "$_md" in ''|null|*[!0-9]*) _md="$(get_conf mobile_data_always_on 0)" ;; esac
        case "$_lp" in ''|null|*[!0-9]*) _lp=0 ;; esac
        if [ -z "$_bc" ] || [ "$_bc" = "null" ]; then _bc="__NULL__"; fi
        cat <<EOF > "$SAVER_SNAP"
orig_wifi_scan=$_ws
orig_ble_scan=$_bs
orig_mobile_data=$_md
orig_low_power=$_lp
orig_bs_const=$_bc
did_low_power=0
did_bs_const=0
did_adaptive=0
did_quick_doze=0
applied_level=none
EOF
        chmod 600 "$SAVER_SNAP" 2>/dev/null || true
    fi
    settings put global wifi_scan_always_enabled 0 </dev/null >/dev/null 2>&1
    settings put global ble_scan_always_enabled 0 </dev/null >/dev/null 2>&1
    settings put global mobile_data_always_on 0 </dev/null >/dev/null 2>&1

    if [ "$lvl" = "extreme" ]; then
        _da="$(snap_get_kv "$SAVER_SNAP" did_adaptive)"
        if [ "$_da" = "1" ]; then
            saver_clear_adaptive
            snap_set_kv "$SAVER_SNAP" did_adaptive 0
        fi
        _dqd="$(snap_get_kv "$SAVER_SNAP" did_quick_doze)"
        _qdb="false"
        if [ "$_dqd" = "1" ] && ! is_screen_on_sh; then _qdb="true"; fi
        settings put global battery_saver_constants "$(saver_extreme_constants_str "$_qdb")" </dev/null >/dev/null 2>&1
        snap_set_kv "$SAVER_SNAP" did_bs_const 1
        cmd power set-mode 1 </dev/null >/dev/null 2>&1 || settings put global low_power 1 </dev/null >/dev/null 2>&1
        snap_set_kv "$SAVER_SNAP" did_low_power 1
        snap_set_kv "$SAVER_SNAP" applied_level extreme
    else
        _dlp="$(snap_get_kv "$SAVER_SNAP" did_low_power)"
        _olp="$(snap_get_kv "$SAVER_SNAP" orig_low_power)"
        if [ "$_dlp" = "1" ]; then
            if [ "${_olp:-0}" = "0" ]; then
                cmd power set-mode 0 </dev/null >/dev/null 2>&1 || settings put global low_power 0 </dev/null >/dev/null 2>&1
            fi
            snap_set_kv "$SAVER_SNAP" did_low_power 0
        fi
        _dbc="$(snap_get_kv "$SAVER_SNAP" did_bs_const)"
        if [ "$_dbc" = "1" ]; then
            saver_restore_bs_const
            snap_set_kv "$SAVER_SNAP" did_bs_const 0
        fi
        _dqd="$(snap_get_kv "$SAVER_SNAP" did_quick_doze)"
        _qdb="false"
        if [ "$_dqd" = "1" ] && ! is_screen_on_sh; then _qdb="true"; fi
        if saver_apply_adaptive_daily "$_qdb"; then
            snap_set_kv "$SAVER_SNAP" did_adaptive 1
        fi
        snap_set_kv "$SAVER_SNAP" applied_level daily
    fi
    printf '%s\n' "{\"ok\":true,\"level\":\"$(json_esc "$lvl")\"}"
}

cmd_saver_restore() {
    ensure_runtime_files
    set_quick_doze_flag 0
    cmd deviceidle unforce </dev/null >/dev/null 2>&1
    if [ -f "$SAVER_SNAP" ]; then
        _ws="$(snap_get_kv "$SAVER_SNAP" orig_wifi_scan)"
        _bs="$(snap_get_kv "$SAVER_SNAP" orig_ble_scan)"
        _olp="$(snap_get_kv "$SAVER_SNAP" orig_low_power)"
        _dlp="$(snap_get_kv "$SAVER_SNAP" did_low_power)"
        _dbc="$(snap_get_kv "$SAVER_SNAP" did_bs_const)"
        _da="$(snap_get_kv "$SAVER_SNAP" did_adaptive)"
        _md="$(get_conf mobile_data_always_on 0)"
        [ -n "$_ws" ] && settings put global wifi_scan_always_enabled "$_ws" </dev/null >/dev/null 2>&1
        [ -n "$_bs" ] && settings put global ble_scan_always_enabled "$_bs" </dev/null >/dev/null 2>&1
        settings put global mobile_data_always_on "$_md" </dev/null >/dev/null 2>&1
        [ "$_da" = "1" ] && saver_clear_adaptive
        if [ "$_dlp" = "1" ]; then
            if [ "${_olp:-0}" = "1" ]; then
                cmd power set-mode 1 </dev/null >/dev/null 2>&1 || settings put global low_power 1 </dev/null >/dev/null 2>&1
            else
                cmd power set-mode 0 </dev/null >/dev/null 2>&1 || settings put global low_power 0 </dev/null >/dev/null 2>&1
            fi
        fi
        [ "$_dbc" = "1" ] && saver_restore_bs_const
        rm -f "$SAVER_SNAP"
    fi
    echo '{"ok":true}'
}

cmd_doze_enter() {
    if is_screen_on_sh; then
        echo '{"ok":true,"skipped":"screen_on"}'
        return 2
    fi
    if is_media_playing; then
        echo '{"ok":true,"skipped":"media_playing"}'
        return 2
    fi
    if is_tethering_active; then
        echo '{"ok":true,"skipped":"tethering_active"}'
        return 2
    fi
    if is_in_call; then
        echo '{"ok":true,"skipped":"in_call"}'
        return 2
    fi

    set_quick_doze_flag 1
    sleep 0.3 2>/dev/null || sleep 1

    _dout="$(cmd deviceidle force-idle deep </dev/null 2>&1)"
    _drc=$?
    _dst="$(cmd deviceidle get deep </dev/null 2>/dev/null | tr -d '\r\n')"
    _dfrc="$(cmd deviceidle get force </dev/null 2>/dev/null | tr -d '\r\n')"

    if [ "$_drc" -eq 0 ] && { [ "$_dst" = "IDLE" ] || [ "$_dst" = "IDLE_MAINTENANCE" ]; }; then
        if is_screen_on_sh; then
            set_quick_doze_flag 0
            cmd deviceidle unforce </dev/null >/dev/null 2>&1 || true
            echo '{"ok":true,"skipped":"screen_woke"}'
            return 2
        fi
        printf '{"ok":true,"doze":"deep","state":"%s","force":"%s"}\n' "$(json_esc "$_dst")" "$(json_esc "$_dfrc")"
        return 0
    fi

    set_quick_doze_flag 0
    cmd deviceidle unforce </dev/null >/dev/null 2>&1 || true
    if printf '%s' "$_dout" | grep -qi "not enabled"; then
        _reason="deep_disabled"
    elif [ "$_dst" = "QUICK_DOZE_DELAY" ] || [ "$_dst" = "INACTIVE" ]; then
        _reason="upcoming_alarm_or_blocked"
    else
        _reason="force_idle_failed"
    fi
    printf '{"ok":false,"skipped":"%s","state":"%s"}\n' "$_reason" "$(json_esc "$_dst")"
    return 3
}

cmd_doze_exit() {
    set_quick_doze_flag 0
    cmd deviceidle unforce </dev/null >/dev/null 2>&1 || true
    echo '{"ok":true,"doze":"active"}'
}

cmd_sleep_enter() {
    ensure_runtime_files
    radios="${1:-0}"
    if is_screen_on_sh; then
        echo '{"ok":true,"skipped":"screen_on"}'
        return 2
    fi
    if is_media_playing; then
        echo '{"ok":true,"skipped":"media_playing"}'
        return 2
    fi
    if is_tethering_active; then
        echo '{"ok":true,"skipped":"tethering_active"}'
        return 2
    fi
    if is_in_call; then
        echo '{"ok":true,"skipped":"in_call"}'
        return 2
    fi
    if [ ! -f "$SLEEP_SNAP" ]; then
        _ow="$(settings get global wifi_on 2>/dev/null | tr -d '\r\n')"
        _apm="$(settings get global airplane_mode_on 2>/dev/null | tr -d '\r\n')"
        _ob="$(settings get global bluetooth_on 2>/dev/null | tr -d '\r\n')"
        if [ "$_ow" = "1" ] && [ "$_apm" != "1" ]; then _ow=1; else _ow=0; fi
        case "$_ob" in 1|2) _ob=1 ;; *) _ob=0 ;; esac
        cat <<EOF > "$SLEEP_SNAP"
orig_wifi=$_ow
orig_bt=$_ob
did_wifi=0
did_bt=0
EOF
        chmod 600 "$SLEEP_SNAP" 2>/dev/null || true
    fi
    set_quick_doze_flag 1
    sleep 0.3 2>/dev/null || sleep 1
    cmd deviceidle force-idle deep </dev/null >/dev/null 2>&1 || true
    _sdst="$(cmd deviceidle get deep </dev/null 2>/dev/null | tr -d '\r\n')"
    if [ "$_sdst" != "IDLE" ] && [ "$_sdst" != "IDLE_MAINTENANCE" ]; then
        set_quick_doze_flag 0
        cmd deviceidle unforce </dev/null >/dev/null 2>&1 || true
    fi
    _dw=0; _db=0
    if [ "$radios" = "1" ]; then
        _ow="$(snap_get_kv "$SLEEP_SNAP" orig_wifi)"
        _ob="$(snap_get_kv "$SLEEP_SNAP" orig_bt)"
        if [ "$_ow" = "1" ]; then
            (cmd wifi set-wifi-enabled disabled >/dev/null 2>&1 || svc wifi disable >/dev/null 2>&1) && _dw=1
        fi
        if [ "$_ob" = "1" ]; then
            (cmd bluetooth_manager disable >/dev/null 2>&1 || svc bluetooth disable >/dev/null 2>&1) && _db=1
        fi
        [ "$_dw" = "1" ] && snap_set_kv "$SLEEP_SNAP" did_wifi 1
        [ "$_db" = "1" ] && snap_set_kv "$SLEEP_SNAP" did_bt 1
    fi
    echo "{\"ok\":true,\"sleep\":1,\"radios\":$radios,\"did_wifi\":$_dw,\"did_bt\":$_db,\"doze\":\"$(json_esc "$_sdst")\"}"
}

cmd_sleep_exit() {
    ensure_runtime_files
    set_quick_doze_flag 0
    cmd deviceidle unforce </dev/null >/dev/null 2>&1 || true
    _rw=0; _rb=0
    if [ -f "$SLEEP_SNAP" ]; then
        _ow="$(snap_get_kv "$SLEEP_SNAP" orig_wifi)"
        _ob="$(snap_get_kv "$SLEEP_SNAP" orig_bt)"
        _dw="$(snap_get_kv "$SLEEP_SNAP" did_wifi)"
        _db="$(snap_get_kv "$SLEEP_SNAP" did_bt)"
        if [ "$_dw" = "1" ] && [ "$_ow" = "1" ]; then
            (cmd wifi set-wifi-enabled enabled >/dev/null 2>&1 || svc wifi enable >/dev/null 2>&1) && _rw=1
        fi
        if [ "$_db" = "1" ] && [ "$_ob" = "1" ]; then
            (cmd bluetooth_manager enable >/dev/null 2>&1 || svc bluetooth enable >/dev/null 2>&1) && _rb=1
        fi
        rm -f "$SLEEP_SNAP"
    fi
    echo "{\"ok\":true,\"sleep\":0,\"restored_wifi\":$_rw,\"restored_bt\":$_rb}"
}

is_hib_protected() {
    [ -n "$HOME_LAUNCHER" ] && [ "$1" = "$HOME_LAUNCHER" ] && return 0
    if [ -z "${_IME_RESOLVED+x}" ]; then
        _IME_RESOLVED="$(settings get secure default_input_method 2>/dev/null | cut -d/ -f1 | tr -d '\r\n')"
        case "$_IME_RESOLVED" in *.*) ;; *) _IME_RESOLVED="$IME_PKG" ;; esac
    fi
    [ -n "$_IME_RESOLVED" ] && [ "$1" = "$_IME_RESOLVED" ] && return 0
    case "$1" in
        android|com.android.systemui|com.flow.app|com.android.phone|com.android.deskclock|com.google.android.deskclock|com.android.launcher3|com.termux|me.weishu.kernelsu|com.rifsxd.ksunext|com.sukisu.*|me.bmax.apatch|com.topjohnwu.magisk|io.github.huskydg.magisk|com.dergoogler.mmrl|io.github.a13e300.ksuwebui|*bakasu*)
            return 0 ;;
    esac
    if [ -r "$ROOT_MGR_CACHE" ]; then
        IFS='|' read -r _hp_pkg _hp_cls _hp_lbl < "$ROOT_MGR_CACHE"
        [ -n "$_hp_pkg" ] && [ "$1" = "$_hp_pkg" ] && return 0
    fi
    return 1
}

cmd_hibernate_state() {
    if [ "$1" = "prune" ]; then
        prune_uninstalled_lists
    else
        ensure_runtime_files
    fi
    apps_json="$(awk '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        BEGIN { printf "["; first=1 }
        NF>0 && !/^#/ {
            p=$1; gsub(/\r/, "", p)
            if (p != "") {
                if (!first) printf ","
                first=0
                printf "\"%s\"", jesc(p)
            }
        }
        END { printf "]" }
    ' "$HIBLIST")"

    frz_json="$(pm list packages -3 -d 2>/dev/null | sed 's/^package://; s/\r$//' | sort | awk '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); return s }
        BEGIN { printf "["; first=1 }
        NF>0 && $1 != "" {
            if (!first) printf ","
            first=0
            printf "\"%s\"", jesc($1)
        }
        END { printf "]" }
    ')"
    [ -n "$frz_json" ] || frz_json="[]"

    run_json="$("$SYS_PS" -A -o STAT=,ARGS= 2>/dev/null | awk '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        {
            if ($1 ~ /^Z/) next
            p=$2
            sub(/:.*/, "", p)
            if (p ~ /_zygote$/) next
            if (p ~ /^[a-zA-Z0-9._]+\.[a-zA-Z0-9._]+$/ && !(p in seen)) {
                seen[p]=1
                arr[++n]=p
            }
        }
        END {
            printf "["
            for (i=1; i<=n; i++) {
                if (i>1) printf ","
                printf "\"%s\"", jesc(arr[i])
            }
            printf "]"
        }
    ')"
    [ -n "$bs_json" ] || bs_json='"app_summary":{},"app_power":[],"partial_wakelocks":[]'
    [ -n "$run_json" ] || run_json="[]"

    l_ts=0; l_cnt=0; l_mode="$(get_conf hibernator_mode deep)"
    if [ -r "$HIB_LAST" ]; then
        IFS='|' read -r l_ts l_cnt l_mode _l_fg _l_med < "$HIB_LAST"
        case "$l_ts" in ''|*[!0-9]*) l_ts=0 ;; esac
        case "$l_cnt" in ''|*[!0-9]*) l_cnt=0 ;; esac
        [ -n "$l_mode" ] || l_mode="$(get_conf hibernator_mode deep)"
    fi
    printf '%s\n' "{\"ok\":true,\"apps\":$apps_json,\"frozen\":$frz_json,\"running\":$run_json,\"last_ts\":$l_ts,\"last_count\":$l_cnt,\"last_mode\":\"$(json_esc "$l_mode")\"}"
}

cmd_freeze_toggle() {
    pkg="$1"; action="$2"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    if is_hib_protected "$pkg"; then
        echo '{"ok":false,"err":"protected_pkg"}'
        return 1
    fi
    if ! pm list packages -3 2>/dev/null | sed 's/^package://; s/\r$//' | grep -Fxq "$pkg"; then
        echo '{"ok":false,"err":"not_third_party"}'
        return 1
    fi
    if [ "$action" = "freeze" ]; then
        if pm disable-user --user 0 "$pkg" </dev/null >/dev/null 2>&1; then
            am force-stop "$pkg" </dev/null >/dev/null 2>&1 || true
            echo "{\"ok\":true,\"pkg\":\"$pkg\",\"action\":\"freeze\"}"
        else
            echo '{"ok":false,"err":"freeze_failed"}'; return 1
        fi
    elif [ "$action" = "unfreeze" ]; then
        if pm enable --user 0 "$pkg" </dev/null >/dev/null 2>&1 || pm enable "$pkg" </dev/null >/dev/null 2>&1; then
            echo "{\"ok\":true,\"pkg\":\"$pkg\",\"action\":\"unfreeze\"}"
        else
            echo '{"ok":false,"err":"unfreeze_failed"}'; return 1
        fi
    else
        echo '{"ok":false,"err":"invalid_action"}'; return 1
    fi
}

cmd_doze_whitelist() {
    {
        dumpsys deviceidle whitelist 2>/dev/null | cat
        echo "===FLOW_WL3P==="
        pm list packages -3 2>/dev/null | sed 's/^package://; s/\r$//' | sort
    } | awk '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        BEGIN { ph = 0; nu = 0; ns = 0; n3 = 0 }
        $0 == "===FLOW_WL3P===" { ph = 1; next }
        ph == 0 {
            n = split($0, a, ",")
            if (n >= 2) {
                t = a[1]; pkg = a[2]
                gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", t)
                gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", pkg)
                if (pkg != "") {
                    if (t == "user") {
                        if (!(pkg in su)) { su[pkg] = 1; u[++nu] = pkg }
                    } else if (t ~ /^system/) {
                        if (!(pkg in ss)) { ss[pkg] = 1; s[++ns] = pkg }
                    }
                }
            }
            next
        }
        ph == 1 && NF > 0 {
            pkg = $1; gsub(/\r/, "", pkg)
            if (pkg != "" && !(pkg in s3)) { s3[pkg] = 1; p3[++n3] = pkg }
        }
        END {
            printf "{\"ok\":true,\"user\":["
            for (i = 1; i <= nu; i++) {
                if (i > 1) printf ","
                printf "\"%s\"", jesc(u[i])
            }
            printf "],\"system\":["
            for (i = 1; i <= ns; i++) {
                if (i > 1) printf ","
                printf "\"%s\"", jesc(s[i])
            }
            printf "],\"third_party\":["
            for (i = 1; i <= n3; i++) {
                if (i > 1) printf ","
                printf "\"%s\"", jesc(p3[i])
            }
            printf "]}"
        }
    '
}

cmd_doze_wl_toggle() {
    pkg="$1"; action="$2"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    if [ "$action" = "add" ]; then
        if cmd deviceidle whitelist "+$pkg" </dev/null >/dev/null 2>&1; then
            echo "{\"ok\":true,\"pkg\":\"$pkg\",\"action\":\"add\"}"
        else
            echo '{"ok":false,"err":"wl_add_failed"}'; return 1
        fi
    elif [ "$action" = "remove" ]; then
        _wl_status="$(dumpsys deviceidle whitelist 2>/dev/null | cat | awk -F, -v p="$pkg" '
            {
                t=$1; k=$2
                gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", t)
                gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", k)
                if (k == p) {
                    if (t == "user") has_u=1
                    else if (t ~ /^system/) has_s=1
                }
            }
            END {
                if (!has_u && has_s) print "sys_only"
                else print "ok"
            }
        ')"
        if [ "$_wl_status" = "sys_only" ]; then
            echo '{"ok":false,"err":"system_protected"}'; return 1
        fi
        if cmd deviceidle whitelist "-$pkg" </dev/null >/dev/null 2>&1; then
            echo "{\"ok\":true,\"pkg\":\"$pkg\",\"action\":\"remove\"}"
        else
            echo '{"ok":false,"err":"wl_remove_failed"}'; return 1
        fi
    else
        echo '{"ok":false,"err":"invalid_action"}'; return 1
    fi
}

cmd_hibernate_toggle() {
    pkg="$1"; action="$2"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    ensure_runtime_files
    cfg_lock
    if [ "$action" = "add" ]; then
        if is_hib_protected "$pkg"; then
            cfg_unlock
            echo '{"ok":false,"err":"protected_pkg"}'
            return 1
        fi
        if ! awk -v p="$pkg" '!/^[[:space:]]*#/ && NF>0 { line=$0; sub(/#.*/, "", line); gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", line); if (line==p) f=1 } END { exit !f }' "$HIBLIST" 2>/dev/null; then
            echo "$pkg" >> "$HIBLIST"
        fi
    elif [ "$action" = "remove" ]; then
        awk -v p="$pkg" '{ orig=$0; if (orig ~ /^[[:space:]]*#/ || orig ~ /^[[:space:]]*$/) { print orig; next }; line=orig; sub(/#.*/, "", line); gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", line); if (line != p) print orig }' "$HIBLIST" > "$HIBLIST.tmp.$$" 2>/dev/null && mv -f "$HIBLIST.tmp.$$" "$HIBLIST"
        chmod 644 "$HIBLIST" 2>/dev/null
    else
        cfg_unlock
        echo '{"ok":false,"err":"invalid_action"}'; return 1
    fi
    cfg_unlock
    echo "{\"ok\":true,\"pkg\":\"$pkg\",\"action\":\"$action\"}"
}

cmd_hibernate_now() {
    if [ "$2" = "prune" ] || [ "$1" = "prune" ]; then
        prune_uninstalled_lists
    else
        ensure_runtime_files
    fi
    req_mode="${1:-auto}"
    if [ "$req_mode" = "deep" ] || [ "$req_mode" = "soft" ]; then
        mode="$req_mode"
    else
        mode="$(get_conf hibernator_mode deep)"
    fi
    [ "$mode" = "soft" ] || mode="deep"
    skip_media="$(get_conf hibernator_skip_media 1)"

    fg_list=""
    if is_screen_on_sh && [ -n "$TOP_APP_PROCS" ] && [ -r "$TOP_APP_PROCS" ]; then
        fg_list="$(while read -r pid; do
            [ -n "$pid" ] || continue
            [ -r "/proc/$pid/oom_score_adj" ] && read -r adj < "/proc/$pid/oom_score_adj" 2>/dev/null || continue
            case "$adj" in ''|*[!-0-9]*|-) continue ;; esac
            [ "$adj" -le 200 ] 2>/dev/null || continue
            cmd="$(tr '\0' ' ' < "/proc/$pid/cmdline" 2>/dev/null | awk '{print $1}')"
            cmd="${cmd%%:*}"
            [ -n "$cmd" ] && echo "$cmd"
        done < "$TOP_APP_PROCS")"
    fi

    med_list=""
    if [ "$skip_media" = "1" ]; then
        med_list="$(dumpsys media_session 2>/dev/null | cat | awk '
            BEGIN { act = -1 }
            /package=/ {
                s=$0; sub(/.*package=/, "", s); sub(/[^a-zA-Z0-9._].*/, "", s)
                cur=s; act=-1
            }
            /active=true/ { act = 1 }
            /active=false/ { act = 0 }
            /state=PlaybackState/ && act != 0 && (/state=PLAYING/ || /state=BUFFERING/ || /state=3[,)]/ || /state=6[,)]/) {
                if (cur != "" && !(cur in mp)) { mp[cur]=1; print cur }
            }
        ')"
    fi

    run_list="$("$SYS_PS" -A -o STAT=,ARGS= 2>/dev/null | awk '{if ($1 ~ /^Z/) next; p=$2; sub(/:.*/, "", p); if (p ~ /_zygote$/) next; if (p ~ /^[a-zA-Z0-9._]+\.[a-zA-Z0-9._]+$/ && !(p in s)) {s[p]=1; print p}}')"

    hib_targets="$(awk '
        /^[[:space:]]*#/ || /^[[:space:]]*$/ { next }
        {
            sub(/#.*/, "")
            gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "")
            if ($0 != "") print $0
        }
    ' "$HIBLIST" 2>/dev/null)"

    hibernated=0
    failed=0
    skipped_fg=0
    skipped_media=0
    already_idle=0
    total_listed=0

    for pkg in $hib_targets; do
        total_listed=$((total_listed + 1))

        if is_hib_protected "$pkg"; then
            skipped_fg=$((skipped_fg + 1))
            continue
        fi
        if [ -n "$fg_list" ] && printf '%s\n' "$fg_list" | grep -Fxq "$pkg"; then
            skipped_fg=$((skipped_fg + 1))
            continue
        fi
        if [ -n "$med_list" ] && printf '%s\n' "$med_list" | grep -Fxq "$pkg"; then
            skipped_media=$((skipped_media + 1))
            continue
        fi
        if ! printf '%s\n' "$run_list" | grep -Fxq "$pkg"; then
            already_idle=$((already_idle + 1))
            continue
        fi

        if [ "$mode" = "soft" ]; then
            if [ "${SDK_INT:-0}" -ge 35 ]; then
                if am stop-app "$pkg" </dev/null >/dev/null 2>&1; then
                    am make-uid-idle "$pkg" </dev/null >/dev/null 2>&1
                    am set-inactive "$pkg" true </dev/null >/dev/null 2>&1
                    hibernated=$((hibernated + 1))
                else
                    failed=$((failed + 1))
                fi
            else
                if am kill "$pkg" </dev/null >/dev/null 2>&1; then
                    am make-uid-idle "$pkg" </dev/null >/dev/null 2>&1
                    am set-inactive "$pkg" true </dev/null >/dev/null 2>&1
                    hibernated=$((hibernated + 1))
                else
                    failed=$((failed + 1))
                fi
            fi
        else
            if am force-stop "$pkg" </dev/null >/dev/null 2>&1; then
                hibernated=$((hibernated + 1))
            else
                failed=$((failed + 1))
            fi
        fi
    done

    now_ts="$(date +%s 2>/dev/null || echo 0)"
    printf '%s|%s|%s|%s|%s\n' "$now_ts" "$hibernated" "$mode" "$skipped_fg" "$skipped_media" > "$HIB_LAST.tmp.$$" 2>/dev/null && mv -f "$HIB_LAST.tmp.$$" "$HIB_LAST" 2>/dev/null
    chmod 644 "$HIB_LAST" 2>/dev/null || true
    echo "{\"ok\":true,\"mode\":\"$mode\",\"hibernated\":$hibernated,\"failed\":$failed,\"skipped_fg\":$skipped_fg,\"skipped_media\":$skipped_media,\"already_idle\":$already_idle,\"total_listed\":$total_listed}"
}

cmd_game_state() {
    ensure_runtime_files
    {
        awk 'NF>0 && !/^#/ {print "GAME:" $1}' "$GLIST"
        if [ -r "$GAME_PKGS_FILE" ]; then
            awk 'NF>0 {print "ISGAME:" $1}' "$GAME_PKGS_FILE"
        else
            awk 'NF>0 && !/^#/ {p=$1; sub(/:.*/, "", p); if (p ~ /\./) print p}' "$GLIST" | while IFS= read -r _gp; do
                cmd game list-modes "$_gp" </dev/null >/dev/null 2>&1 && printf 'ISGAME:%s\n' "$_gp"
            done
        fi
        echo "===FLOW_DS==="
        dumpsys game 2>/dev/null | cat
    } | awk -v ds_sup="${GAME_DOWNSCALE_SUPPORTED:-1}" '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        BEGIN { phase = 0; gc = 0; pc = 0; dc = 0; ic = 0 }
        $0 == "===FLOW_DS===" { phase = 1; next }
        phase == 0 && /^GAME:/ {
            split(substr($0, 6), gp, ":")
            if (gp[1] != "") {
                gc++; games[gc] = gp[1]
                if (gp[2] != "") {
                    pc++; pp[pc] = gp[1]
                    pv[pc] = (gp[2] == "max") ? "competitive" : gp[2]
                }
            }
            next
        }
        phase == 0 && /^ISGAME:/ {
            p = substr($0, 8)
            gsub(/\r/, "", p)
            if (p != "" && !(p in ig)) {
                ig[p] = 1
                ic++; ig_arr[ic] = p
            }
            next
        }
        phase == 1 && /\[Name:[^ ]+ .*Scaling:[0-9.]+/ {
            line = $0
            sub(/.*\[Name:/, "", line)
            p = line; sub(/ .*/, "", p)
            sub(/.*Scaling:/, "", line)
            sub(/[,}\]].*/, "", line)
            if (p != "" && line != "") {
                dc++; dp[dc] = p; dv[dc] = line
                if (!(p in ig)) { ig[p] = 1; ic++; ig_arr[ic] = p }
            }
            next
        }
        phase == 1 && /\[Name:[^ ]+/ {
            line = $0
            sub(/.*\[Name:/, "", line)
            p = line; sub(/[ ,}\]].*/, "", p)
            if (p != "" && !(p in ig)) { ig[p] = 1; ic++; ig_arr[ic] = p }
            next
        }
        END {
            printf "{\"ok\":true,\"downscale_supported\":%s,\"games\":[", (ds_sup == "1" ? "true" : "false")
            for (i = 1; i <= gc; i++) {
                if (i > 1) printf ","
                printf "\"%s\"", jesc(games[i])
            }
            printf "],\"game_pkgs\":["
            for (i = 1; i <= ic; i++) {
                if (i > 1) printf ","
                printf "\"%s\"", jesc(ig_arr[i])
            }
            printf "],\"profiles\":{"
            for (i = 1; i <= pc; i++) {
                if (i > 1) printf ","
                printf "\"%s\":\"%s\"", jesc(pp[i]), jesc(pv[i])
            }
            printf "},\"downscale\":{"
            for (i = 1; i <= dc; i++) {
                if (i > 1) printf ","
                printf "\"%s\":\"%s\"", jesc(dp[i]), jesc(dv[i])
            }
            printf "}}"
        }
    '
}

cmd_test_bypass() {
    ensure_runtime_files
    usb="$(is_usb_online_sh)"
    if [ "$usb" != "1" ]; then
        echo '{"ok":false,"err":"usb_unplugged","msg":"Plug in a USB charger first to run the live Bypass test."}'
        return 0
    fi
    if [ "$BYPASS_SUPPORTED" != "1" ] || [ -z "$CHG_SW_PATH" ] || [ ! -w "$CHG_SW_PATH" ]; then
        echo '{"ok":true,"verdict":"unsupported","before_ma":0,"during_ma":0,"usb_online":1,"status":"Unknown","node":"none"}'
        return 0
    fi

    bypass_lock="$RUN_DIR/bypass_test.lock"
    touch "$bypass_lock"
    orig="$(read_str "$CHG_SW_PATH")"
    [ -n "$orig" ] || orig="${CHG_SW_EN:-1}"
    trap 'echo "$orig" > "$CHG_SW_PATH" 2>/dev/null; rm -f "$bypass_lock"' EXIT INT TERM

    if [ "$orig" != "${CHG_SW_EN:-1}" ]; then
        set_charging_enabled_sh 1
        sleep 2
    fi
    before_ma="$(read_signed_ma_sh)"
    [ -n "$before_ma" ] || before_ma=0

    set_charging_enabled_sh 0
    sleep 3

    s1="$(read_signed_ma_sh)"
    sleep 0.5
    s2="$(read_signed_ma_sh)"
    sleep 0.5
    s3="$(read_signed_ma_sh)"
    during_ma="$(awk -v a="${s1:-0}" -v b="${s2:-0}" -v c="${s3:-0}" 'BEGIN{printf "%d", (a+b+c)/3}')"
    during_usb="$(is_usb_online_sh)"
    during_status="$(awk -F= '$1=="POWER_SUPPLY_STATUS"{print $2}' "$BATT_UEVENT" 2>/dev/null | tr -d '\r\n')"

    echo "$orig" > "$CHG_SW_PATH" 2>/dev/null
    rm -f "$bypass_lock"
    trap - EXIT INT TERM

    abs_ma="${during_ma#-}"
    verdict="unsupported"
    if [ "$during_usb" = "1" ] && [ "${abs_ma:-9999}" -le 150 ]; then
        verdict="supported"
    elif [ "$during_usb" = "1" ] && [ "${during_ma:-0}" -lt -150 ]; then
        verdict="partial"
    fi

    printf '%s\n' "{\"ok\":true,\"verdict\":\"$verdict\",\"before_ma\":$before_ma,\"during_ma\":$during_ma,\"usb_online\":$during_usb,\"status\":\"$(json_esc "$during_status")\",\"node\":\"$(json_esc "${CHG_SW_LABEL:-none}")\"}"
}

cmd_apply_overlays() {
    ensure_runtime_files
    rm -f "$PENDING_OV" 2>/dev/null
    apply_scroll_overlay "$(get_conf scroll_mode stock)" >/dev/null || true
    apply_touch_overlay "$(get_conf touch_slop_mode stock)" >/dev/null || true
    echo '{"ok":true}'
}

sync_rom_tweaks_from_android() {
    ensure_runtime_files
    _ab="$(settings get global disable_window_blurs 2>/dev/null | tr -d '\r\n ')"
    case "$_ab" in
        0|1)
            [ "$(get_conf disable_blurs 0)" != "$_ab" ] && put_conf disable_blurs "$_ab" >/dev/null
            if [ "$_ab" = "0" ] && [ "$(getprop persist.sys.sf.disable_blurs 2>/dev/null | tr -d '\r\n ')" = "1" ]; then
                if command -v resetprop >/dev/null 2>&1; then
                    resetprop -p --delete persist.sys.sf.disable_blurs >/dev/null 2>&1 || resetprop -n persist.sys.sf.disable_blurs 0 >/dev/null 2>&1 || true
                else
                    setprop persist.sys.sf.disable_blurs 0 >/dev/null 2>&1 || true
                fi
            fi
            ;;
    esac
    _aa="$(settings get global window_animation_scale 2>/dev/null | tr -d '\r\n ')"
    if [ -n "$_aa" ] && _na="$(norm_anim_scale "$_aa" 2>/dev/null)"; then
        [ "$(get_conf anim_scale 1.0)" != "$_na" ] && put_conf anim_scale "$_na" >/dev/null
    fi
    _am="$(settings get global mobile_data_always_on 2>/dev/null | tr -d '\r\n ')"
    case "$_am" in
        0|1)
            [ "$(get_conf mobile_data_always_on 1)" != "$_am" ] && put_conf mobile_data_always_on "$_am" >/dev/null
            ;;
    esac
}

cmd_apply_boot() {
    ensure_runtime_files
    rm -f "$ROOT_MGR_CACHE" 2>/dev/null
    snapshot_stock_charge_cur
    # Emergency restore of normal charging & interrupted sleep/saver states on boot
    set_charging_enabled_sh 1 >/dev/null 2>&1 || true
    [ -f "$SLEEP_SNAP" ] && cmd_sleep_exit >/dev/null 2>&1 || true
    [ -f "$SAVER_SNAP" ] && cmd_saver_restore >/dev/null 2>&1 || true
    prune_uninstalled_lists >/dev/null 2>&1 || true
    cur_lim="$(get_conf charge_current_limit_ma 0)"
    case "$cur_lim" in
        ''|*[!0-9]*) cur_lim=0 ;;
    esac
    if [ "${cur_lim:-0}" -gt 0 ] 2>/dev/null; then
        apply_rom_key charge_current_limit_ma "$cur_lim" >/dev/null
    fi

    # Synchronize live Android ROM settings instead of overwriting user preferences
    sync_rom_tweaks_from_android
    apply_rom_key auto_restrict_bg "$(get_conf auto_restrict_bg 1)" >/dev/null
    apply_rom_key app_freezer "$(get_conf app_freezer 1)" >/dev/null
    cmd_apply_overlays boot >/dev/null

    # KCAL Display (apply only if customized)
    kp="$(get_conf kcal_preset stock)"
    if [ "$kp" != "stock" ]; then
        write_kcal_values \
            "$(get_conf kcal_r 256)" "$(get_conf kcal_g 256)" "$(get_conf kcal_b 256)" \
            "$(get_conf kcal_sat 255)" "$(get_conf kcal_cont 255)" "$(get_conf kcal_val 255)"
    fi

    # Kernel FKM Settings (NEVER overwrite Flow-Kernel when flow_default)
    kprof="$(get_conf kernel_profile flow_default)"
    if [ "$kprof" = "custom" ]; then
        for t in cpu_little_gov cpu_little_max cpu_little_min cpu_big_gov cpu_big_max cpu_big_min gpu_gov gpu_max gpu_min io_sched tcp_cc; do
            v="$(get_conf "$t" "")"
            [ -n "$v" ] || continue
            _cur_kt="$(read_kernel_target_live "$t" 2>/dev/null | tr -d '\r\n')"
            if [ "$_cur_kt" != "$v" ]; then
                write_kernel_target "$t" "$v" >/dev/null 2>&1 || true
            fi
        done
    fi
    [ "$(get_conf firewall_enabled 0)" = "1" ] && cmd_firewall_apply >/dev/null 2>&1 || true
    if [ "$(get_conf adblock_enabled 0)" = "1" ]; then
        cmd_adblock_apply >/dev/null 2>&1 || true
    else
        _adblock_clear_umount_config
        [ -r "$ADB_DNS_SNAP" ] && _adblock_dns_restore
        if [ -f "$ADB_LIVE_HOSTS" ] && [ ! -f "$ADB_SUSFS_REG" ] && ! _adblock_is_mounted; then
            rm -f "$ADB_LIVE_HOSTS" 2>/dev/null || true
        fi
    fi
    echo '{"ok":true}'
}

CLICK_PKG=""
CLICK_CLS=""
CLICK_LABEL="Flow"

detect_root_manager() {
    CLICK_PKG=""
    CLICK_CLS=""
    CLICK_LABEL="Flow Engine"
    if [ -r "$ROOT_MGR_CACHE" ]; then
        IFS='|' read -r _cp _cc _cl < "$ROOT_MGR_CACHE"
        if [ -z "$_cp" ] || [ -d "/data/data/$_cp" ] || pm path "$_cp" >/dev/null 2>&1; then
            CLICK_PKG="$_cp"
            CLICK_CLS="$_cc"
            [ -n "$_cl" ] && CLICK_LABEL="$_cl"
            return 0
        fi
    fi

    _det="$(pm query-activities -a android.intent.action.MAIN -c android.intent.category.LAUNCHER 2>/dev/null | awk '
        function eval_entry(   lc, r, l) {
            if (pkg == "" || cls == "" || !en) return
            lc = tolower(pkg " " cls)
            r = 99; l = ""
            if (index(lc, "bakasu") > 0) { r = 1; l = "BakaSU" }
            else if (index(lc, "sukisu") > 0) { r = 2; l = "SukiSU" }
            else if (index(lc, "ksunext") > 0 || index(lc, "rifsxd") > 0) { r = 3; l = "KernelSU Next" }
            else if (index(lc, "kernelsu") > 0) { r = 4; l = "KernelSU" }
            else if (index(lc, "apatch") > 0) { r = 5; l = "APatch" }
            else if (index(lc, "mmrl") > 0 || index(lc, "ksuwebui") > 0) { r = 6; l = "WebUI" }
            else if (index(lc, "magisk") > 0) { r = 7; l = "Magisk" }
            if (r < best_r) {
                best_r = r
                best_pkg = pkg
                best_cls = (substr(cls, 1, 1) == ".") ? (pkg cls) : cls
                best_lbl = l
            }
        }
        BEGIN { best_r = 99; best_pkg = ""; best_cls = ""; best_lbl = "Flow Engine"; pkg = ""; cls = ""; en = 1; in_act = 0 }
        /^[[:space:]]*Activity #[0-9]+:/ || /^[[:space:]]*ApplicationInfo:/ {
            eval_entry()
            pkg = ""; cls = ""; en = 1; in_act = 0
            next
        }
        /^[[:space:]]*ActivityInfo:/ {
            eval_entry()
            pkg = ""; cls = ""; en = 1; in_act = 1
            next
        }
        !in_act { next }
        /^[[:space:]]*name=/ {
            v = $0; sub(/^[^=]*=/, "", v); sub(/[[:space:]].*$/, "", v); gsub(/\r/, "", v)
            cls = v
            next
        }
        /^[[:space:]]*packageName=/ {
            v = $0; sub(/^[^=]*=/, "", v); sub(/[[:space:]].*$/, "", v); gsub(/\r/, "", v)
            pkg = v
            next
        }
        /^[[:space:]]*enabled=false/ {
            en = 0
            next
        }
        END {
            eval_entry()
            gsub(/[^a-zA-Z0-9._$]/, "", best_pkg)
            gsub(/[^a-zA-Z0-9._$]/, "", best_cls)
            printf "%s|%s|%s", best_pkg, best_cls, best_lbl
        }
    ')"
    if [ -n "$_det" ]; then
        IFS='|' read -r CLICK_PKG CLICK_CLS CLICK_LABEL <<EOF
$_det
EOF
    fi
    [ -n "$CLICK_LABEL" ] || CLICK_LABEL="Flow Engine"
    mkdir -p "$RUN_DIR" 2>/dev/null
    printf '%s|%s|%s\n' "$CLICK_PKG" "$CLICK_CLS" "$CLICK_LABEL" > "$ROOT_MGR_CACHE" 2>/dev/null
    chmod 644 "$ROOT_MGR_CACHE" 2>/dev/null || true
}

stage_notify_dex() {
    [ -f "$NOTIFY_DEX" ] || return 1
    _dex_same=0
    if [ -f "$STAGE_DEX" ]; then
        if command -v cmp >/dev/null 2>&1; then
            cmp -s "$NOTIFY_DEX" "$STAGE_DEX" 2>/dev/null && _dex_same=1
        elif [ ! "$NOTIFY_DEX" -nt "$STAGE_DEX" ]; then
            _src_sz="$(wc -c < "$NOTIFY_DEX" 2>/dev/null | tr -d ' \r\n')"
            _dst_sz="$(wc -c < "$STAGE_DEX" 2>/dev/null | tr -d ' \r\n')"
            [ -n "$_src_sz" ] && [ "$_src_sz" = "$_dst_sz" ] && _dex_same=1
        fi
    fi
    if [ "$_dex_same" != "1" ]; then
        rm -f "$STAGE_DEX" 2>/dev/null
        cp -f "$NOTIFY_DEX" "$STAGE_DEX" 2>/dev/null || return 1
        chmod 444 "$STAGE_DEX" 2>/dev/null || true
    fi
    [ -r "$STAGE_DEX" ]
}

resolve_notif_click_target() {
    if [ -d /data/user/0/com.flow.app ] || [ -d /data/data/com.flow.app ]; then
        CLICK_PKG="com.flow.app"
        CLICK_CLS="com.flow.app.MainActivity"
        CLICK_LABEL="Flow"
        return 0
    fi
    detect_root_manager
}

post_ongoing_notif() {
    if send_companion_alert bypass "$1" "$2" "power:pwr-charge"; then
        if stage_notify_dex && cmd notification list 2>/dev/null | grep -q "com\.android\.shell|.*|flow_bypass|"; then
            cmd notification list 2>/dev/null | grep "com\.android\.shell|.*|flow_bypass|" | while IFS='|' read -r _u _pkg _id _tag _uid; do
                [ -n "$_pkg" ] && [ -n "$_id" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' 'flow_bypass' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
            done
        fi
        return 0
    fi
    resolve_notif_click_target
    _cpkg="${CLICK_PKG:--}"
    _ccls="${CLICK_CLS:--}"
    _q1="$(sh_sq "$1")"
    _q2="$(sh_sq "$2")"
    _qp="$(sh_sq "$_cpkg")"
    _qc="$(sh_sq "$_ccls")"
    if stage_notify_dex && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify post '$_q1' '$_q2' '$_qp' '$_qc' 'power:pwr-charge'" >/dev/null 2>&1; then
        return 0
    fi
    su 2000 -c "cmd notification post -S bigtext -t '$_q1' -i @android:drawable/ic_lock_idle_charging flow_bypass '$_q2'" >/dev/null 2>&1
}

post_saver_notif() {
    if send_companion_alert saver "$1" "$2" "power:pwr-live"; then
        if stage_notify_dex && cmd notification list 2>/dev/null | grep -q "com\.android\.shell|.*|flow_saver|"; then
            cmd notification list 2>/dev/null | grep "com\.android\.shell|.*|flow_saver|" | while IFS='|' read -r _u _pkg _id _tag _uid; do
                [ -n "$_pkg" ] && [ -n "$_id" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' 'flow_saver' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
            done
        fi
        return 0
    fi
    resolve_notif_click_target
    _cpkg="${CLICK_PKG:--}"
    _ccls="${CLICK_CLS:--}"
    _q1="$(sh_sq "$1")"
    _q2="$(sh_sq "$2")"
    _qp="$(sh_sq "$_cpkg")"
    _qc="$(sh_sq "$_ccls")"
    if stage_notify_dex && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify saver '$_q1' '$_q2' '$_qp' '$_qc' 'power:pwr-live'" >/dev/null 2>&1; then
        return 0
    fi
    su 2000 -c "cmd notification post -S bigtext -t '$_q1' -i @android:drawable/ic_lock_idle_charging flow_saver '$_q2'" >/dev/null 2>&1
}

clear_bypass_ui() {
    send_companion_alert clear_bypass "" "" "" >/dev/null 2>&1 || true
    if stage_notify_dex && cmd notification list 2>/dev/null | grep -q "|flow_bypass|"; then
        su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify clear" >/dev/null 2>&1
        cmd notification list 2>/dev/null | grep "|flow_bypass|" | while IFS='|' read -r _u _pkg _id _tag _uid; do
            [ -n "$_pkg" ] && [ -n "$_id" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' 'flow_bypass' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
        done
    fi
}

clear_saver_ui() {
    send_companion_alert clear_saver "" "" "" >/dev/null 2>&1 || true
    if stage_notify_dex && cmd notification list 2>/dev/null | grep -q "|flow_saver|"; then
        su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify clear_saver" >/dev/null 2>&1
        cmd notification list 2>/dev/null | grep "|flow_saver|" | while IFS='|' read -r _u _pkg _id _tag _uid; do
            [ -n "$_pkg" ] && [ -n "$_id" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' 'flow_saver' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
        done
    fi
}

send_companion_alert() {
    _ca_kind="$1"
    _ca_title="$2"
    _ca_body="$3"
    _ca_tab="$4"
    pm path com.flow.app >/dev/null 2>&1 || return 1
    if [ -n "$_ca_title" ]; then
        _ca_res="$(am broadcast --user 0 --include-stopped-packages -n com.flow.app/.FlowAlertReceiver \
            --es kind "$_ca_kind" \
            --es title "$_ca_title" \
            --es body "$_ca_body" \
            --es tab "${_ca_tab:-power:pwr-charge}" 2>/dev/null)"
    else
        _ca_res="$(am broadcast --user 0 --include-stopped-packages -n com.flow.app/.FlowAlertReceiver \
            --es kind "$_ca_kind" 2>/dev/null)"
    fi
    case "$_ca_res" in
        *"result=1"*|*"result=2"*) return 0 ;;
        *) return 1 ;;
    esac
}

cmd_notify_saver() {
    action="${1:-clear}"
    if [ "$action" = "ensure" ]; then
        if pm path com.flow.app >/dev/null 2>&1; then
            if cmd notification list 2>/dev/null | grep -q "com\.flow\.app|.*|flow_saver|"; then
                echo '{"ok":true,"present":true}'
                return 0
            fi
        elif cmd notification list 2>/dev/null | grep -q "|flow_saver|"; then
            echo '{"ok":true,"present":true}'
            return 0
        fi
        action="${2:-daily}"
        soc="${3:-0}"
    else
        soc="${2:-0}"
    fi

    case "$soc" in ''|*[!0-9]*) soc=0 ;; esac
    _lang="$(get_conf ui_lang en)"

    case "$action" in
        clear|off)
            clear_saver_ui
            echo '{"ok":true,"cleared":true}'
            ;;
        daily|on)
            if [ "$_lang" = "id" ]; then
                _title="Penghemat baterai aktif"
                _body="Tersisa ${soc}%."
            else
                _title="Battery Saver is on"
                _body="${soc}% remaining."
            fi
            post_saver_notif "$_title" "$_body"
            echo '{"ok":true,"mode":"daily"}'
            ;;
        extreme)
            if [ "$_lang" = "id" ]; then
                _title="Penghemat baterai aktif"
                _body="Tersisa ${soc}%."
            else
                _title="Battery Saver is on"
                _body="${soc}% remaining."
            fi
            post_saver_notif "$_title" "$_body"
            echo '{"ok":true,"mode":"extreme"}'
            ;;
        sleep)
            if [ "$_lang" = "id" ]; then
                _title="Penghemat baterai aktif"
                _body="Tersisa ${soc}%."
            else
                _title="Battery Saver is on"
                _body="${soc}% remaining."
            fi
            post_saver_notif "$_title" "$_body"
            echo '{"ok":true,"mode":"sleep"}'
            ;;
        *)
            echo '{"ok":false,"err":"invalid_saver_notify_mode"}'
            return 1
            ;;
    esac
}

cmd_notify_bypass() {
    action="${1:-clear}"
    if [ "$action" = "ensure" ]; then
        if pm path com.flow.app >/dev/null 2>&1; then
            if cmd notification list 2>/dev/null | grep -q "com\.flow\.app|.*|flow_bypass|"; then
                echo '{"ok":true,"present":true}'
                return 0
            fi
        elif cmd notification list 2>/dev/null | grep -q "|flow_bypass|"; then
            echo '{"ok":true,"present":true}'
            return 0
        fi
        action="${2:-active}"
        soc="${3:-0}"
    else
        soc="${2:-0}"
    fi

    case "$soc" in ''|*[!0-9]*) soc=0 ;; esac
    _lang="$(get_conf ui_lang en)"

    case "$action" in
        clear|off|armed)
            clear_bypass_ui
            echo '{"ok":true,"cleared":true}'
            ;;
        active|manual)
            if [ "$_lang" = "id" ]; then
                _title="Bypass charging"
                _body="Menggunakan daya USB (${soc}%)."
            else
                _title="Bypass charging"
                _body="Using USB power (${soc}%)."
            fi
            post_ongoing_notif "$_title" "$_body"
            echo '{"ok":true,"mode":"active"}'
            ;;
        game)
            if [ "$_lang" = "id" ]; then
                _title="Bypass charging"
                _body="Aktif saat bermain game (${soc}%)."
            else
                _title="Bypass charging"
                _body="Active while gaming (${soc}%)."
            fi
            post_ongoing_notif "$_title" "$_body"
            echo '{"ok":true,"mode":"game"}'
            ;;
        limit)
            _stop="$(get_conf charge_limit_stop 80)"
            if [ "$_lang" = "id" ]; then
                _title="Batas pengisian aktif"
                _body="Berhenti di ${_stop}%."
            else
                _title="Charging limit active"
                _body="Stopped at ${_stop}%."
            fi
            post_ongoing_notif "$_title" "$_body"
            echo '{"ok":true,"mode":"limit"}'
            ;;
        *)
            echo '{"ok":false,"err":"invalid_notify_mode"}'
            return 1
            ;;
    esac
}

cmd_charge_full_once() {
    act="${1:-1}"
    ensure_runtime_files
    if [ "$act" = "1" ] || [ "$act" = "on" ]; then
        touch "$FULL_ONCE"
        usb="$(is_usb_online_sh)"
        bp="$(get_conf bypass_charging 0)"
        if [ "$usb" = "1" ] && [ "$bp" = "0" ]; then
            set_charging_enabled_sh 1 >/dev/null 2>&1 || true
        fi
        echo '{"ok":true,"full_once":true}'
    else
        rm -f "$FULL_ONCE"
        echo '{"ok":true,"full_once":false}'
    fi
}

cmd_notify_temp_warn() {
    action="${1:-clear}"
    bt="${2:-0}"
    ct="${3:-0}"
    lim="${4:-43}"
    _lang="$(get_conf ui_lang en)"
    if [ "$action" = "clear" ] || [ "$action" = "off" ]; then
        send_companion_alert clear_warn "" "" "" >/dev/null 2>&1 || true
        if stage_notify_dex; then
            su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify clear_warn" >/dev/null 2>&1
            cmd notification list 2>/dev/null | grep "|flow_temp_warn|" | while IFS='|' read -r _u _pkg _id _tag _uid; do
                [ -n "$_pkg" ] && [ -n "$_id" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' 'flow_temp_warn' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
            done
        fi
        echo '{"ok":true,"cleared":true}'
        return 0
    fi
    if [ "$action" = "alert" ]; then
        resolve_notif_click_target
        _cpkg="${CLICK_PKG:--}"
        _ccls="${CLICK_CLS:--}"
        if [ "$_lang" = "id" ]; then
            _title="Suhu baterai tinggi"
            _body="Suhu baterai ${bt}°C."
        else
            _title="Battery temperature high"
            _body="Battery is at ${bt}°C."
        fi
        if send_companion_alert temp_warn "$_title" "$_body" "power:pwr-charge"; then
            echo '{"ok":true,"warned":true,"via":"companion"}'
            return 0
        fi
        _qt="$(sh_sq "$_title")"
        _qb="$(sh_sq "$_body")"
        _qp="$(sh_sq "$_cpkg")"
        _qc="$(sh_sq "$_ccls")"
        if stage_notify_dex && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify warn '$_qt' '$_qb' '$_qp' '$_qc' 'power:pwr-charge'" >/dev/null 2>&1; then
            echo '{"ok":true,"warned":true,"via":"flow_notify"}'
            return 0
        fi
        su 2000 -c "cmd notification post -S bigtext -t '$_qt' -i @android:drawable/stat_sys_warning flow_temp_warn '$_qb'" >/dev/null 2>&1
        echo '{"ok":true,"warned":true,"via":"cmd"}'
        return 0
    fi
    echo '{"ok":false,"err":"invalid_temp_warn_action"}'
    return 1
}

cmd_notify_charge_alert() {
    ensure_runtime_files
    action="${1:-clear_all}"
    soc="${2:-100}"
    ma="${3:-0}"
    target="${4:-$(get_conf charge_limit_stop 80)}"
    case "$soc" in ''|*[!0-9]*) soc=100 ;; esac
    case "$ma" in ''|*[!-0-9]*|-) ma=0 ;; esac
    case "$target" in ''|*[!0-9]*) target=80 ;; esac
    _lang="$(get_conf ui_lang en)"

    case "$action" in
        clear_full)
            send_companion_alert clear_full "" "" "" >/dev/null 2>&1 || true
            if stage_notify_dex; then
                su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify clear_charge_full" >/dev/null 2>&1
                cmd notification list 2>/dev/null | grep "|flow_charge_full|" | while IFS='|' read -r _u _pkg _id _tag _uid; do
                    [ -n "$_pkg" ] && [ -n "$_id" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' 'flow_charge_full' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
                done
            fi
            echo '{"ok":true,"cleared":"full"}'
            return 0
            ;;
        clear_limit)
            send_companion_alert clear_limit "" "" "" >/dev/null 2>&1 || true
            if stage_notify_dex; then
                su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify clear_charge_limit" >/dev/null 2>&1
                cmd notification list 2>/dev/null | grep "|flow_charge_limit|" | while IFS='|' read -r _u _pkg _id _tag _uid; do
                    [ -n "$_pkg" ] && [ -n "$_id" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' 'flow_charge_limit' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
                done
            fi
            echo '{"ok":true,"cleared":"limit"}'
            return 0
            ;;
        clear_thermal_guard)
            send_companion_alert clear_thermal_guard "" "" "" >/dev/null 2>&1 || true
            if stage_notify_dex; then
                cmd notification list 2>/dev/null | grep "|flow_thermal_guard|" | while IFS='|' read -r _u _pkg _id _tag _uid; do
                    [ -n "$_pkg" ] && [ -n "$_id" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' 'flow_thermal_guard' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
                done
            fi
            echo '{"ok":true,"cleared":"thermal_guard"}'
            return 0
            ;;
        clear_all)
            send_companion_alert clear_all "" "" "" >/dev/null 2>&1 || true
            if stage_notify_dex; then
                su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify clear_charge_alerts" >/dev/null 2>&1
                cmd notification list 2>/dev/null | grep -E '\|(flow_charge_full|flow_charge_limit|flow_thermal_guard)\|' | while IFS='|' read -r _u _pkg _id _tag _uid; do
                    [ -n "$_pkg" ] && [ -n "$_id" ] && [ -n "$_tag" ] && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify cancel_exact '$(sh_sq "$_pkg")' '$(sh_sq "$_tag")' '$(sh_sq "$_id")'" </dev/null >/dev/null 2>&1
                done
            fi
            echo '{"ok":true,"cleared":"all"}'
            return 0
            ;;
        full)
            resolve_notif_click_target
            _cpkg="${CLICK_PKG:--}"
            _ccls="${CLICK_CLS:--}"
            if [ "$_lang" = "id" ]; then
                _title="Baterai penuh"
                _body="Terisi ${soc}%."
            else
                _title="Battery full"
                _body="${soc}% charged."
            fi
            if send_companion_alert charge_full "$_title" "$_body" "power:pwr-charge"; then
                echo '{"ok":true,"alert":"full","via":"companion"}'
                return 0
            fi
            _qt="$(sh_sq "$_title")"
            _qb="$(sh_sq "$_body")"
            _qp="$(sh_sq "$_cpkg")"
            _qc="$(sh_sq "$_ccls")"
            if stage_notify_dex && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify charge_full '$_qt' '$_qb' '$_qp' '$_qc' 'power:pwr-charge'" >/dev/null 2>&1; then
                echo '{"ok":true,"alert":"full","via":"flow_notify"}'
                return 0
            fi
            su 2000 -c "cmd notification post -S bigtext -t '$_qt' -i @android:drawable/ic_lock_idle_charging flow_charge_full '$_qb'" >/dev/null 2>&1
            echo '{"ok":true,"alert":"full","via":"cmd"}'
            return 0
            ;;
        limit)
            resolve_notif_click_target
            _cpkg="${CLICK_PKG:--}"
            _ccls="${CLICK_CLS:--}"
            if [ "$_lang" = "id" ]; then
                _title="Pengisian berhenti di ${target}%"
                _body="Baterai mencapai ${target}%."
            else
                _title="Charging stopped at ${target}%"
                _body="Battery reached ${target}%."
            fi
            if send_companion_alert charge_limit "$_title" "$_body" "power:pwr-charge"; then
                echo '{"ok":true,"alert":"limit","via":"companion"}'
                return 0
            fi
            _qt="$(sh_sq "$_title")"
            _qb="$(sh_sq "$_body")"
            _qp="$(sh_sq "$_cpkg")"
            _qc="$(sh_sq "$_ccls")"
            if stage_notify_dex && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify charge_limit '$_qt' '$_qb' '$_qp' '$_qc' 'power:pwr-charge'" >/dev/null 2>&1; then
                echo '{"ok":true,"alert":"limit","via":"flow_notify"}'
                return 0
            fi
            su 2000 -c "cmd notification post -S bigtext -t '$_qt' -i @android:drawable/ic_lock_idle_charging flow_charge_limit '$_qb'" >/dev/null 2>&1
            echo '{"ok":true,"alert":"limit","via":"cmd"}'
            return 0
            ;;
        thermal_guard)
            resolve_notif_click_target
            _cpkg="${CLICK_PKG:--}"
            _ccls="${CLICK_CLS:--}"
            _tg_bt="${2:-42.0}"
            _tg_lim="${3:-$(get_conf charge_temp_limit_c 42)}"
            _tg_cap="${4:-0}"
            case "$_tg_cap" in ''|*[!0-9]*) _tg_cap=0 ;; esac
            if [ "$_lang" = "id" ]; then
                _title="Pengisian berhenti"
                _body="Suhu baterai terlalu panas (${_tg_bt}°C)."
            else
                _title="Charging stopped"
                _body="Battery is too warm (${_tg_bt}°C)."
            fi
            if send_companion_alert thermal_guard "$_title" "$_body" "power:pwr-charge"; then
                echo '{"ok":true,"alert":"thermal_guard","via":"companion"}'
                return 0
            fi
            _qt="$(sh_sq "$_title")"
            _qb="$(sh_sq "$_body")"
            _qp="$(sh_sq "$_cpkg")"
            _qc="$(sh_sq "$_ccls")"
            if stage_notify_dex && su 2000 -c "CLASSPATH='$STAGE_DEX' $APP_PROC /system/bin FlowNotify warn '$_qt' '$_qb' '$_qp' '$_qc' 'power:pwr-charge'" >/dev/null 2>&1; then
                echo '{"ok":true,"alert":"thermal_guard","via":"flow_notify"}'
                return 0
            fi
            su 2000 -c "cmd notification post -S bigtext -t '$_qt' -i @android:drawable/stat_sys_warning flow_thermal_guard '$_qb'" >/dev/null 2>&1
            echo '{"ok":true,"alert":"thermal_guard","via":"cmd"}'
            return 0
            ;;
    esac
    echo '{"ok":false,"err":"invalid_charge_alert"}'
    return 1
}

cmd_sync_app_meta() {
    ensure_runtime_files
    _meta_mode="$1"
    _stamp_file="${PKG_META_STAMP:-$RUN_DIR/packages_meta.stamp}"
    _cur_stamp=""
    if [ -r /data/system/packages.list ]; then
        _cur_stamp="$(stat -c '%Y:%s' /data/system/packages.list 2>/dev/null | tr -d '\r\n')"
    fi
    if [ "$_meta_mode" = "if_changed" ] && [ -n "$_cur_stamp" ] && [ -s "$APP_LABELS_JSON" ] && [ -f "$GAME_PKGS_FILE" ] && [ -r "$_stamp_file" ]; then
        _old_stamp="$(cat "$_stamp_file" 2>/dev/null | tr -d '\r\n')"
        if [ "$_old_stamp" = "$_cur_stamp" ]; then
            echo '{"ok":true,"cached":true}'
            return 0
        fi
    fi
    mkdir -p "$APP_ICONS_DIR" 2>/dev/null
    chmod 755 "$APP_ICONS_DIR" 2>/dev/null || true
    if ! stage_notify_dex; then
        echo '{"ok":false,"err":"dex_missing"}'
        return 1
    fi
    _res="$(CLASSPATH="$STAGE_DEX" "$APP_PROC" /system/bin FlowAppMeta sync "$APP_LABELS_JSON" "$APP_ICONS_DIR" 2>/dev/null)"
    if [ -n "$_res" ] && [ -s "$APP_LABELS_JSON" ]; then
        chmod 644 "$APP_LABELS_JSON" 2>/dev/null || true
        [ -f "$GAME_PKGS_FILE" ] && chmod 644 "$GAME_PKGS_FILE" 2>/dev/null || true
        if [ -n "$_cur_stamp" ]; then
            if printf '%s\n' "$_cur_stamp" > "${_stamp_file}.tmp.$$" 2>/dev/null; then
                chmod 644 "${_stamp_file}.tmp.$$" 2>/dev/null || true
                mv -f "${_stamp_file}.tmp.$$" "$_stamp_file" 2>/dev/null || rm -f "${_stamp_file}.tmp.$$" 2>/dev/null
            fi
        fi
        printf '%s\n' "$_res"
        return 0
    fi
    echo '{"ok":false,"err":"meta_sync_failed"}'
    return 1
}

cmd_fetch_app_icon() {
    ensure_runtime_files
    pkg="$1"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    case "$pkg" in *..*) echo '{"ok":false,"err":"invalid_pkg"}'; return 1 ;; esac
    mkdir -p "$APP_ICONS_DIR" 2>/dev/null
    chmod 755 "$APP_ICONS_DIR" 2>/dev/null || true
    dst="$APP_ICONS_DIR/$pkg.png"
    if [ -s "$dst" ]; then
        echo '{"ok":true,"cached":true}'
        return 0
    fi
    if ! stage_notify_dex; then
        echo '{"ok":false,"err":"dex_missing"}'
        return 1
    fi
    if CLASSPATH="$STAGE_DEX" "$APP_PROC" /system/bin FlowAppMeta icon "$pkg" "$dst" >/dev/null 2>&1 && [ -s "$dst" ]; then
        chmod 644 "$dst" 2>/dev/null || true
        echo '{"ok":true}'
        return 0
    fi
    echo '{"ok":false,"err":"icon_not_found"}'
    return 1
}

cmd_export_config() {
    ensure_runtime_files
    out="${1:-$BACKUP_DEFAULT}"
    case "$out" in
        ""|*..*) out="$BACKUP_DEFAULT" ;;
        /storage/emulated/0/*|/sdcard/*) ;;
        */*) out="$BACKUP_DEFAULT" ;;
        *) out="/storage/emulated/0/Download/$out" ;;
    esac
    case "$out" in
        */*) mkdir -p "${out%/*}" 2>/dev/null ;;
    esac
    now_ts="$(date +%s 2>/dev/null || echo 0)"

    _exp_adb_mode="$(_adblock_effective_mode)"
    _exp_adb_dns="$(_adblock_dns_host 2>/dev/null)"
    [ -n "$_exp_adb_dns" ] || _exp_adb_dns="dns.adguard-dns.com"

    cfg_json="$(awk -F= -v def_am="$_exp_adb_mode" -v def_ah="$_exp_adb_dns" '
        function emit_kv(ek, ev) {
            gsub(/\\/, "\\\\", ek); gsub(/"/, "\\\"", ek)
            gsub(/\\/, "\\\\", ev); gsub(/"/, "\\\"", ev)
            if (!first) printf ",\n    "
            else printf "\n    "
            first=0
            printf "\"%s\": \"%s\"", ek, ev
        }
        BEGIN { printf "{"; first=1 }
        /^[[:space:]]*#/ || /^[[:space:]]*$/ { next }
        {
            k=$1
            v=substr($0, length(k)+2)
            gsub(/^[[:space:]]+|[[:space:]]+$/, "", k)
            gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", v)
            if (k != "") {
                seen[k]=1
                emit_kv(k, v)
            }
        }
        END {
            if (!("adblock_mode" in seen)) emit_kv("adblock_mode", def_am)
            if (!("adblock_dns_host" in seen)) emit_kv("adblock_dns_host", def_ah)
            if (!first) printf "\n  "
            printf "}"
        }' "$CONF")"

    glist_json="$(awk '
        BEGIN { printf "["; first=1 }
        /^[[:space:]]*#/ || /^[[:space:]]*$/ { next }
        {
            p=$1
            gsub(/\r/, "", p)
            if (p != "") {
                gsub(/\\/, "\\\\", p); gsub(/"/, "\\\"", p)
                if (!first) printf ","
                first=0
                printf "\"%s\"", p
            }
        }
        END { printf "]" }' "$GLIST")"

    hlist_json="$(awk '
        BEGIN { printf "["; first=1 }
        /^[[:space:]]*#/ || /^[[:space:]]*$/ { next }
        {
            p=$1
            gsub(/\r/, "", p)
            if (p != "") {
                gsub(/\\/, "\\\\", p); gsub(/"/, "\\\"", p)
                if (!first) printf ","
                first=0
                printf "\"%s\"", p
            }
        }
        END { printf "]" }' "$HIBLIST")"

    fw_json="[]"
    [ -s "$FW_RULES" ] && fw_json="$(awk '
        BEGIN { printf "["; first=1 }
        NF>=3 && !/^#/ {
            line = $1 "\t" ($2+0) "\t" ($3+0)
            gsub(/\r/, "", line)
            gsub(/\\/, "\\\\", line); gsub(/"/, "\\\"", line); gsub(/\t/, "\\t", line)
            if (!first) printf ","
            first=0
            printf "\"%s\"", line
        }
        END { printf "]" }' "$FW_RULES")"

    adbw_json="[]"
    [ -s "$ADB_WL" ] && adbw_json="$(awk '
        BEGIN { printf "["; first=1 }
        /^[[:space:]]*#/ || /^[[:space:]]*$/ { next }
        {
            d=$0
            gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", d)
            if (d != "") {
                gsub(/\\/, "\\\\", d); gsub(/"/, "\\\"", d)
                if (!first) printf ","
                first=0
                printf "\"%s\"", d
            }
        }
        END { printf "]" }' "$ADB_WL")"

    autob_json="[]"
    [ -s "$AUTOSTART_LIST" ] && autob_json="$(awk '
        BEGIN { printf "["; first=1 }
        /^[[:space:]]*#/ || /^[[:space:]]*$/ { next }
        {
            a=$0
            gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", a)
            if (a != "") {
                gsub(/\\/, "\\\\", a); gsub(/"/, "\\\"", a)
                if (!first) printf ","
                first=0
                printf "\"%s\"", a
            }
        }
        END { printf "]" }' "$AUTOSTART_LIST")"

    cat <<EOF > "$out.tmp"
{
  "flow_engine_backup": true,
  "version": "v2.5.9",
  "exported_at": $now_ts,
  "config": $cfg_json,
  "gamelist": $glist_json,
  "hibernatelist": $hlist_json,
  "firewall_rules": $fw_json,
  "adblock_whitelist": $adbw_json,
  "autostart_blocked": $autob_json
}
EOF
    if [ $? -ne 0 ] || [ ! -s "$out.tmp" ]; then
        rm -f "$out.tmp"
        echo '{"ok":false,"err":"write_failed"}'
        return 1
    fi
    mv -f "$out.tmp" "$out"
    chmod 664 "$out" 2>/dev/null
    am broadcast -a android.intent.action.MEDIA_SCANNER_SCAN_FILE -d "file://$out" >/dev/null 2>&1
    k_cnt="$(awk -F= '!/^[[:space:]]*#/ && NF>=2 {c++} END{print c+0}' "$CONF")"
    g_cnt="$(awk '!/^[[:space:]]*#/ && NF>=1 {c++} END{print c+0}' "$GLIST")"
    h_cnt="$(awk '!/^[[:space:]]*#/ && NF>=1 {c++} END{print c+0}' "$HIBLIST")"
    printf '%s\n' "{\"ok\":true,\"path\":\"$(json_esc "$out")\",\"keys\":$k_cnt,\"games\":$g_cnt,\"hib_apps\":$h_cnt}"
}

cmd_import_config() {
    ensure_runtime_files
    inp="${1:-$BACKUP_DEFAULT}"
    case "$inp" in
        ""|*..*) inp="$BACKUP_DEFAULT" ;;
        /storage/emulated/0/*|/sdcard/*) ;;
        */*) inp="$BACKUP_DEFAULT" ;;
        *) inp="/storage/emulated/0/Download/$inp" ;;
    esac
    if [ ! -r "$inp" ]; then
        echo '{"ok":false,"err":"backup_not_found"}'
        return 1
    fi
    if ! grep -q '"flow_engine_backup"[[:space:]]*:[[:space:]]*true' "$inp" 2>/dev/null; then
        echo '{"ok":false,"err":"invalid_backup_format"}'
        return 1
    fi

    has_glist=0
    grep -q '"gamelist"[[:space:]]*:' "$inp" 2>/dev/null && has_glist=1
    has_hlist=0
    grep -q '"hibernatelist"[[:space:]]*:' "$inp" 2>/dev/null && has_hlist=1
    has_fw=0
    grep -q '"firewall_rules"[[:space:]]*:' "$inp" 2>/dev/null && has_fw=1
    has_adbw=0
    grep -q '"adblock_whitelist"[[:space:]]*:' "$inp" 2>/dev/null && has_adbw=1
    has_autob=0
    grep -q '"autostart_blocked"[[:space:]]*:' "$inp" 2>/dev/null && has_autob=1

    parsed="$(awk '
        function extract_block(buf, key, opench, closech,   pat,pos,subb,i,n,ch,in_s,esc,depth) {
            pat = "\"" key "\"[[:space:]]*:"
            if (!match(buf, pat)) return ""
            subb = substr(buf, RSTART + RLENGTH)
            sub(/^[[:space:]\n\r]*/, "", subb)
            if (substr(subb, 1, 1) != opench) return ""
            subb = substr(subb, 2)
            n = length(subb)
            in_s = 0; esc = 0; depth = 1
            for (i = 1; i <= n; i++) {
                ch = substr(subb, i, 1)
                if (esc) { esc = 0; continue }
                if (in_s) {
                    if (ch == "\\") esc = 1
                    else if (ch == "\"") in_s = 0
                } else {
                    if (ch == "\"") in_s = 1
                    else if (ch == opench) depth++
                    else if (ch == closech) {
                        depth--
                        if (depth == 0) return substr(subb, 1, i - 1)
                    }
                }
            }
            return ""
        }
        function emit_array(arr_s, pfx,   tmp,g) {
            tmp = arr_s
            while (match(tmp, /"([^"\\]|\\.)*"/)) {
                g = substr(tmp, RSTART + 1, RLENGTH - 2)
                tmp = substr(tmp, RSTART + RLENGTH)
                gsub(/\\t/, "\t", g)
                gsub(/\\"/, "\"", g)
                gsub(/\\\\/, "\\", g)
                if (g != "") print pfx g
            }
        }
        { all = (NR == 1) ? $0 : (all "\n" $0) }
        END {
            cfg_s = extract_block(all, "config", "{", "}")
            tmp = cfg_s
            while (match(tmp, /"[^"]+"[[:space:]]*:[[:space:]]*("([^"\\]|\\.)*"|[0-9.-]+)/)) {
                pair = substr(tmp, RSTART, RLENGTH)
                tmp = substr(tmp, RSTART + RLENGTH)
                colon = index(pair, ":")
                kpart = substr(pair, 1, colon - 1)
                vpart = substr(pair, colon + 1)
                gsub(/^[[:space:]]*"|"[[:space:]]*$/, "", kpart)
                gsub(/^[[:space:]]+|[[:space:]]+$/, "", vpart)
                gsub(/^"|"$/, "", vpart)
                gsub(/\\"/, "\"", vpart)
                gsub(/\\\\/, "\\", vpart)
                if (kpart != "" && vpart != "") print "C:" kpart "=" vpart
            }
            emit_array(extract_block(all, "gamelist", "[", "]"), "G:")
            emit_array(extract_block(all, "hibernatelist", "[", "]"), "H:")
            emit_array(extract_block(all, "firewall_rules", "[", "]"), "F:")
            emit_array(extract_block(all, "adblock_whitelist", "[", "]"), "W:")
            emit_array(extract_block(all, "autostart_blocked", "[", "]"), "A:")
        }
    ' "$inp")"

    restored_keys=0
    restored_games=0
    restored_hib=0
    [ "$has_glist" = "1" ] && printf '# Restored by Flow Engine\n' > "$GLIST.tmp.$$"
    [ "$has_hlist" = "1" ] && printf '# Flow Hibernator App List (one package per line)\n' > "$HIBLIST.tmp.$$"
    [ "$has_fw" = "1" ] && : > "$FW_RULES.tmp.$$"
    [ "$has_adbw" = "1" ] && { adblock_ensure_files; : > "$ADB_WL.tmp.$$"; }
    [ "$has_autob" = "1" ] && : > "$AUTOSTART_LIST.tmp.$$"
    : > "$CONF.upd.$$"

    printf '%s\n' "$parsed" | {
        saw_adb_en=""
        saw_adb_mode=0
        while IFS= read -r line; do
            case "$line" in
                C:*)
                    kv="${line#C:}"
                    k="${kv%%=*}"
                    v="${kv#*=}"
                    ok=0
                    case "$k" in
                        bypass_charging|charge_limit_enabled|charge_temp_limit_enabled|auto_bypass_game|bypass_notify|charge_full_notify|charge_limit_notify|bypass_auto_off_unplug|temp_warn_enabled|game_booster_enabled|game_auto_dnd|game_lock_brightness|game_thermal_unlock|game_net_boost|mobile_data_always_on|disable_blurs|auto_restrict_bg|app_freezer|battery_saver_enabled|battery_saver_auto_enabled|battery_saver_agg_doze|hibernator_enabled|hibernator_skip_media|auto_sleep_enabled|auto_sleep_radios|recycle_bin_enabled|clean_sched_enabled|f2fs_idle_gc_enabled|firewall_enabled|adblock_enabled)
                            [ "$v" = "0" ] || [ "$v" = "1" ] && ok=1 ;;
                        clean_sched_days)
                            is_uint_range "$v" 1 30 && ok=1 ;;
                        ui_lang)
                            case "$v" in en|id) ok=1 ;; esac ;;
                        auto_sleep_start|auto_sleep_end)
                            printf '%s' "$v" | grep -qE '^([01][0-9]|2[0-3]):[0-5][0-9]$' && ok=1 ;;
                        charge_limit_stop)
                            is_uint_range "$v" 50 99 && ok=1 ;;
                        charge_limit_resume)
                            is_uint_range "$v" 20 98 && ok=1 ;;
                        charge_temp_limit_c)
                            is_uint_range "$v" 36 48 && ok=1 ;;
                        temp_warn_c)
                            is_uint_range "$v" 38 50 && ok=1 ;;
                        charge_current_limit_ma)
                            if [ "$v" = "0" ] || is_uint_range "$v" 500 12000; then ok=1; fi ;;
                        battery_saver_level)
                            case "$v" in daily|extreme) ok=1 ;; esac ;;
                        battery_saver_auto_pct)
                            is_uint_range "$v" 10 40 && ok=1 ;;
                        hibernator_mode)
                            case "$v" in deep|soft) ok=1 ;; esac ;;
                        hibernator_delay_min)
                            is_uint_range "$v" 1 30 && ok=1 ;;
                        game_mode_level)
                            [ "$v" = "max" ] && v="competitive"
                            case "$v" in lite|balanced_plus|competitive) ok=1 ;; esac ;;
                        anim_scale)
                            if _an="$(norm_anim_scale "$v")"; then
                                v="$_an"
                                ok=1
                            fi ;;
                        scroll_mode)
                            case "$v" in stock|long_glide|smooth|silky|snappy) ok=1 ;; esac ;;
                        touch_slop_mode)
                            case "$v" in stock|responsive) ok=1 ;; esac ;;
                        kernel_profile)
                            case "$v" in flow_default|custom) ok=1 ;; esac ;;
                        adblock_mode)
                            case "$v" in dns|hosts) ok=1 ;; esac ;;
                        adblock_dns_host)
                            v="$(printf '%s' "$v" | tr 'A-Z' 'a-z')"
                            if [ -n "$v" ] && [ "${#v}" -le 253 ]; then
                                case "$v" in
                                    *[!a-z0-9.-]*) ;;
                                    *)
                                        printf '%s\n' "$v" | grep -qE '^[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?(\.[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?)+$' && \
                                            printf '%s\n' "$v" | grep -qE '\.[a-z0-9-]*[a-z][a-z0-9-]*$' && ok=1
                                        ;;
                                esac
                            fi ;;
                        kcal_preset)
                            case "$v" in stock|vivid|warm|crisp|custom) ok=1 ;; esac ;;
                        kcal_r|kcal_g|kcal_b)
                            is_uint_range "$v" 20 256 && ok=1 ;;
                        kcal_sat|kcal_cont|kcal_val)
                            is_uint_range "$v" 128 383 && ok=1 ;;
                        cpu_little_gov|cpu_big_gov|gpu_gov|io_sched|tcp_cc)
                            printf '%s' "$v" | grep -qE '^[a-zA-Z0-9_-]+$' && ok=1 ;;
                        cpu_little_min|cpu_little_max|cpu_big_min|cpu_big_max|gpu_min|gpu_max)
                            printf '%s' "$v" | grep -qE '^[0-9]+$' && ok=1 ;;
                    esac
                    if [ "$ok" = "1" ]; then
                        [ "$k" = "adblock_enabled" ] && saw_adb_en="$v"
                        [ "$k" = "adblock_mode" ] && saw_adb_mode=1
                        printf '%s=%s\n' "$k" "$v" >> "$CONF.upd.$$"
                        apply_rom_key "$k" "$v" >/dev/null
                        restored_keys=$((restored_keys + 1))
                    fi
                    ;;
                G:*)
                    g="${line#G:}"
                    if [ "$has_glist" = "1" ] && printf '%s' "$g" | grep -qE '^[a-zA-Z0-9._]+(:(lite|balanced_plus|competitive|max))?$'; then
                        g="${g%:max}"
                        [ "$g" != "${line#G:}" ] && g="${g}:competitive"
                        echo "$g" >> "$GLIST.tmp.$$"
                        restored_games=$((restored_games + 1))
                    fi
                    ;;
                H:*)
                    h="${line#H:}"
                    if [ "$has_hlist" = "1" ] && printf '%s' "$h" | grep -qE '^[a-zA-Z0-9._]+$' && ! is_hib_protected "$h"; then
                        echo "$h" >> "$HIBLIST.tmp.$$"
                        restored_hib=$((restored_hib + 1))
                    fi
                    ;;
                F:*)
                    f="${line#F:}"
                    if [ "$has_fw" = "1" ] && printf '%s' "$f" | grep -qE '^[a-zA-Z0-9._]+	[01]	[01]$'; then
                        _fp="${f%%	*}"
                        case "$_fp" in android|com.flow.app) ;; *) printf '%s\n' "$f" >> "$FW_RULES.tmp.$$" ;; esac
                    fi
                    ;;
                W:*)
                    w="$(printf '%s' "${line#W:}" | tr 'A-Z' 'a-z')"
                    if [ "$has_adbw" = "1" ] && printf '%s' "$w" | grep -qE '^[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?(\.[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?)+$'; then
                        echo "$w" >> "$ADB_WL.tmp.$$"
                    fi
                    ;;
                A:*)
                    a="${line#A:}"
                    if [ "$has_autob" = "1" ] && printf '%s' "$a" | grep -qE '^[a-zA-Z0-9._]+\|[a-zA-Z0-9._]+/[a-zA-Z0-9._$]+$'; then
                        _ap="${a%%'|'*}"
                        _ac="${a#*'|'}"
                        _ac_pkg="${_ac%%/*}"
                        if [ "$_ac_pkg" = "$_ap" ] && ! is_debloat_protected "$_ap"; then
                            echo "$a" >> "$AUTOSTART_LIST.tmp.$$"
                            pm disable "$_ac" </dev/null >/dev/null 2>&1 || true
                        fi
                    fi
                    ;;
            esac
        done
        if [ "$saw_adb_en" = "1" ] && [ "$saw_adb_mode" = "0" ]; then
            printf 'adblock_mode=hosts\n' >> "$CONF.upd.$$"
        fi
        cfg_lock || { rm -f "$CONF.upd.$$" "$GLIST.tmp.$$" "$HIBLIST.tmp.$$" "$FW_RULES.tmp.$$" "$ADB_WL.tmp.$$" "$AUTOSTART_LIST.tmp.$$"; printf '0 0 0\n' > "$RUN_DIR/.import_counts.$$"; exit 1; }
        if [ -s "$CONF.upd.$$" ]; then
            awk -F= '
                NR==FNR { idx=index($0,"="); if (idx>0) { k=substr($0,1,idx-1); upd[k]=substr($0,idx+1) } next }
                {
                    idx=index($0,"=")
                    if (idx>0) {
                        k=substr($0,1,idx-1)
                        if (k in upd) { print k "=" upd[k]; seen[k]=1; next }
                    }
                    print $0
                }
                END { for (k in upd) if (!(k in seen)) print k "=" upd[k] }
            ' "$CONF.upd.$$" "$CONF" > "$CONF.tmp.$$" && [ -s "$CONF.tmp.$$" ] && mv -f "$CONF.tmp.$$" "$CONF" && chmod 644 "$CONF" 2>/dev/null
            rm -f "$CONF.tmp.$$"
        fi
        rm -f "$CONF.upd.$$"
        if [ "$has_glist" = "1" ]; then
            mv -f "$GLIST.tmp.$$" "$GLIST"
            chmod 644 "$GLIST" 2>/dev/null
        fi
        if [ "$has_hlist" = "1" ]; then
            mv -f "$HIBLIST.tmp.$$" "$HIBLIST"
            chmod 644 "$HIBLIST" 2>/dev/null
        fi
        if [ "$has_fw" = "1" ]; then
            mv -f "$FW_RULES.tmp.$$" "$FW_RULES"
            chmod 644 "$FW_RULES" 2>/dev/null
        fi
        if [ "$has_adbw" = "1" ]; then
            mv -f "$ADB_WL.tmp.$$" "$ADB_WL"
            chmod 644 "$ADB_WL" 2>/dev/null
        fi
        if [ "$has_autob" = "1" ]; then
            mv -f "$AUTOSTART_LIST.tmp.$$" "$AUTOSTART_LIST"
            chmod 644 "$AUTOSTART_LIST" 2>/dev/null
        fi
        cfg_unlock
        printf '%s %s %s\n' "$restored_keys" "$restored_games" "$restored_hib" > "$RUN_DIR/.import_counts.$$"
    }

    counts="$(cat "$RUN_DIR/.import_counts.$$" 2>/dev/null)"
    rm -f "$RUN_DIR/.import_counts.$$"
    set -- $counts
    rk="${1:-0}"; rg="${2:-0}"; rh="${3:-0}"

    kp="$(get_conf kcal_preset stock)"
    if [ "$kp" != "stock" ]; then
        write_kcal_values \
            "$(get_conf kcal_r 256)" "$(get_conf kcal_g 256)" "$(get_conf kcal_b 256)" \
            "$(get_conf kcal_sat 255)" "$(get_conf kcal_cont 255)" "$(get_conf kcal_val 255)" >/dev/null 2>&1 || true
    elif [ "$KCAL_AVAILABLE" = "1" ]; then
        write_kcal_values 256 256 256 255 255 255 >/dev/null 2>&1 || true
    fi
    kprof="$(get_conf kernel_profile flow_default)"
    if [ "$kprof" = "custom" ]; then
        for t in cpu_little_gov cpu_little_max cpu_little_min cpu_big_gov cpu_big_max cpu_big_min gpu_gov gpu_max gpu_min io_sched tcp_cc; do
            v="$(get_conf "$t" "")"
            [ -n "$v" ] && write_kernel_target "$t" "$v" >/dev/null 2>&1 || true
        done
    else
        cmd_restore_flow_kernel >/dev/null 2>&1 || true
    fi
    cmd_firewall_apply >/dev/null 2>&1 || true
    cmd_adblock_apply >/dev/null 2>&1 || true
    printf '%s\n' "{\"ok\":true,\"path\":\"$(json_esc "$inp")\",\"restored_keys\":$rk,\"restored_games\":$rg,\"restored_hib\":$rh}"
}

sanitize_log_stream() {
    awk '
        BEGIN {
            dq = "\"([^\\\\\"]|\\\\.)*(\"|\\\\?$)"
            sq = "\047([^\\\\\047]|\\\\.)*(\047|\\\\?$)"
        }
        function redact_ci(line, pat, repl,    out, rest) {
            out = ""
            rest = line
            while (match(tolower(rest), pat)) {
                if (RLENGTH <= 0) break
                if (RSTART > 1) out = out substr(rest, 1, RSTART - 1)
                out = out repl
                if (RSTART + RLENGTH <= length(rest)) {
                    rest = substr(rest, RSTART + RLENGTH)
                } else {
                    rest = ""
                }
            }
            return out rest
        }
        {
            s = $0
            lo = tolower(s)
            if (index(lo, ".flow_ipc.json") > 0 || index(lo, "private key") > 0) {
                print "[REDACTED_SENSITIVE_LINE]"
                next
            }
            s = redact_ci(s, "x-flow-token[[:space:]]*[:=][[:space:]]*(" dq "|" sq "|[^[:space:]\"\047,;]+)", "[REDACTED_FLOW_TOKEN]")
            s = redact_ci(s, "\"[^\"]*(authorization|token|secret|password|passwd|api_?key|private_?key|session_?id|credential)[^\"]*\"[[:space:]]*:[[:space:]]*(" dq "|-?[0-9]+)", "\"[REDACTED_KEY]\":\"[REDACTED]\"")
            s = redact_ci(s, "authorization[[:space:]]*[:=][[:space:]]*digest[[:space:]]+.*", "[REDACTED_AUTH]")
            s = redact_ci(s, "authorization[[:space:]]*[:=][[:space:]]*(bearer|basic|token|apikey|api-key)[[:space:]]+(" dq "|" sq "|[^[:space:]\"\047,;]+)", "[REDACTED_AUTH]")
            s = redact_ci(s, "(set-)?cookie[[:space:]]*[:=][[:space:]]*.*", "[REDACTED_COOKIE]")
            s = redact_ci(s, "(ipc_?token|access_?token|refresh_?token|auth_?token|api_?key|private_?key|session_?id|password|passwd|secret|token|credential)[[:space:]]*[:=][[:space:]]*(" dq "|" sq "|[^[:space:]\"\047,;&]+)", "[REDACTED_SECRET]")
            s = redact_ci(s, "(androidboot\\.serialno|ro\\.serialno|serialno|imei|imsi)[[:space:]]*[:=][[:space:]]*(" dq "|" sq "|[^[:space:]\"\047,;]+)", "[REDACTED_ID]")
            s = redact_ci(s, "eyj[a-z0-9_-]+\\.eyj[a-z0-9_-]+\\.[a-z0-9_-]+", "[REDACTED_JWT]")
            s = redact_ci(s, "[a-z0-9._%+-]+@[a-z][a-z0-9-]*(\\.[a-z0-9-]+)*\\.[a-z][a-z]+", "[REDACTED_EMAIL]")
            s = redact_ci(s, "[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]+", "[REDACTED_HEX]")
            print s
        }
    '
}

cmd_export_error_log() {
    ensure_runtime_files
    _out_dir="/sdcard/Download"
    if [ ! -d "$_out_dir" ] && [ -d "/storage/emulated/0/Download" ]; then
        _out_dir="/storage/emulated/0/Download"
    fi
    mkdir -p "$_out_dir" 2>/dev/null || { echo '{"ok":false,"err":"mkdir_failed"}'; return 1; }

    _ts="$(date +%Y%m%d-%H%M%S 2>/dev/null || printf '00000000-000000')"
    _now_human="$(date '+%Y-%m-%d %H:%M:%S' 2>/dev/null || printf 'unknown')"
    _out="${_out_dir}/Flow-Engine-Logs-${_ts}.txt"
    if [ -e "$_out" ]; then
        _suf=1
        while [ -e "${_out_dir}/Flow-Engine-Logs-${_ts}-${_suf}.txt" ] && [ "$_suf" -lt 99 ]; do
            _suf=$((_suf + 1))
        done
        _out="${_out_dir}/Flow-Engine-Logs-${_ts}-${_suf}.txt"
    fi

    # Keep unsanitized scratch captures strictly inside private runtime storage (never /sdcard/Download)
    _priv_dir="$RT_DIR"
    if [ ! -d "$_priv_dir" ] || [ ! -w "$_priv_dir" ]; then
        _priv_dir="$RUN_DIR"
    fi
    mkdir -p "$_priv_dir" 2>/dev/null || { echo '{"ok":false,"err":"scratch_failed"}'; return 1; }
    [ -d "$_priv_dir" ] && [ -w "$_priv_dir" ] || { echo '{"ok":false,"err":"scratch_failed"}'; return 1; }
    _dmesg_tmp="${_priv_dir}/.exp_dmesg.$$"
    _logcat_tmp="${_priv_dir}/.exp_logcat.$$"
    _tmp="${_out}.tmp.$$"

    _ver="v2.5.9"
    _vc="259"
    if [ -r "$MODDIR/module.prop" ]; then
        _mv="$(sed -n 's/^version=//p' "$MODDIR/module.prop" 2>/dev/null | head -n 1 | tr -d '\r\n')"
        _mvc="$(sed -n 's/^versionCode=//p' "$MODDIR/module.prop" 2>/dev/null | head -n 1 | tr -dc '0-9')"
        [ -n "$_mv" ] && _ver="$_mv"
        [ -n "$_mvc" ] && _vc="$_mvc"
    fi

    _dpid="$(cat "$PID_FILE" 2>/dev/null | tr -dc '0-9')"
    _dalive="false"
    if [ -n "$_dpid" ] && [ -r "/proc/$_dpid/cmdline" ] && tr '\0' ' ' < "/proc/$_dpid/cmdline" 2>/dev/null | grep -q "flow_engined"; then
        _dalive="true"
    else
        _dpid="0"
    fi

    (
        umask 077
        rm -f "$_dmesg_tmp" "$_logcat_tmp"
        dmesg 2>/dev/null | awk '
            {
                lo = tolower($0)
                if (lo ~ /(error|err:|fail|warn|panic|oom|killed process|avc:|selinux|haptic|aw869|qti_haptics|vibrator|battery|batt|charger|chg_|smb|qcom-battery|thermal|tsens|lmh|bcl|f2fs|cpufreq|kgsl|flow_engine|flow_engined|bypass)/) print $0
            }
        ' | tail -n 250 > "$_dmesg_tmp" 2>/dev/null || : > "$_dmesg_tmp"

        logcat -d -t 400 2>/dev/null | awk '
            BEGIN { crash_rem = 0; crash_pid = "" }
            {
                lo = tolower($0)
                if (crash_rem > 0) {
                    if (lo ~ /androidruntime/ && (crash_pid == "" || $3 == crash_pid)) {
                        print $0
                        crash_rem--
                        next
                    }
                    crash_rem = 0
                    crash_pid = ""
                }
                if (lo ~ /androidruntime.*process:[[:space:]]*com\.flow\.app/) {
                    print $0
                    crash_rem = 15
                    crash_pid = $3
                    next
                }
                if (lo ~ /(com\.flow\.app|flow_engined|flow_ctl|flownotify|flowappmeta|flowoverlay|flowalert|flowipc|flowfileprovider|flow_engine|hibernateshortcut|(bypass|saver|physics|hibernator|hibernatenow|gamebooster|baseflow)tileservice|batteryservice|healthd|thermal-engine|hardware\.thermal|powerhal|deviceidle|avc:.*flow)/) print $0
            }
        ' | tail -n 250 > "$_logcat_tmp" 2>/dev/null || : > "$_logcat_tmp"
    )

    _dmesg_n="$(wc -l < "$_dmesg_tmp" 2>/dev/null | tr -dc '0-9')"
    _logcat_n="$(wc -l < "$_logcat_tmp" 2>/dev/null | tr -dc '0-9')"
    [ -n "$_dmesg_n" ] || _dmesg_n=0
    [ -n "$_logcat_n" ] || _logcat_n=0

    {
        printf '================================================================================\n'
        printf 'Flow Engine On-Demand Error & Diagnostics Log (Sanitized)\n'
        printf 'Generated: %s\n' "$_now_human"
        printf 'Module: %s (versionCode %s)\n' "$_ver" "$_vc"
        printf 'Device: %s | Android SDK: %s | Kernel: %s\n' "${DEVICE_NAME:-unknown}" "${SDK_INT:-0}" "$(uname -r 2>/dev/null || printf 'unknown')"
        printf 'Daemon PID: %s | Alive: %s\n' "$_dpid" "$_dalive"
        printf 'Privacy: Zero background disk logging; IPC tokens, credentials & unrelated app logs excluded.\n'
        printf '================================================================================\n\n'

        printf '[1] DIAGNOSTICS SNAPSHOT (JSON)\n'
        if [ -r "$RT_DIR/state.json" ] && [ -s "$RT_DIR/state.json" ]; then
            cat "$RT_DIR/state.json" 2>/dev/null
            printf '\n'
        elif [ -r "$DATA_DIR/state.json" ] && [ -s "$DATA_DIR/state.json" ]; then
            cat "$DATA_DIR/state.json" 2>/dev/null
            printf '\n'
        else
            cmd_status 2>/dev/null || printf '{}\n'
        fi

        printf '\n[2] ACTIVE CONFIGURATION (NON-SECRET)\n'
        if [ -r "$CONF" ]; then
            cat "$CONF" 2>/dev/null
            printf '\n'
        else
            printf '(config.conf not found)\n'
        fi

        printf '\n[3] KERNEL LOG (dmesg — %s filtered lines, newest 250)\n' "$_dmesg_n"
        if [ -s "$_dmesg_tmp" ]; then
            cat "$_dmesg_tmp" 2>/dev/null
        else
            printf '(no matching dmesg entries or dmesg unavailable)\n'
        fi

        printf '\n[4] ANDROID LOGCAT (logcat -d -t 400 — %s filtered lines, newest 250)\n' "$_logcat_n"
        if [ -s "$_logcat_tmp" ]; then
            cat "$_logcat_tmp" 2>/dev/null
        else
            printf '(no matching logcat entries or logcat unavailable)\n'
        fi
    } | sanitize_log_stream > "$_tmp"

    _rc=$?
    rm -f "$_dmesg_tmp" "$_logcat_tmp"
    if [ "$_rc" -ne 0 ] || [ ! -s "$_tmp" ]; then
        rm -f "$_tmp"
        echo '{"ok":false,"err":"write_failed"}'
        return 1
    fi
    mv -f "$_tmp" "$_out" || { rm -f "$_tmp"; echo '{"ok":false,"err":"write_failed"}'; return 1; }
    chmod 664 "$_out" 2>/dev/null || true
    am broadcast -a android.intent.action.MEDIA_SCANNER_SCAN_FILE -d "file://$_out" >/dev/null 2>&1 || true
    _bytes="$(stat -c %s "$_out" 2>/dev/null || wc -c < "$_out" 2>/dev/null | tr -dc '0-9')"
    [ -n "$_bytes" ] || _bytes=0
    printf '%s\n' "{\"ok\":true,\"path\":\"$(json_esc "$_out")\",\"bytes\":$_bytes,\"dmesg_lines\":$_dmesg_n,\"logcat_lines\":$_logcat_n}"
}

is_debloat_protected() {
    is_hib_protected "$1" && return 0
    case "$1" in
        com.android.settings|com.android.providers.telephony|com.android.providers.settings|com.android.providers.contacts|com.android.providers.media|com.android.providers.media.*|com.google.android.providers.media.*|com.android.providers.downloads|com.android.providers.downloads.*|com.google.android.providers.downloads.*|com.android.externalstorage|com.android.webview|com.google.android.webview|com.android.packageinstaller|com.google.android.packageinstaller|com.android.documentsui|com.google.android.documentsui|com.google.android.gms|com.google.android.gsf|com.android.vending|com.android.permissioncontroller|com.google.android.permissioncontroller|com.android.inputmethod.*|com.google.android.inputmethod.*|com.android.bluetooth|com.android.nfc|com.android.wifi.*|com.google.android.wifi.*|com.android.networkstack*|com.google.android.networkstack*|com.android.server.telecom|com.android.keychain|com.android.certinstaller|com.android.ext.services|com.google.android.ext.services|com.android.connectivity.resources|com.google.android.connectivity.resources|com.android.shell|com.android.se)
            return 0 ;;
    esac
    return 1
}

cmd_make_thumb() {
    ensure_runtime_files
    src="$1"; dst="$2"
    [ -n "$src" ] && [ -n "$dst" ] && [ -f "$src" ] || { echo '{"ok":false,"err":"invalid_args"}'; return 1; }
    case "$src:$dst" in *..*) echo '{"ok":false,"err":"path_forbidden"}'; return 1 ;; esac
    case "$dst" in
        */*) mkdir -p "${dst%/*}" 2>/dev/null ;;
    esac
    if ! stage_notify_dex; then
        echo '{"ok":false,"err":"dex_missing"}'
        return 1
    fi
    if CLASSPATH="$STAGE_DEX" "$APP_PROC" /system/bin FlowAppMeta thumb "$src" "$dst" >/dev/null 2>&1 && [ -s "$dst" ]; then
        chmod 644 "$dst" 2>/dev/null || true
        echo '{"ok":true}'
        return 0
    fi
    echo '{"ok":false,"err":"thumb_failed"}'
    return 1
}

cmd_make_apk_icon() {
    ensure_runtime_files
    src="$1"; dst="$2"
    [ -n "$src" ] && [ -n "$dst" ] && [ -f "$src" ] || { echo '{"ok":false,"err":"invalid_args"}'; return 1; }
    case "$src:$dst" in *..*) echo '{"ok":false,"err":"path_forbidden"}'; return 1 ;; esac
    case "$dst" in
        */*) mkdir -p "${dst%/*}" 2>/dev/null ;;
    esac
    if ! stage_notify_dex; then
        echo '{"ok":false,"err":"dex_missing"}'
        return 1
    fi
    if CLASSPATH="$STAGE_DEX" "$APP_PROC" /system/bin FlowAppMeta apk_icon "$src" "$dst" >/dev/null 2>&1 && [ -s "$dst" ]; then
        chmod 644 "$dst" 2>/dev/null || true
        echo '{"ok":true}'
        return 0
    fi
    echo '{"ok":false,"err":"apk_icon_failed"}'
    return 1
}

cmd_install_apk() {
    apk="$1"
    [ -n "$apk" ] || { echo '{"ok":false,"err":"apk_not_found"}'; return 1; }
    case "$apk" in
        *..*) echo '{"ok":false,"err":"path_forbidden"}'; return 1 ;;
    esac
    [ -f "$apk" ] && [ -r "$apk" ] || { echo '{"ok":false,"err":"apk_not_found"}'; return 1; }
    case "$apk" in
        *.apk|*.APK) ;;
        *) echo '{"ok":false,"err":"not_apk"}'; return 1 ;;
    esac
    sz="$(stat -c %s "$apk" 2>/dev/null || wc -c < "$apk" 2>/dev/null | tr -d ' \r\n')"
    [ "${sz:-0}" -gt 0 ] 2>/dev/null || { echo '{"ok":false,"err":"empty_apk"}'; return 1; }
    out="$(cat "$apk" 2>/dev/null | pm install --user 0 -r -S "$sz" 2>&1)"
    if printf '%s' "$out" | grep -q "Success"; then
        echo '{"ok":true}'
        return 0
    fi
    _tmp_apk="/data/local/tmp/.flow_inst_$$.apk"
    rm -f "$_tmp_apk"
    if cp -f "$apk" "$_tmp_apk" 2>/dev/null; then
        chmod 0644 "$_tmp_apk" 2>/dev/null || true
        out="$(pm install --user 0 -r "$_tmp_apk" 2>&1)"
        rm -f "$_tmp_apk"
        if printf '%s' "$out" | grep -q "Success"; then
            echo '{"ok":true}'
            return 0
        fi
    fi
    printf '%s\n' "{\"ok\":false,\"err\":\"$(json_esc "${out:-install_failed}")\"}"
    return 1
}

cmd_export_apk() {
    pkg="$1"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { printf '%s\n' '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    _all_apks="$(pm path "$pkg" 2>/dev/null | sed -n 's/^package://p' | tr -d '\r')"
    [ -n "$_all_apks" ] || { printf '%s\n' '{"ok":false,"err":"apk_not_found"}'; return 1; }
    out_dir="/storage/emulated/0/Download/Flow-APKs"
    mkdir -p "$out_dir" 2>/dev/null || { printf '%s\n' '{"ok":false,"err":"mkdir_failed"}'; return 1; }

    _old_ifs="$IFS"
    IFS='
'
    set -- $_all_apks
    IFS="$_old_ifs"
    if [ "$#" -gt 1 ]; then
        dst="$out_dir/${pkg}.apks"
        if stage_notify_dex && CLASSPATH="$STAGE_DEX" "$APP_PROC" /system/bin FlowAppMeta zip_splits "$dst" "$@" >/dev/null 2>&1 && [ -s "$dst" ]; then
            chmod 664 "$dst" 2>/dev/null || true
            am broadcast -a android.intent.action.MEDIA_SCANNER_SCAN_FILE -d "file://$dst" >/dev/null 2>&1 || true
            printf '%s\n' "{\"ok\":true,\"split\":true,\"pkg\":\"$(json_esc "$pkg")\",\"path\":\"$(json_esc "$dst")\"}"
            return 0
        fi
        echo '{"ok":false,"err":"zip_splits_failed"}'
        return 1
    fi

    apk_p="$1"
    [ -n "$apk_p" ] && [ -r "$apk_p" ] || { printf '%s\n' '{"ok":false,"err":"apk_not_found"}'; return 1; }
    dst="$out_dir/${pkg}.apk"
    if cp -f "$apk_p" "$dst" 2>/dev/null && [ -s "$dst" ]; then
        chmod 664 "$dst" 2>/dev/null || true
        am broadcast -a android.intent.action.MEDIA_SCANNER_SCAN_FILE -d "file://$dst" >/dev/null 2>&1 || true
        printf '%s\n' "{\"ok\":true,\"split\":false,\"pkg\":\"$(json_esc "$pkg")\",\"path\":\"$(json_esc "$dst")\"}"
        return 0
    fi
    echo '{"ok":false,"err":"copy_failed"}'
    return 1
}

dir_kb() {
    [ -d "$1" ] || { echo 0; return; }
    du -sk "$1" 2>/dev/null | awk 'NR==1{print $1+0}'
}

clear_dir_contents() {
    d="$1"
    [ -d "$d" ] || return 0
    find "$d" -mindepth 1 -maxdepth 1 -exec rm -rf {} + 2>/dev/null || true
}

cmd_clear_app_cache() {
    ensure_runtime_files
    target="${1:-__ALL__}"
    freed_kb=0
    _run_pkgs="$("$SYS_PS" -A -o STAT=,ARGS= 2>/dev/null | awk 'BEGIN{s="|"} {if ($1 ~ /^Z/) next; p=$2; sub(/:.*/, "", p); if (p ~ /^[a-zA-Z0-9._]+\.[a-zA-Z0-9._]+$/ && index(s, "|" p "|")==0) s = s p "|"} END{print s}')"
    if [ "$target" = "__ALL__" ]; then
        for _root in /data/user/0 /data/user_de/0 /storage/emulated/0/Android/data; do
            [ -d "$_root" ] || continue
            for _appd in "$_root"/*; do
                [ -d "$_appd" ] || continue
                _pkg="${_appd##*/}"
                case "$_pkg" in
                    android|com.flow.app) continue ;;
                esac
                _is_run=0
                case "$_run_pkgs" in *"|${_pkg}|"*) _is_run=1 ;; esac
                for _sub in cache code_cache; do
                    _cd="$_appd/$_sub"
                    [ -d "$_cd" ] || continue
                    [ "$_root" = "/storage/emulated/0/Android/data" ] && [ "$_sub" = "code_cache" ] && continue
                    [ "$_sub" = "code_cache" ] && [ "$_is_run" = "1" ] && continue
                    [ -n "$(ls -A "$_cd" 2>/dev/null)" ] || continue
                    _kb="$(dir_kb "$_cd")"
                    if [ "${_kb:-0}" -gt 0 ] 2>/dev/null; then
                        clear_dir_contents "$_cd"
                        _akb="$(dir_kb "$_cd")"
                        _diff=$((_kb - ${_akb:-0}))
                        [ "$_diff" -gt 0 ] && freed_kb=$((freed_kb + _diff))
                    fi
                done
            done
        done
    else
        printf '%s' "$target" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
        _is_run=0
        case "$_run_pkgs" in *"|${target}|"*) _is_run=1 ;; esac
        for _cd in "/data/user/0/$target/cache" "/data/user/0/$target/code_cache" "/data/user_de/0/$target/cache" "/storage/emulated/0/Android/data/$target/cache"; do
            [ -d "$_cd" ] || continue
            case "$_cd" in */code_cache) [ "$_is_run" = "1" ] && continue ;; esac
            [ -n "$(ls -A "$_cd" 2>/dev/null)" ] || continue
            _kb="$(dir_kb "$_cd")"
            if [ "${_kb:-0}" -gt 0 ] 2>/dev/null; then
                clear_dir_contents "$_cd"
                _akb="$(dir_kb "$_cd")"
                _diff=$((_kb - ${_akb:-0}))
                [ "$_diff" -gt 0 ] && freed_kb=$((freed_kb + _diff))
            fi
        done
    fi
    echo "{\"ok\":true,\"freed_kb\":$freed_kb}"
}

cmd_auto_clean_run() {
    ensure_runtime_files
    freed_kb=0
    _cres="$(cmd_clear_app_cache __ALL__ 2>/dev/null)"
    _ckb="$(printf '%s' "$_cres" | sed -nE 's/.*"freed_kb":([0-9]+).*/\1/p')"
    [ -n "$_ckb" ] && freed_kb=$((freed_kb + _ckb))

    for _cd in /data/anr /data/tombstones /storage/emulated/0/DCIM/.thumbnails /storage/emulated/0/Pictures/.thumbnails /storage/emulated/0/Movies/.thumbnails; do
        [ -d "$_cd" ] || continue
        _kb="$(dir_kb "$_cd")"
        if [ "${_kb:-0}" -gt 0 ] 2>/dev/null; then
            clear_dir_contents "$_cd"
            _akb="$(dir_kb "$_cd")"
            _diff=$((_kb - ${_akb:-0}))
            [ "$_diff" -gt 0 ] && freed_kb=$((freed_kb + _diff))
        fi
    done

    if [ -d /storage/emulated/0 ]; then
        _tkb="$(find /storage/emulated/0 -maxdepth 6 \( -path /storage/emulated/0/Android -o -path /storage/emulated/0/.flow_trash \) -prune -o -type f -mmin +1440 \( -iname '*.tmp' -o -iname '*.temp' -o -iname '*.chk' -o -iname '*.crdownload' -o -iname '*.part' \) -exec du -sk {} + 2>/dev/null | awk '{s+=$1} END{print s+0}')"
        [ "${_tkb:-0}" -gt 0 ] 2>/dev/null && freed_kb=$((freed_kb + _tkb))
        find /storage/emulated/0 -maxdepth 6 \( -path /storage/emulated/0/Android -o -path /storage/emulated/0/.flow_trash \) -prune -o -type f -mmin +1440 \( -iname '*.tmp' -o -iname '*.temp' -o -iname '*.chk' -o -iname '*.crdownload' -o -iname '*.part' \) -exec rm -f {} + 2>/dev/null || true
        find /storage/emulated/0 -maxdepth 4 \( -path /storage/emulated/0/Android -o -path /storage/emulated/0/.flow_trash \) -prune -o -type d -empty -print 2>/dev/null | LC_ALL=C sort -r | while IFS= read -r _ed; do
            case "${_ed#/storage/emulated/0/}" in
                */*) rmdir "$_ed" 2>/dev/null || true ;;
            esac
        done
    fi

    _now="$(date +%s 2>/dev/null || echo 0)"
    printf '%s|%s\n' "$_now" "$freed_kb" > "$CLEAN_LAST" 2>/dev/null
    chmod 644 "$CLEAN_LAST" 2>/dev/null || true
    echo "{\"ok\":true,\"freed_kb\":$freed_kb}"
}

_firewall_apply_locked() {
    ensure_runtime_files
    en="$(get_conf firewall_enabled 0)"
    if [ "$en" != "1" ]; then
        for _ipt in /system/bin/iptables /system/bin/ip6tables; do
            [ -x "$_ipt" ] || continue
            while "$_ipt" -w 2 -D OUTPUT -j flow_fw 2>/dev/null; do :; done
            while "$_ipt" -w 2 -D OUTPUT -j flow_fw_new 2>/dev/null; do :; done
            "$_ipt" -w 2 -F flow_fw 2>/dev/null || true
            "$_ipt" -w 2 -X flow_fw 2>/dev/null || true
            "$_ipt" -w 2 -F flow_fw_new 2>/dev/null || true
            "$_ipt" -w 2 -X flow_fw_new 2>/dev/null || true
        done
        echo '{"ok":true,"enabled":false,"active":false}'
        return 0
    fi

    [ -f "$FW_RULES" ] || : > "$FW_RULES"
    _pm_uids="$(pm list packages -U 2>/dev/null)"
    _flow_uids="$(printf '%s\n' "$_pm_uids" | awk '$1=="package:com.flow.app"{sub(/^uid:/,"",$2); n=split($2,a,","); for(i=1;i<=n;i++) if(a[i]~/^[0-9]+$/) print a[i]; exit}')"

    _rule_cmds="$({
        printf '%s\n' "$_pm_uids" | awk '{p=$1; sub(/^package:/,"",p); sub(/\r$/,"",p); u=$2; sub(/^uid:/,"",u); if (p!="" && u!="") printf "UID\t%s\t%s\n", p, u}'
        awk 'NF>=3 && !/^#/ {printf "RULE\t%s\t%d\t%d\n", $1, $2+0, $3+0}' "$FW_RULES" 2>/dev/null
    } | awk -F'\t' '
        $1=="UID" { uids[$2]=$3; next }
        $1=="RULE" {
            pkg=$2; w=$3+0; c=$4+0
            if (pkg == "android" || pkg == "com.flow.app") next
            ustr = uids[pkg]
            if (ustr != "") {
                n = split(ustr, ua, ",")
                for (i = 1; i <= n; i++) {
                    u = ua[i] + 0
                    if (u >= 10000) {
                        if (w) printf "W:%d\n", u
                        if (c) printf "C:%d\n", u
                        if (w && c) printf "B:%d\n", u
                    }
                }
            }
        }' | sort -u)"

    _fw_batch="$(awk -v fuids="$_flow_uids" -v rules="$_rule_cmds" '
        BEGIN {
            print "*filter"
            print ":flow_fw_new - [0:0]"
            print "-F flow_fw_new"
            print "-A flow_fw_new -o lo -j RETURN"
            print "-A flow_fw_new -m owner --uid-owner 0 -j RETURN"
            print "-A flow_fw_new -m owner --uid-owner 1000 -j RETURN"
            nf = split(fuids, fa, /[ \t\n]+/)
            for (i = 1; i <= nf; i++) {
                if (fa[i] ~ /^[0-9]+$/) printf "-A flow_fw_new -m owner --uid-owner %s -j RETURN\n", fa[i]
            }
            nr = split(rules, ra, /\n/)
            for (i = 1; i <= nr; i++) {
                r = ra[i]
                if (r ~ /^W:/) {
                    u = substr(r, 3)
                    print "-A flow_fw_new -o wlan+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o swlan+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o eth+ -m owner --uid-owner " u " -j REJECT"
                } else if (r ~ /^C:/) {
                    u = substr(r, 3)
                    print "-A flow_fw_new -o rmnet+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o r_rmnet+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o ccmni+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o wwan+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o pdp+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o seth_lte+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o v4-+ -m owner --uid-owner " u " -j REJECT"
                } else if (r ~ /^B:/) {
                    u = substr(r, 3)
                    print "-A flow_fw_new -o tun+ -m owner --uid-owner " u " -j REJECT"
                    print "-A flow_fw_new -o wg+ -m owner --uid-owner " u " -j REJECT"
                }
            }
            print "COMMIT"
        }')"

    _active=0
    for _ipt in /system/bin/iptables /system/bin/ip6tables; do
        [ -x "$_ipt" ] || continue
        _ir="${_ipt}-restore"
        while "$_ipt" -w 2 -D OUTPUT -j flow_fw_new 2>/dev/null; do :; done
        _restored=0
        if [ -x "$_ir" ] && printf '%s\n' "$_fw_batch" | "$_ir" --noflush -w 2 2>/dev/null; then
            _restored=1
        fi
        if [ "$_restored" = "0" ]; then
            "$_ipt" -w 2 -F flow_fw_new 2>/dev/null || true
            "$_ipt" -w 2 -X flow_fw_new 2>/dev/null || true
            "$_ipt" -w 2 -N flow_fw_new 2>/dev/null || continue
            "$_ipt" -w 2 -A flow_fw_new -o lo -j RETURN 2>/dev/null
            "$_ipt" -w 2 -A flow_fw_new -m owner --uid-owner 0 -j RETURN 2>/dev/null
            "$_ipt" -w 2 -A flow_fw_new -m owner --uid-owner 1000 -j RETURN 2>/dev/null
            for _fu in $_flow_uids; do
                "$_ipt" -w 2 -A flow_fw_new -m owner --uid-owner "$_fu" -j RETURN 2>/dev/null
            done
            printf '%s\n' "$_rule_cmds" | while IFS= read -r _rc; do
                case "$_rc" in
                    W:*)
                        _u="${_rc#W:}"
                        for _wi in wlan+ swlan+ eth+; do
                            "$_ipt" -w 2 -A flow_fw_new -o "$_wi" -m owner --uid-owner "$_u" -j REJECT 2>/dev/null
                        done
                        ;;
                    C:*)
                        _u="${_rc#C:}"
                        for _ci in rmnet+ r_rmnet+ ccmni+ wwan+ pdp+ seth_lte+ v4-+; do
                            "$_ipt" -w 2 -A flow_fw_new -o "$_ci" -m owner --uid-owner "$_u" -j REJECT 2>/dev/null
                        done
                        ;;
                    B:*)
                        _u="${_rc#B:}"
                        for _vi in tun+ wg+; do
                            "$_ipt" -w 2 -A flow_fw_new -o "$_vi" -m owner --uid-owner "$_u" -j REJECT 2>/dev/null
                        done
                        ;;
                esac
            done
        fi
        if "$_ipt" -w 2 -I OUTPUT 1 -j flow_fw_new 2>/dev/null; then
            while "$_ipt" -w 2 -D OUTPUT -j flow_fw 2>/dev/null; do :; done
            "$_ipt" -w 2 -F flow_fw 2>/dev/null || true
            "$_ipt" -w 2 -X flow_fw 2>/dev/null || true
            "$_ipt" -w 2 -E flow_fw_new flow_fw 2>/dev/null || true
            "$_ipt" -w 2 -C OUTPUT -j flow_fw 2>/dev/null && _active=1
            "$_ipt" -w 2 -C OUTPUT -j flow_fw_new 2>/dev/null && _active=1
        else
            "$_ipt" -w 2 -F flow_fw_new 2>/dev/null || true
            "$_ipt" -w 2 -X flow_fw_new 2>/dev/null || true
        fi
    done
    [ "$_active" = "1" ] && _act_js="true" || _act_js="false"
    echo "{\"ok\":true,\"enabled\":true,\"active\":$_act_js}"
}

cmd_firewall_apply() {
    cfg_lock
    _firewall_apply_locked
    _fw_rc=$?
    cfg_unlock
    return "$_fw_rc"
}

cmd_firewall_toggle() {
    ensure_runtime_files
    pkg="$1"; iface="$2"; blk="$3"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    case "$pkg" in
        android|com.flow.app) echo '{"ok":false,"err":"protected_pkg"}'; return 1 ;;
    esac
    case "$iface" in wifi|cell) ;; *) echo '{"ok":false,"err":"invalid_iface"}'; return 1 ;; esac
    case "$blk" in 0|1) ;; *) echo '{"ok":false,"err":"invalid_val"}'; return 1 ;; esac

    cfg_lock
    [ -f "$FW_RULES" ] || : > "$FW_RULES"
    awk -v target="$pkg" -v iface="$iface" -v blk="$blk" '
        BEGIN { found=0 }
        NF>=3 && !/^#/ {
            if ($1 == target) {
                found=1
                w = (iface=="wifi") ? blk+0 : $2+0
                c = (iface=="cell") ? blk+0 : $3+0
                if (w || c) printf "%s\t%d\t%d\n", target, w, c
                next
            }
            print $0
        }
        END {
            if (!found && blk+0 == 1) {
                w = (iface=="wifi") ? 1 : 0
                c = (iface=="cell") ? 1 : 0
                printf "%s\t%d\t%d\n", target, w, c
            }
        }' "$FW_RULES" > "$FW_RULES.tmp.$$" && mv -f "$FW_RULES.tmp.$$" "$FW_RULES"
    chmod 644 "$FW_RULES" 2>/dev/null || true

    if [ "$(get_conf firewall_enabled 0)" = "1" ]; then
        _firewall_apply_locked >/dev/null 2>&1 || true
    fi
    cfg_unlock
    [ "$blk" = "1" ] && _bjs="true" || _bjs="false"
    printf '%s\n' "{\"ok\":true,\"pkg\":\"$(json_esc "$pkg")\",\"iface\":\"$iface\",\"blocked\":$_bjs}"
}

cmd_firewall_state() {
    ensure_runtime_files
    [ -f "$FW_RULES" ] || : > "$FW_RULES"
    en="$(get_conf firewall_enabled 0)"
    [ "$en" = "1" ] && _en_js="true" || _en_js="false"
    _act_js="false"
    if [ -x /system/bin/iptables ] && { /system/bin/iptables -w 2 -C OUTPUT -j flow_fw >/dev/null 2>&1 || /system/bin/iptables -w 2 -C OUTPUT -j flow_fw_new >/dev/null 2>&1; }; then
        _act_js="true"
    fi
    _rcnt="$(awk 'NF>=3 && !/^#/ && ($2+0 || $3+0) {c++} END{print c+0}' "$FW_RULES" 2>/dev/null)"
    {
        pm list packages -3 -U 2>/dev/null | awk '{p=$1; sub(/^package:/,"",p); u=$2; sub(/^uid:/,"",u); sub(/,.*/,"",u); sub(/\r$/,"",p); if (p!="" && u~/^[0-9]+$/) printf "PM3\t%s\t%d\n", p, u+0}'
        pm list packages -U 2>/dev/null    | awk '{p=$1; sub(/^package:/,"",p); u=$2; sub(/^uid:/,"",u); sub(/,.*/,"",u); sub(/\r$/,"",p); if (p!="" && u~/^[0-9]+$/) printf "PMA\t%s\t%d\n", p, u+0}'
        awk 'NF>=3 && !/^#/ {printf "RULE\t%s\t%d\t%d\n", $1, $2+0, $3+0}' "$FW_RULES" 2>/dev/null
    } | awk -F'\t' '
        $1=="PM3" { is3[$2]=1; uids[$2]=$3+0; next }
        $1=="PMA" { allp[$2]=1; if (!($2 in uids)) uids[$2]=$3+0; next }
        $1=="RULE" { if ($3+0 || $4+0) { rw[$2]=$3+0; rc[$2]=$4+0 } next }
        END {
            split("com.android.chrome com.google.android.youtube com.google.android.gm com.google.android.apps.maps com.android.vending com.google.android.googlequicksearchbox", net_sys, " ")
            for (k in is3) inc[k]=1
            for (k in rw) inc[k]=1
            for (i in net_sys) if (net_sys[i] in allp) inc[net_sys[i]]=1
            delete inc["android"]; delete inc["com.flow.app"]
            for (p in inc) {
                if (uids[p] >= 10000) {
                    b = (rw[p] || rc[p]) ? "0" : "1"
                    u = is3[p] ? "0" : "1"
                    printf "%s%s_%s\t%s\t%d\t%d\t%d\t%d\n", b, u, p, p, uids[p]+0, is3[p]?1:0, rw[p]?1:0, rc[p]?1:0
                }
            }
        }' | LC_ALL=C sort | awk -F'\t' -v en_js="$_en_js" -v act_js="$_act_js" -v rcnt="${_rcnt:-0}" '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        BEGIN { printf "{\"ok\":true,\"enabled\":%s,\"active\":%s,\"rules_count\":%d,\"apps\":[", en_js, act_js, rcnt+0; first=1 }
        {
            if (!first) printf ","
            first=0
            printf "{\"pkg\":\"%s\",\"uid\":%d,\"user_app\":%s,\"wifi_blocked\":%s,\"cell_blocked\":%s}",
                jesc($2), $3+0, ($4+0)?"true":"false", ($5+0)?"true":"false", ($6+0)?"true":"false"
        }
        END { printf "]}\n" }'
}

adblock_ensure_files() {
    mkdir -p "$ADB_DIR" 2>/dev/null
    chmod 755 "$ADB_DIR" 2>/dev/null || true
    if [ ! -s "$ADB_BASE" ] && [ -s "$MODDIR/config/adblock_base.hosts" ]; then
        cp -f "$MODDIR/config/adblock_base.hosts" "$ADB_BASE" 2>/dev/null
        chmod 644 "$ADB_BASE" 2>/dev/null || true
    fi
    [ -f "$ADB_WL" ] || { : > "$ADB_WL"; chmod 644 "$ADB_WL" 2>/dev/null || true; }
}

adblock_build_hosts() {
    adblock_ensure_files
    [ -s "$ADB_BASE" ] || return 1
    awk -v wl_file="$ADB_WL" '
        BEGIN {
            while ((getline l < wl_file) > 0) {
                gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", l)
                l = tolower(l)
                if (l != "" && substr(l, 1, 1) != "#") wl[l] = 1
            }
            close(wl_file)
            print "127.0.0.1 localhost"
            print "::1 localhost"
            print "::1 ip6-localhost"
        }
        {
            sub(/#.*/, "", $0)
            gsub(/\r/, "", $0)
            if (NF >= 2 && ($1 == "0.0.0.0" || $1 == "127.0.0.1")) {
                d = tolower($2)
                if (d == "" || d == "localhost" || d == "localhost.localdomain" || d == "ip6-localhost" || d == "local" || d == "broadcasthost" || d == "0.0.0.0") next
                if (d in wl) next
                if (!(d in seen)) {
                    seen[d] = 1
                    print "0.0.0.0 " d
                }
            }
        }' "$ADB_BASE" > "$ADB_HOSTS.tmp.$$" || { rm -f "$ADB_HOSTS.tmp.$$"; return 1; }
    mv -f "$ADB_HOSTS.tmp.$$" "$ADB_HOSTS"
    chmod 644 "$ADB_HOSTS" 2>/dev/null || true
    chcon u:object_r:system_file:s0 "$ADB_HOSTS" 2>/dev/null || restorecon "$ADB_HOSTS" 2>/dev/null || true
}

_adblock_mounts_file() {
    [ -r /proc/1/mounts ] && echo "/proc/1/mounts" || echo "/proc/mounts"
}

_adblock_is_mounted() {
    grep -q ' /system/etc/hosts ' "$(_adblock_mounts_file)" 2>/dev/null
}

_adblock_susfs_run() {
    if command -v ksu_susfs >/dev/null 2>&1; then
        ksu_susfs "$@"
        return $?
    fi
    if command -v ksud >/dev/null 2>&1; then
        ksud susfs "$@"
        return $?
    fi
    return 127
}

_adblock_has_susfs_redirect() {
    _adblock_susfs_run show enabled_features 2>/dev/null | grep -Fq "CONFIG_KSU_SUSFS_OPEN_REDIRECT"
}

_adblock_file_ino() {
    _ino="$(stat -c '%i' "$1" 2>/dev/null | tr -dc '0-9')"
    if [ -z "$_ino" ]; then
        _ino="$(ls -id "$1" 2>/dev/null | awk '{print $1}' | tr -dc '0-9')"
    fi
    printf '%s' "$_ino"
}

_adblock_effective_mode() {
    _m="$(get_conf adblock_mode "")"
    case "$_m" in
        dns|hosts)
            printf '%s\n' "$_m"
            return 0
            ;;
    esac
    if [ "$(get_conf adblock_enabled 0)" = "1" ]; then
        echo "hosts"
    else
        echo "dns"
    fi
}

_adblock_dns_host() {
    _h="$(get_conf adblock_dns_host dns.adguard-dns.com)"
    _h="$(printf '%s' "$_h" | tr 'A-Z' 'a-z')"
    [ -n "$_h" ] && [ "${#_h}" -le 253 ] || return 1
    case "$_h" in
        *[!a-z0-9.-]*) return 1 ;;
    esac
    if printf '%s\n' "$_h" | grep -qE '^[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?(\.[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?)+$' && \
       printf '%s\n' "$_h" | grep -qE '\.[a-z0-9-]*[a-z][a-z0-9-]*$'; then
        printf '%s\n' "$_h"
        return 0
    fi
    return 1
}

_adblock_dns_snapshot_once() {
    _snap="${ADB_DNS_SNAP:-$ADB_DIR/private_dns_snap.conf}"
    [ ! -f "$_snap" ] || return 0
    mkdir -p "${_snap%/*}" 2>/dev/null || true
    _om="$(settings get global private_dns_mode 2>/dev/null | tr -d '\r\n')"
    _os="$(settings get global private_dns_specifier 2>/dev/null | tr -d '\r\n')"
    if [ -z "$_om" ] || [ "$_om" = "null" ]; then _om="__NULL__"; fi
    if [ -z "$_os" ] || [ "$_os" = "null" ]; then _os="__NULL__"; fi
    _stmp="${_snap}.tmp.$$"
    if printf 'orig_mode=%s\norig_spec=%s\n' "$_om" "$_os" > "$_stmp" 2>/dev/null; then
        chmod 644 "$_stmp" 2>/dev/null || true
        mv -f "$_stmp" "$_snap" 2>/dev/null || { rm -f "$_stmp" 2>/dev/null; return 1; }
        return 0
    fi
    rm -f "$_stmp" 2>/dev/null || true
    return 1
}

_adblock_dns_restore() {
    _snap="${ADB_DNS_SNAP:-$ADB_DIR/private_dns_snap.conf}"
    [ -r "$_snap" ] || return 0
    _om="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_mode"){print substr($0,i+1); exit}}' "$_snap" 2>/dev/null | tr -d '\r\n')"
    _os="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_spec"){print substr($0,i+1); exit}}' "$_snap" 2>/dev/null | tr -d '\r\n')"
    if [ "$_om" = "__NULL__" ] || [ -z "$_om" ]; then
        settings delete global private_dns_mode >/dev/null 2>&1 || true
    else
        settings put global private_dns_mode "$_om" >/dev/null 2>&1 || true
    fi
    if [ "$_os" = "__NULL__" ] || [ -z "$_os" ]; then
        settings delete global private_dns_specifier >/dev/null 2>&1 || true
    else
        settings put global private_dns_specifier "$_os" >/dev/null 2>&1 || true
    fi
    rm -f "$_snap" 2>/dev/null || true
    return 0
}

_adblock_dns_is_active() {
    _dh="$(_adblock_dns_host 2>/dev/null)" || return 1
    [ -n "$_dh" ] || return 1
    _dm="$(settings get global private_dns_mode 2>/dev/null | tr -d '\r\n')"
    [ "$_dm" = "hostname" ] || return 1
    _ds="$(settings get global private_dns_specifier 2>/dev/null | tr -d '\r\n' | tr 'A-Z' 'a-z')"
    [ "$_ds" = "$_dh" ]
}

_adblock_is_active() {
    if [ "$(get_conf adblock_enabled 0)" = "1" ]; then
        if command -v _adblock_effective_mode >/dev/null 2>&1; then
            _am="$(_adblock_effective_mode)"
        else
            _am="$(get_conf adblock_mode "")"
            [ "$_am" = "dns" ] || _am="hosts"
        fi
        if [ "$_am" = "dns" ]; then
            if command -v _adblock_dns_is_active >/dev/null 2>&1; then
                _adblock_dns_is_active
                return $?
            fi
            return 1
        fi
    fi
    if [ -f "$ADB_SUSFS_MARK" ] && [ -s "$ADB_LIVE_HOSTS" ]; then
        return 0
    fi
    _adblock_is_mounted
}

_adblock_backend_name() {
    if [ "$(get_conf adblock_enabled 0)" = "1" ]; then
        if command -v _adblock_effective_mode >/dev/null 2>&1; then
            _am="$(_adblock_effective_mode)"
        else
            _am="$(get_conf adblock_mode "")"
            [ "$_am" = "dns" ] || _am="hosts"
        fi
        if [ "$_am" = "dns" ]; then
            if command -v _adblock_dns_is_active >/dev/null 2>&1 && _adblock_dns_is_active; then
                echo "private_dns"
            else
                echo "none"
            fi
            return 0
        fi
    fi
    if [ -f "$ADB_SUSFS_MARK" ] && [ -s "$ADB_LIVE_HOSTS" ]; then
        echo "susfs_redirect"
    elif _adblock_is_mounted; then
        if [ -f "$ADB_UMOUNT_MARK" ] || [ -f "$ADB_KUMOUNT_MARK" ]; then
            echo "bind_umount"
        else
            echo "bind"
        fi
    else
        echo "none"
    fi
}

_adblock_stock_hosts_dump() {
    if [ -r /system/etc/hosts ] && ! _adblock_is_mounted; then
        _lc="$(wc -l < /system/etc/hosts 2>/dev/null | tr -dc '0-9')"
        if [ "${_lc:-99}" -gt 0 ] && [ "${_lc:-99}" -le 16 ] 2>/dev/null; then
            cat /system/etc/hosts 2>/dev/null && return 0
        fi
    fi
    printf '127.0.0.1       localhost\n::1             ip6-localhost\n'
}

_adblock_write_live_inplace() {
    _src="$1"
    _ctx="${2:-u:object_r:net_data_file:s0}"
    _dst="$ADB_LIVE_HOSTS"
    [ -d "$ADB_LIVE_DIR" ] || return 1
    [ -L "$_dst" ] && { rm -f "$_dst" 2>/dev/null || return 1; }
    [ -f "$_dst" ] || { : > "$_dst" 2>/dev/null || return 1; }
    if [ "$_src" = "__STOCK__" ]; then
        _adblock_stock_hosts_dump > "$_dst" || return 1
    else
        cat "$_src" > "$_dst" || return 1
    fi
    chown 0:0 "$_dst" 2>/dev/null || true
    chmod 644 "$_dst" 2>/dev/null || true
    chcon "$_ctx" "$_dst" 2>/dev/null || true
    return 0
}

_adblock_umount_hosts() {
    _um_i=0
    while _adblock_is_mounted && [ "$_um_i" -lt 6 ]; do
        nsenter -t 1 -m -- umount -l /system/etc/hosts 2>/dev/null || umount -l /system/etc/hosts 2>/dev/null || break
        _um_i=$((_um_i + 1))
    done
}

_adblock_clear_umount_config() {
    if [ -f "$ADB_KUMOUNT_MARK" ] || [ -f "$ADB_UMOUNT_MARK" ]; then
        command -v ksud >/dev/null 2>&1 && ksud kernel umount del /system/etc/hosts >/dev/null 2>&1 || true
        rm -f "$ADB_KUMOUNT_MARK" 2>/dev/null || true
    fi
    if [ -f "$ADB_UMOUNT_MARK" ]; then
        command -v ksud >/dev/null 2>&1 && ksud umount-config del /system/etc/hosts >/dev/null 2>&1 || true
        rm -f "$ADB_UMOUNT_MARK" 2>/dev/null || true
    fi
}

_adblock_disable_locked() {
    _adblock_umount_hosts
    _adblock_clear_umount_config
    if [ -f "$ADB_SUSFS_REG" ]; then
        # Keep existing inode alive with clean stock localhost entries while kernel open_redirect is registered this boot
        _adblock_write_live_inplace "__STOCK__" "u:object_r:net_data_file:s0" >/dev/null 2>&1 || true
        rm -f "$ADB_SUSFS_MARK" 2>/dev/null || true
    else
        rm -f "$ADB_SUSFS_MARK" "$ADB_LIVE_HOSTS" 2>/dev/null || true
    fi
    if command -v _adblock_dns_restore >/dev/null 2>&1; then
        _adblock_dns_restore
    fi
}

_adblock_apply_locked() {
    adblock_ensure_files
    mkdir -p "$RT_DIR" 2>/dev/null || true
    en="$(get_conf adblock_enabled 0)"
    if [ "$en" != "1" ]; then
        _adblock_disable_locked
        echo '{"ok":true,"enabled":false,"mounted":false,"backend":"none"}'
        return 0
    fi
    if command -v _adblock_effective_mode >/dev/null 2>&1; then
        _mode="$(_adblock_effective_mode)"
    else
        _mode="$(get_conf adblock_mode "")"
        [ "$_mode" = "dns" ] || _mode="hosts"
    fi
    if [ "$_mode" = "dns" ]; then
        # Disable hosts-only cleanly without touching Private DNS snapshot
        _adblock_umount_hosts
        _adblock_clear_umount_config
        if [ -f "$ADB_SUSFS_REG" ]; then
            _adblock_write_live_inplace "__STOCK__" "u:object_r:net_data_file:s0" >/dev/null 2>&1 || true
            rm -f "$ADB_SUSFS_MARK" 2>/dev/null || true
        else
            rm -f "$ADB_SUSFS_MARK" "$ADB_LIVE_HOSTS" 2>/dev/null || true
        fi
        _host=""
        if command -v _adblock_dns_host >/dev/null 2>&1; then
            _host="$(_adblock_dns_host 2>/dev/null)" || _host=""
        fi
        if [ -z "$_host" ]; then
            echo '{"ok":false,"err":"dns_apply_failed"}'
            return 1
        fi
        _had_snap=0
        [ -f "${ADB_DNS_SNAP:-$ADB_DIR/private_dns_snap.conf}" ] && _had_snap=1
        if ! _adblock_dns_snapshot_once; then
            echo '{"ok":false,"err":"dns_apply_failed"}'
            return 1
        fi
        if settings put global private_dns_specifier "$_host" >/dev/null 2>&1 && \
           settings put global private_dns_mode hostname >/dev/null 2>&1; then
            echo '{"ok":true,"enabled":true,"mounted":true,"backend":"private_dns"}'
            return 0
        fi
        [ "$_had_snap" = "0" ] && _adblock_dns_restore
        echo '{"ok":false,"err":"dns_apply_failed"}'
        return 1
    fi

    if command -v _adblock_dns_restore >/dev/null 2>&1; then
        _adblock_dns_restore
    fi
    if ! adblock_build_hosts; then
        echo '{"ok":false,"err":"build_hosts_failed"}'
        return 1
    fi

    # Tier 1 (Banking-Safe, Zero Mount): SUSFS open_redirect (UID scheme 1 = non-su root / netd only)
    if _adblock_has_susfs_redirect && [ -d "$ADB_LIVE_DIR" ]; then
        _adblock_umount_hosts
        _adblock_clear_umount_config
        if _adblock_write_live_inplace "$ADB_HOSTS" "u:object_r:net_data_file:s0"; then
            _cur_ino="$(_adblock_file_ino "$ADB_LIVE_HOSTS")"
            if _adblock_susfs_run add_open_redirect /system/etc/hosts "$ADB_LIVE_HOSTS" 1 >/dev/null 2>&1; then
                printf '%s\n' "${_cur_ino:-1}" > "$ADB_SUSFS_REG" 2>/dev/null || true
                printf '%s\n' "${_cur_ino:-1}" > "$ADB_SUSFS_MARK" 2>/dev/null || true
                echo '{"ok":true,"enabled":true,"mounted":true,"backend":"susfs_redirect"}'
                return 0
            fi
        fi
    fi

    # Tier 2 / 3 (Non-SUSFS Fallback): bind-mount from /data/misc/net (never /data/adb/flow_engine) + live & persistent ksud umount
    _mnt_src="$ADB_HOSTS"
    if [ -d "$ADB_LIVE_DIR" ] && _adblock_write_live_inplace "$ADB_HOSTS" "u:object_r:system_file:s0"; then
        _mnt_src="$ADB_LIVE_HOSTS"
    fi
    _adblock_umount_hosts
    if nsenter -t 1 -m -- mount --bind "$_mnt_src" /system/etc/hosts 2>/dev/null || mount --bind "$_mnt_src" /system/etc/hosts 2>/dev/null; then
        _bk="bind"
        if command -v ksud >/dev/null 2>&1; then
            # 1. Persistent umount-config (for future boots)
            if [ -f "$ADB_UMOUNT_MARK" ]; then
                _bk="bind_umount"
            elif ! ksud umount-config list 2>/dev/null | grep -Fq '/system/etc/hosts'; then
                if ksud umount-config add -f 2 /system/etc/hosts >/dev/null 2>&1 || ksud umount-config add /system/etc/hosts >/dev/null 2>&1; then
                    : > "$ADB_UMOUNT_MARK" 2>/dev/null || true
                    _bk="bind_umount"
                fi
            else
                _bk="bind_umount"
            fi
            # 2. Live kernel umount list (applies immediately to newly launched non-root apps without reboot)
            if [ -f "$ADB_KUMOUNT_MARK" ]; then
                _bk="bind_umount"
            elif ! ksud kernel umount list 2>/dev/null | grep -Fq '/system/etc/hosts'; then
                if ksud kernel umount add -f 2 /system/etc/hosts >/dev/null 2>&1 || ksud kernel umount add /system/etc/hosts >/dev/null 2>&1; then
                    : > "$ADB_KUMOUNT_MARK" 2>/dev/null || true
                    _bk="bind_umount"
                fi
            else
                _bk="bind_umount"
            fi
        fi
        printf '%s\n' "{\"ok\":true,\"enabled\":true,\"mounted\":true,\"backend\":\"$_bk\"}"
        return 0
    fi
    echo '{"ok":false,"err":"mount_failed"}'
    return 1
}

cmd_adblock_apply() {
    cfg_lock || return 1
    _adblock_apply_locked
    _ab_rc=$?
    cfg_unlock
    return "$_ab_rc"
}

cmd_adblock_update() {
    adblock_ensure_files
    _url="https://raw.githubusercontent.com/StevenBlack/hosts/master/hosts"
    _tmpf="$ADB_BASE.tmp.$$"
    rm -f "$_tmpf"
    _dl_ok=0
    _curl="/system/bin/curl"
    [ -x "$_curl" ] || _curl="$(command -v curl 2>/dev/null)"
    if [ -x "$_curl" ]; then
        "$_curl" -fsSL --connect-timeout 15 --max-time 45 "$_url" -o "$_tmpf" 2>/dev/null && [ -s "$_tmpf" ] && _dl_ok=1
    fi
    if [ "$_dl_ok" = "0" ] && stage_notify_dex; then
        rm -f "$_tmpf"
        CLASSPATH="$STAGE_DEX" "$APP_PROC" /system/bin FlowAppMeta download "$_url" "$_tmpf" >/dev/null 2>&1 && [ -s "$_tmpf" ] && _dl_ok=1
    fi
    if [ "$_dl_ok" = "0" ]; then
        _bb=""
        for _cand in "$(command -v busybox 2>/dev/null)" /data/adb/ksu/bin/busybox /data/adb/ap/bin/busybox /data/adb/magisk/busybox; do
            if [ -n "$_cand" ] && [ -x "$_cand" ]; then
                _bb="$_cand"
                break
            fi
        done
        if [ -n "$_bb" ]; then
            rm -f "$_tmpf"
            "$_bb" wget -q -T 45 -O "$_tmpf" "$_url" 2>/dev/null && [ -s "$_tmpf" ] && _dl_ok=1
        fi
    fi
    if [ "$_dl_ok" != "1" ]; then
        rm -f "$_tmpf"
        printf '%s\n' '{"ok":false,"err":"download_failed"}'
        return 1
    fi
    _dcnt="$(grep -cE '^(0\.0\.0\.0|127\.0\.0\.1)[[:space:]]+[a-zA-Z0-9.-]+' "$_tmpf" 2>/dev/null)"
    case "$_dcnt" in ''|*[!0-9]*) _dcnt=0 ;; esac
    if [ "$_dcnt" -lt 1000 ]; then
        rm -f "$_tmpf"
        printf '%s\n' '{"ok":false,"err":"invalid_hosts_feed"}'
        return 1
    fi
    cfg_lock
    mv -f "$_tmpf" "$ADB_BASE"
    chmod 644 "$ADB_BASE" 2>/dev/null || true
    _now="$(date +%s 2>/dev/null || echo 0)"
    printf '%s\n' "$_now" > "$ADB_META" 2>/dev/null
    chmod 644 "$ADB_META" 2>/dev/null || true
    if [ "$(get_conf adblock_enabled 0)" = "1" ] && [ "$(_adblock_effective_mode)" = "hosts" ]; then
        _adblock_apply_locked >/dev/null 2>&1 || true
    fi
    cfg_unlock
    printf '%s\n' "{\"ok\":true,\"domains\":$_dcnt,\"updated_ts\":$_now}"
}

cmd_adblock_whitelist() {
    adblock_ensure_files
    act="$1"; dom="$(printf '%s' "$2" | tr 'A-Z' 'a-z')"
    printf '%s' "$dom" | grep -qE '^[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?(\.[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?)+$' || { echo '{"ok":false,"err":"invalid_domain"}'; return 1; }
    cfg_lock
    if [ "$act" = "add" ]; then
        awk -v d="$dom" 'BEGIN{seen=0} {gsub(/\r/,""); if($0==d) seen=1; if($0!="") print $0} END{if(!seen) print d}' "$ADB_WL" > "$ADB_WL.tmp.$$" && mv -f "$ADB_WL.tmp.$$" "$ADB_WL"
    elif [ "$act" = "del" ]; then
        awk -v d="$dom" '{gsub(/\r/,""); if($0!=d && $0!="") print $0}' "$ADB_WL" > "$ADB_WL.tmp.$$" && mv -f "$ADB_WL.tmp.$$" "$ADB_WL"
    else
        cfg_unlock
        echo '{"ok":false,"err":"invalid_action"}'; return 1
    fi
    chmod 644 "$ADB_WL" 2>/dev/null || true
    if [ "$(get_conf adblock_enabled 0)" = "1" ] && [ "$(_adblock_effective_mode)" = "hosts" ]; then
        _adblock_apply_locked >/dev/null 2>&1 || true
    fi
    cfg_unlock
    printf '%s\n' "{\"ok\":true,\"action\":\"$act\",\"domain\":\"$(json_esc "$dom")\"}"
}

cmd_adblock_state() {
    adblock_ensure_files
    en="$(get_conf adblock_enabled 0)"
    [ "$en" = "1" ] && _en_js="true" || _en_js="false"
    if command -v _adblock_effective_mode >/dev/null 2>&1; then
        _mode="$(_adblock_effective_mode)"
    else
        _mode="$(get_conf adblock_mode "")"
        if [ "$_mode" != "dns" ] && [ "$_mode" != "hosts" ]; then
            [ "$en" = "1" ] && _mode="hosts" || _mode="dns"
        fi
    fi
    _dhost=""
    if command -v _adblock_dns_host >/dev/null 2>&1; then
        _dhost="$(_adblock_dns_host 2>/dev/null)" || _dhost=""
    fi
    [ -n "$_dhost" ] || _dhost="dns.adguard-dns.com"
    _bk="$(_adblock_backend_name)"
    _mnt_js="false"
    [ "$_bk" != "none" ] && _mnt_js="true"
    _src="$ADB_BASE"
    [ -s "$ADB_HOSTS" ] && _src="$ADB_HOSTS"
    _dcnt="$(awk '($1=="0.0.0.0" || $1=="127.0.0.1") && $2!="0.0.0.0" && $2!="localhost" && $2!="ip6-localhost" && $2!="broadcasthost" {c++} END{print c+0}' "$_src" 2>/dev/null)"
    _uts=0
    [ -r "$ADB_META" ] && _uts="$(cat "$ADB_META" 2>/dev/null | tr -dc '0-9')"
    [ -n "$_uts" ] || _uts=0
    _wl_json="$(awk '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        BEGIN { printf "["; first=1 }
        NF>0 && !/^#/ {
            gsub(/^[[:space:]]+|[[:space:]]+$|\r/, "", $0)
            if ($0 != "") {
                if (!first) printf ","
                first=0
                printf "\"%s\"", jesc($0)
            }
        }
        END { printf "]" }' "$ADB_WL" 2>/dev/null)"
    [ -n "$_wl_json" ] || _wl_json="[]"
    printf '%s\n' "{\"ok\":true,\"enabled\":$_en_js,\"mounted\":$_mnt_js,\"mode\":\"$(json_esc "$_mode")\",\"backend\":\"$_bk\",\"dns_host\":\"$(json_esc "$_dhost")\",\"domains\":${_dcnt:-0},\"updated_ts\":$_uts,\"whitelist\":$_wl_json}"
}

cmd_appctrl_state() {
    ensure_runtime_files
    [ -f "$AUTOSTART_LIST" ] || : > "$AUTOSTART_LIST"
    _ime="$(settings get secure default_input_method 2>/dev/null | cut -d/ -f1 | tr -d '\r\n')"
    _rm_p=""
    if [ -r "$ROOT_MGR_CACHE" ]; then
        IFS='|' read -r _rm_p _ _ < "$ROOT_MGR_CACHE"
    fi

    {
        pm list packages -3 2>/dev/null | awk '{sub(/^package:/,""); gsub(/\r$/,""); if ($0!="") printf "P3\t%s\n", $0}'
        pm list packages -s 2>/dev/null | awk '{sub(/^package:/,""); gsub(/\r$/,""); if ($0!="") printf "PS\t%s\n", $0}'
        pm list packages -d 2>/dev/null | awk '{sub(/^package:/,""); gsub(/\r$/,""); if ($0!="") printf "PD\t%s\n", $0}'
        cmd package query-receivers --brief -a android.intent.action.BOOT_COMPLETED 2>/dev/null | awk '{gsub(/^[ \t]+|[ \t\r]+$/, ""); if (index($0,"/")>0 && $0 !~ /=/) { split($0,pr,"/"); if (pr[1] ~ /^[a-zA-Z0-9._]+$/) printf "BOOT\t%s\n", pr[1] }}'
        awk -F'|' 'NF>=1 && !/^#/ && $1!="" {printf "BLK\t%s\n", $1}' "$AUTOSTART_LIST" 2>/dev/null
    } | awk -F'\t' -v home="$HOME_LAUNCHER" -v ime="$_ime" -v rmp="$_rm_p" '
        function is_prot(p) {
            if (home != "" && p == home) return 1
            if (ime != "" && p == ime) return 1
            if (rmp != "" && p == rmp) return 1
            if (p ~ /^(android|com\.android\.systemui|com\.flow\.app|com\.android\.phone|com\.android\.deskclock|com\.google\.android\.deskclock|com\.android\.launcher3|com\.termux|me\.weishu\.kernelsu|com\.rifsxd\.ksunext|me\.bmax\.apatch|com\.topjohnwu\.magisk|io\.github\.huskydg\.magisk|com\.dergoogler\.mmrl|io\.github\.a13e300\.ksuwebui|com\.android\.settings|com\.android\.providers\.telephony|com\.android\.providers\.settings|com\.android\.providers\.contacts|com\.android\.providers\.media|com\.android\.providers\.downloads|com\.android\.externalstorage|com\.android\.webview|com\.google\.android\.webview|com\.android\.packageinstaller|com\.google\.android\.packageinstaller|com\.android\.documentsui|com\.google\.android\.documentsui|com\.google\.android\.gms|com\.google\.android\.gsf|com\.android\.vending|com\.android\.permissioncontroller|com\.google\.android\.permissioncontroller|com\.android\.bluetooth|com\.android\.nfc|com\.android\.server\.telecom|com\.android\.keychain|com\.android\.certinstaller|com\.android\.ext\.services|com\.google\.android\.ext\.services|com\.android\.connectivity\.resources|com\.google\.android\.connectivity\.resources|com\.android\.shell|com\.android\.se)$/) return 1
            if (p ~ /^(com\.sukisu\.|com\.android\.providers\.(media|downloads)\.|com\.google\.android\.providers\.(media|downloads)\.|com\.android\.inputmethod\.|com\.google\.android\.inputmethod\.|com\.android\.wifi\.|com\.google\.android\.wifi\.|com\.android\.networkstack|com\.google\.android\.networkstack|.*bakasu.*)/) return 1
            return 0
        }
        $1=="P3" { is3[$2]=1; allp[$2]=1; next }
        $1=="PS" { allp[$2]=1; next }
        $1=="PD" { dis[$2]=1; next }
        $1=="BOOT" { hasboot[$2]=1; next }
        $1=="BLK" { blk[$2]=1; next }
        END {
            for (p in allp) {
                if (p == "android" || p == "com.flow.app") continue
                u = is3[p] ? "0" : "1"
                hb = (hasboot[p] || blk[p]) ? 1 : 0
                printf "%s_%s\t%s\t%d\t%d\t%d\t%d\t%d\n", u, p, p, is3[p]?1:0, dis[p]?1:0, is_prot(p)?1:0, hb, blk[p]?1:0
            }
        }' | LC_ALL=C sort | awk -F'\t' '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        BEGIN { printf "{\"ok\":true,\"apps\":["; first=1 }
        {
            if (!first) printf ","
            first=0
            printf "{\"pkg\":\"%s\",\"user_app\":%s,\"disabled\":%s,\"protected\":%s,\"has_boot\":%s,\"autostart_blocked\":%s}",
                jesc($2), ($3+0)?"true":"false", ($4+0)?"true":"false", ($5+0)?"true":"false", ($6+0)?"true":"false", ($7+0)?"true":"false"
        }
        END { printf "]}\n" }'
}

cmd_appctrl_detail() {
    ensure_runtime_files
    pkg="$1"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    _pkg_re="$(printf '%s' "$pkg" | sed 's/\./\\./g')"
    [ -f "$AUTOSTART_LIST" ] || : > "$AUTOSTART_LIST"
    _dis=0
    pm list packages -d 2>/dev/null | sed 's/^package://; s/\r$//' | grep -Fxq "$pkg" && _dis=1
    _prot=0
    is_debloat_protected "$pkg" && _prot=1
    _blk=0
    grep -q "^${_pkg_re}|" "$AUTOSTART_LIST" 2>/dev/null && _blk=1
    _hb="$_blk"
    if [ "$_hb" = "0" ] && cmd package query-receivers --brief -a android.intent.action.BOOT_COMPLETED 2>/dev/null | grep -qE "^[[:space:]]*${_pkg_re}/"; then
        _hb=1
    fi

    cmd appops get "$pkg" 2>/dev/null | awk -v pkg="$pkg" -v dis="$_dis" -v prot="$_prot" -v hb="$_hb" -v blk="$_blk" '
        function jesc(s) { gsub(/\\/, "\\\\", s); gsub(/"/, "\\\"", s); gsub(/\r/, "", s); return s }
        BEGIN { prbg=-1; urbg=-1; pclip=-1; uclip=-1; cloc=-1; floc=-1; ucloc=-1; ufloc=-1; pwake=-1; uwake=-1 }
        {
            s = $0
            gsub(/^[ \t]+|[ \t\r]+$/, "", s)
            is_uid = (s ~ /^Uid mode:[ \t]*/) ? 1 : 0
            if (is_uid) sub(/^Uid mode:[ \t]*/, "", s)
            c = index(s, ":")
            if (c > 0) {
                k = substr(s, 1, c-1)
                v = substr(s, c+1)
                gsub(/^[ \t]+/, "", v)
                sub(/[; ].*/, "", v)
                val = (v == "ignore" || v == "deny") ? 0 : 1
                if (k == "RUN_ANY_IN_BACKGROUND" || k == "RUN_IN_BACKGROUND") {
                    if (is_uid) { if (urbg < 0 || val == 0) urbg = val } else { if (prbg < 0 || val == 0) prbg = val }
                } else if (k == "READ_CLIPBOARD") {
                    if (is_uid) uclip = val; else pclip = val
                } else if (k == "COARSE_LOCATION") {
                    if (is_uid) ucloc = val; else cloc = val
                } else if (k == "FINE_LOCATION") {
                    if (is_uid) ufloc = val; else floc = val
                } else if (k == "WAKE_LOCK") {
                    if (is_uid) uwake = val; else pwake = val
                }
            }
        }
        END {
            run_bg = (urbg >= 0) ? urbg : ((prbg >= 0) ? prbg : 1)
            clip = (uclip >= 0) ? uclip : ((pclip >= 0) ? pclip : 1)
            ec = (ucloc >= 0) ? ucloc : cloc
            ef = (ufloc >= 0) ? ufloc : floc
            loc = (ec < 0 && ef < 0) ? 1 : ((ec == 1 || ef == 1) ? 1 : 0)
            wake = (uwake >= 0) ? uwake : ((pwake >= 0) ? pwake : 1)
            printf "{\"ok\":true,\"pkg\":\"%s\",\"protected\":%s,\"disabled\":%s,\"has_boot\":%s,\"autostart_blocked\":%s,\"run_bg\":%s,\"clipboard\":%s,\"location\":%s,\"wakelock\":%s}\n",
                jesc(pkg), prot?"true":"false", dis?"true":"false", hb?"true":"false", blk?"true":"false",
                run_bg?"true":"false", clip?"true":"false", loc?"true":"false", wake?"true":"false"
        }'
}

cmd_appctrl_autostart() {
    ensure_runtime_files
    pkg="$1"; blk="$2"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { echo '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    case "$blk" in 0|1) ;; *) echo '{"ok":false,"err":"invalid_val"}'; return 1 ;; esac
    _pkg_re="$(printf '%s' "$pkg" | sed 's/\./\\./g')"
    cfg_lock
    [ -f "$AUTOSTART_LIST" ] || : > "$AUTOSTART_LIST"

    if [ "$blk" = "1" ]; then
        if is_debloat_protected "$pkg"; then
            cfg_unlock
            echo '{"ok":false,"err":"protected_pkg"}'
            return 1
        fi
        _comps="$(cmd package query-receivers --brief -a android.intent.action.BOOT_COMPLETED 2>/dev/null | sed -nE "s/^[[:space:]]*(${_pkg_re}\/[^[:space:]]+).*/\1/p")"
        _cnt=0
        for _c in $_comps; do
            if pm disable "$_c" </dev/null >/dev/null 2>&1; then
                _cnt=$((_cnt + 1))
                grep -Fxq "${pkg}|${_c}" "$AUTOSTART_LIST" 2>/dev/null || printf '%s|%s\n' "$pkg" "$_c" >> "$AUTOSTART_LIST"
            fi
        done
        chmod 644 "$AUTOSTART_LIST" 2>/dev/null || true
        cfg_unlock
        printf '%s\n' "{\"ok\":true,\"pkg\":\"$(json_esc "$pkg")\",\"blocked\":true,\"count\":$_cnt}"
    else
        _cnt=0
        _comps="$(awk -F'|' -v p="$pkg" '$1==p && $2!=""{print $2}' "$AUTOSTART_LIST" 2>/dev/null)"
        for _c in $_comps; do
            pm enable "$_c" </dev/null >/dev/null 2>&1 && _cnt=$((_cnt + 1))
        done
        awk -F'|' -v p="$pkg" '$1!=p' "$AUTOSTART_LIST" > "$AUTOSTART_LIST.tmp.$$" && mv -f "$AUTOSTART_LIST.tmp.$$" "$AUTOSTART_LIST"
        chmod 644 "$AUTOSTART_LIST" 2>/dev/null || true
        cfg_unlock
        printf '%s\n' "{\"ok\":true,\"pkg\":\"$(json_esc "$pkg")\",\"blocked\":false,\"count\":$_cnt}"
    fi
}

cmd_appctrl_op() {
    pkg="$1"; op="$2"; mode="$3"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { printf '%s\n' '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    case "$mode" in allow|ignore) ;; *) printf '%s\n' '{"ok":false,"err":"invalid_mode"}'; return 1 ;; esac
    if is_debloat_protected "$pkg"; then
        printf '%s\n' '{"ok":false,"err":"protected_pkg"}'
        return 1
    fi
    case "$op" in
        run_bg)
            _ok1=0
            cmd appops set --uid "$pkg" RUN_ANY_IN_BACKGROUND "$mode" >/dev/null 2>&1 && _ok1=1
            cmd appops set "$pkg" RUN_ANY_IN_BACKGROUND "$mode" >/dev/null 2>&1 && _ok1=1
            [ "$_ok1" = "1" ] || { echo '{"ok":false,"err":"appops_failed"}'; return 1; }
            cmd appops set --uid "$pkg" RUN_IN_BACKGROUND "$mode" >/dev/null 2>&1 || true
            cmd appops set "$pkg" RUN_IN_BACKGROUND "$mode" >/dev/null 2>&1 || true
            ;;
        clipboard)
            _ok1=0
            cmd appops set --uid "$pkg" READ_CLIPBOARD "$mode" >/dev/null 2>&1 && _ok1=1
            cmd appops set "$pkg" READ_CLIPBOARD "$mode" >/dev/null 2>&1 && _ok1=1
            [ "$_ok1" = "1" ] || { echo '{"ok":false,"err":"appops_failed"}'; return 1; }
            ;;
        location)
            _loc_mode="$mode"
            [ "$mode" = "allow" ] && _loc_mode="default"
            _ok1=0
            cmd appops set --uid "$pkg" COARSE_LOCATION "$_loc_mode" >/dev/null 2>&1 && _ok1=1
            cmd appops set "$pkg" COARSE_LOCATION "$_loc_mode" >/dev/null 2>&1 && _ok1=1
            [ "$_ok1" = "1" ] || { echo '{"ok":false,"err":"appops_failed"}'; return 1; }
            cmd appops set --uid "$pkg" FINE_LOCATION "$_loc_mode" >/dev/null 2>&1 || true
            cmd appops set "$pkg" FINE_LOCATION "$_loc_mode" >/dev/null 2>&1 || true
            ;;
        wakelock)
            _ok1=0
            cmd appops set --uid "$pkg" WAKE_LOCK "$mode" >/dev/null 2>&1 && _ok1=1
            cmd appops set "$pkg" WAKE_LOCK "$mode" >/dev/null 2>&1 && _ok1=1
            [ "$_ok1" = "1" ] || { echo '{"ok":false,"err":"appops_failed"}'; return 1; }
            ;;
        *)
            echo '{"ok":false,"err":"invalid_op"}'; return 1 ;;
    esac
    printf '%s\n' "{\"ok\":true,\"pkg\":\"$(json_esc "$pkg")\",\"op\":\"$op\",\"mode\":\"$mode\"}"
}

cmd_appctrl_debloat() {
    pkg="$1"; act="$2"
    printf '%s' "$pkg" | grep -qE '^[a-zA-Z0-9._]+$' || { printf '%s\n' '{"ok":false,"err":"invalid_pkg"}'; return 1; }
    if [ "$act" = "disable" ]; then
        if is_debloat_protected "$pkg"; then
            printf '%s\n' '{"ok":false,"err":"protected_pkg"}'
            return 1
        fi
        if pm disable-user --user 0 "$pkg" </dev/null >/dev/null 2>&1; then
            am force-stop "$pkg" </dev/null >/dev/null 2>&1 || true
            printf '%s\n' "{\"ok\":true,\"pkg\":\"$(json_esc "$pkg")\",\"action\":\"disable\"}"
        else
            printf '%s\n' '{"ok":false,"err":"disable_failed"}'; return 1
        fi
    elif [ "$act" = "enable" ]; then
        if pm enable --user 0 "$pkg" </dev/null >/dev/null 2>&1 || pm enable "$pkg" </dev/null >/dev/null 2>&1; then
            printf '%s\n' "{\"ok\":true,\"pkg\":\"$(json_esc "$pkg")\",\"action\":\"enable\"}"
        else
            printf '%s\n' '{"ok":false,"err":"enable_failed"}'; return 1
        fi
    else
        printf '%s\n' '{"ok":false,"err":"invalid_action"}'; return 1
    fi
}

GAME_NET_SNAP="$RT_DIR/game_net_snap.conf"

cmd_game_net_enter() {
    uid="$1"
    is_uint_range "$uid" 10000 999999999 || { printf '%s\n' '{"ok":false,"err":"invalid_uid"}'; return 1; }
    mkdir -p "$RT_DIR" 2>/dev/null

    for _ipt in /system/bin/iptables /system/bin/ip6tables; do
        [ -x "$_ipt" ] || continue
        "$_ipt" -w 2 -t mangle -N flow_game_net 2>/dev/null || true
        "$_ipt" -w 2 -t mangle -F flow_game_net 2>/dev/null || true
        "$_ipt" -w 2 -t mangle -C OUTPUT -j flow_game_net 2>/dev/null || \
            "$_ipt" -w 2 -t mangle -I OUTPUT 1 -j flow_game_net 2>/dev/null || true
        "$_ipt" -w 2 -t mangle -A flow_game_net -m owner --uid-owner "$uid" -j DSCP --set-dscp-class EF 2>/dev/null || \
            "$_ipt" -w 2 -t mangle -A flow_game_net -m owner --uid-owner "$uid" -j DSCP --set-dscp 46 2>/dev/null || true
    done

    if [ ! -f "$GAME_NET_SNAP" ]; then
        _tmp_snap="$GAME_NET_SNAP.tmp.$$"
        : > "$_tmp_snap" 2>/dev/null || { printf '%s\n' '{"ok":false,"err":"snap_write"}'; return 1; }
        chmod 0644 "$_tmp_snap" 2>/dev/null || true

        if command -v tc >/dev/null 2>&1; then
            for _ndev in wlan0 rmnet_ipa0; do
                [ -d "/sys/class/net/$_ndev" ] || continue
                tc qdisc show dev "$_ndev" 2>/dev/null | awk -v d="$_ndev" '
                    $1=="qdisc" && $2=="fq_codel" {
                        sc=""; q="1514"; t="5ms"; iv="100ms"
                        for (i=4; i<=NF; i++) {
                            if ($i=="parent" && $(i+1) ~ /^[1-9a-fA-F][0-9a-fA-F]*:[0-9a-fA-F]+$/) sc="parent " $(i+1)
                            else if ($i=="root" && sc=="") sc="root"
                            else if ($i=="quantum" && i+1<=NF) q=$(i+1)
                            else if ($i=="target" && i+1<=NF) t=$(i+1)
                            else if ($i=="interval" && i+1<=NF) iv=$(i+1)
                        }
                        if (sc!="") printf "TC|%s|%s|%s|%s|%s\n", d, sc, q, t, iv
                    }' >> "$_tmp_snap"
            done
        fi

        if [ "${CPU_CORE_COUNT:-8}" -ge 4 ] && [ -r /proc/interrupts ]; then
            for _irq in $(awk '/(^|[^a-zA-Z0-9_])ipa([^a-zA-Z0-9_]|$)|WLAN_CE/ {
                gsub(/:/, "", $1); if ($1 ~ /^[0-9]+$/) print $1
            }' /proc/interrupts 2>/dev/null); do
                if [ -r "/proc/irq/$_irq/smp_affinity" ] && [ -w "/proc/irq/$_irq/smp_affinity" ]; then
                    _orig="$(tr -d ' \t\r\n' < "/proc/irq/$_irq/smp_affinity" 2>/dev/null)"
                    [ -n "$_orig" ] && printf 'IRQ|%s|%s\n' "$_irq" "$_orig" >> "$_tmp_snap"
                fi
            done
        fi

        if cmd wifi force-low-latency-mode enabled </dev/null >/dev/null 2>&1; then
            printf 'WIFI_LL|1\n' >> "$_tmp_snap"
        fi

        mv -f "$_tmp_snap" "$GAME_NET_SNAP" 2>/dev/null || rm -f "$_tmp_snap"
    fi

    if [ -r "$GAME_NET_SNAP" ]; then
        while IFS='|' read -r kind a b c d e; do
            case "$kind" in
                TC)
                    [ -d "/sys/class/net/$a" ] || continue
                    if [ "$b" = "root" ]; then
                        tc qdisc replace dev "$a" root fq_codel quantum 300 target 3ms interval 50ms ecn >/dev/null 2>&1 || true
                    else
                        _par="${b#parent }"
                        tc qdisc replace dev "$a" parent "$_par" fq_codel quantum 300 target 3ms interval 50ms ecn >/dev/null 2>&1 || true
                    fi
                    ;;
                IRQ)
                    [ -w "/proc/irq/$a/smp_affinity" ] && printf '0f\n' > "/proc/irq/$a/smp_affinity" 2>/dev/null || true
                    ;;
            esac
        done < "$GAME_NET_SNAP"
    fi

    printf '%s\n' '{"ok":true}'
}

cmd_game_net_exit() {
    for _ipt in /system/bin/iptables /system/bin/ip6tables; do
        [ -x "$_ipt" ] || continue
        while "$_ipt" -w 2 -t mangle -D OUTPUT -j flow_game_net 2>/dev/null; do :; done
        "$_ipt" -w 2 -t mangle -F flow_game_net 2>/dev/null || true
        "$_ipt" -w 2 -t mangle -X flow_game_net 2>/dev/null || true
    done

    if [ -r "$GAME_NET_SNAP" ]; then
        _wifi_ll_restore=0
        while IFS='|' read -r kind a b c d e; do
            case "$kind" in
                TC)
                    [ -d "/sys/class/net/$a" ] || continue
                    if [ "$b" = "root" ]; then
                        tc qdisc replace dev "$a" root fq_codel quantum "$c" target "$d" interval "$e" ecn >/dev/null 2>&1 || \
                        tc qdisc replace dev "$a" root fq_codel quantum "$c" target "$d" interval "$e" >/dev/null 2>&1 || true
                    else
                        _par="${b#parent }"
                        tc qdisc replace dev "$a" parent "$_par" fq_codel quantum "$c" target "$d" interval "$e" ecn >/dev/null 2>&1 || \
                        tc qdisc replace dev "$a" parent "$_par" fq_codel quantum "$c" target "$d" interval "$e" >/dev/null 2>&1 || true
                    fi
                    ;;
                IRQ)
                    [ -w "/proc/irq/$a/smp_affinity" ] && printf '%s\n' "$b" > "/proc/irq/$a/smp_affinity" 2>/dev/null || true
                    ;;
                WIFI_LL)
                    _wifi_ll_restore=1
                    ;;
            esac
        done < "$GAME_NET_SNAP"
        if [ "$_wifi_ll_restore" = "1" ]; then
            cmd wifi force-low-latency-mode disabled </dev/null >/dev/null 2>&1 || true
        fi
        rm -f "$GAME_NET_SNAP"
    fi

    printf '%s\n' '{"ok":true}'
}

case "$1" in
    init|status)         cmd_status ;;
    battery_details)     cmd_battery_details ;;
    test_bypass)         cmd_test_bypass ;;
    charge_full_once)    cmd_charge_full_once "$2" ;;
    notify_bypass)       cmd_notify_bypass "$2" "$3" "$4" "$5" ;;
    notify_saver)        cmd_notify_saver "$2" "$3" "$4" "$5" ;;
    notify_temp_warn)    cmd_notify_temp_warn "$2" "$3" "$4" "$5" ;;
    notify_charge_alert) cmd_notify_charge_alert "$2" "$3" "$4" "$5" ;;
    sync_app_meta)       cmd_sync_app_meta "$2" ;;
    fetch_app_icon)      cmd_fetch_app_icon "$2" ;;
    export_config)       cmd_export_config "$2" ;;
    import_config)       cmd_import_config "$2" ;;
    export_error_log)    cmd_export_error_log ;;
    set_conf)            cmd_set_conf "$2" "$3" ;;
    set_kernel)          cmd_set_kernel "$2" "$3" ;;
    restore_flow_kernel) cmd_restore_flow_kernel ;;
    set_kcal)            cmd_set_kcal "$2" "$3" "$4" "$5" "$6" "$7" "$8" ;;
    game_state)          cmd_game_state ;;
    list_apps)           cmd_list_apps ;;
    game_toggle)         cmd_game_toggle "$2" "$3" ;;
    game_profile)        cmd_game_profile "$2" "$3" ;;
    game_downscale)      cmd_game_downscale "$2" "$3" ;;
    game_net_enter)      cmd_game_net_enter "$2" ;;
    game_net_exit)       cmd_game_net_exit ;;
    saver_apply)         cmd_saver_apply "$2" ;;
    saver_restore)       cmd_saver_restore ;;
    doze_enter)          cmd_doze_enter ;;
    doze_exit)           cmd_doze_exit ;;
    sleep_enter)         cmd_sleep_enter "$2" ;;
    sleep_exit)          cmd_sleep_exit ;;
    hibernate_state)     cmd_hibernate_state "$2" ;;
    hibernate_toggle)    cmd_hibernate_toggle "$2" "$3" ;;
    hibernate_now)       cmd_hibernate_now "$2" "$3" ;;
    freeze_toggle)       cmd_freeze_toggle "$2" "$3" ;;
    doze_whitelist)      cmd_doze_whitelist ;;
    doze_wl_toggle)      cmd_doze_wl_toggle "$2" "$3" ;;
    apply_overlays)      cmd_apply_overlays "$2" ;;
    sync_rom_tweaks)     sync_rom_tweaks_from_android; echo '{"ok":true}' ;;
    make_thumb)          cmd_make_thumb "$2" "$3" ;;
    make_apk_icon)       cmd_make_apk_icon "$2" "$3" ;;
    install_apk)         cmd_install_apk "$2" ;;
    export_apk)          cmd_export_apk "$2" ;;
    clear_app_cache)     cmd_clear_app_cache "$2" ;;
    auto_clean_run)      cmd_auto_clean_run ;;
    firewall_state)      cmd_firewall_state ;;
    firewall_toggle)     cmd_firewall_toggle "$2" "$3" "$4" ;;
    firewall_apply)      cmd_firewall_apply ;;
    adblock_state)       cmd_adblock_state ;;
    adblock_apply)       cmd_adblock_apply ;;
    adblock_update)      cmd_adblock_update ;;
    adblock_whitelist)   cmd_adblock_whitelist "$2" "$3" ;;
    appctrl_state)       cmd_appctrl_state ;;
    appctrl_detail)      cmd_appctrl_detail "$2" ;;
    appctrl_autostart)   cmd_appctrl_autostart "$2" "$3" ;;
    appctrl_op)          cmd_appctrl_op "$2" "$3" "$4" ;;
    appctrl_debloat)     cmd_appctrl_debloat "$2" "$3" ;;
    maintenance)         cmd_maintenance ;;
    apply_boot)          cmd_apply_boot ;;
    *)
        echo '{"ok":false,"err":"unknown_command"}'
        exit 1
        ;;
esac
