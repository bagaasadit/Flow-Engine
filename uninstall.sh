#!/system/bin/sh
# Cleanly revert all runtime states when Flow Engine is uninstalled

MODDIR="${0%/*}"
export PATH="/system/bin:/vendor/bin:/system/xbin:/data/adb/ksu/bin:/data/adb/ap/bin:/data/adb/magisk:${PATH}"

# BusyBox awk fallback for stripped vendor/recovery shells
if ! command -v awk >/dev/null 2>&1; then
    for _bb in /data/adb/ksu/bin/busybox /data/adb/ap/bin/busybox /data/adb/magisk/busybox; do
        if [ -x "$_bb" ]; then
            awk() { "$_bb" awk "$@"; }
            break
        fi
    done
fi

# Stop running daemon ONLY after confirming PID belongs to flow_engined (avoid killing reused early-boot PIDs)
PID_FILE="/data/adb/flow_engine/run/flow_engined.pid"
if [ -f "$PID_FILE" ]; then
    p="$(cat "$PID_FILE" 2>/dev/null | tr -d '\r\n')"
    case "$p" in
        ''|*[!0-9]*) p="" ;;
    esac
    if [ -n "$p" ] && kill -0 "$p" 2>/dev/null && tr '\0' ' ' < "/proc/$p/cmdline" 2>/dev/null | grep -q 'flow_engined'; then
        kill "$p" 2>/dev/null
        _w=0
        while [ "$_w" -lt 30 ] && kill -0 "$p" 2>/dev/null; do
            sleep 0.1 2>/dev/null || sleep 1
            _w=$((_w + 1))
        done
        kill -0 "$p" 2>/dev/null && kill -9 "$p" 2>/dev/null
    fi
    rm -f "$PID_FILE"
fi

# Snapshot lists needed by post-boot cleanup before deleting module/data directories
SNAP_DIR="/dev/.flow_uninst_tmp"
rm -rf "$SNAP_DIR" 2>/dev/null
mkdir -p "$SNAP_DIR" 2>/dev/null
[ -r /data/adb/flow_engine/autostart_blocked.list ] && cp -f /data/adb/flow_engine/autostart_blocked.list "$SNAP_DIR/autostart_blocked.list" 2>/dev/null
[ -r /data/adb/flow_engine/gamelist.txt ] && cp -f /data/adb/flow_engine/gamelist.txt "$SNAP_DIR/gamelist.txt" 2>/dev/null
[ -r /data/adb/flow_engine/run/sleep_snap.conf ] && cp -f /data/adb/flow_engine/run/sleep_snap.conf "$SNAP_DIR/sleep_snap.conf" 2>/dev/null
[ -r /data/adb/flow_engine/run/saver_snap.conf ] && cp -f /data/adb/flow_engine/run/saver_snap.conf "$SNAP_DIR/saver_snap.conf" 2>/dev/null
[ -r /data/adb/flow_engine/adblock/private_dns_snap.conf ] && cp -f /data/adb/flow_engine/adblock/private_dns_snap.conf "$SNAP_DIR/private_dns_snap.conf" 2>/dev/null
if [ -r "$MODDIR/bin/flow_notify.dex" ]; then
    rm -f /data/local/tmp/.flow_notify.dex 2>/dev/null || true
    cp -f "$MODDIR/bin/flow_notify.dex" /data/local/tmp/.flow_notify.dex 2>/dev/null || true
    chmod 0444 /data/local/tmp/.flow_notify.dex 2>/dev/null || true
fi

# Clean up Flow Firewall rules, Gaming Net mangle chain & System Adblock bind mount immediately
for _ipt in /system/bin/iptables /system/bin/ip6tables; do
    [ -x "$_ipt" ] || continue
    while "$_ipt" -w 2 -D OUTPUT -j flow_fw 2>/dev/null; do :; done
    while "$_ipt" -w 2 -D OUTPUT -j flow_fw_new 2>/dev/null; do :; done
    "$_ipt" -w 2 -F flow_fw 2>/dev/null || true
    "$_ipt" -w 2 -X flow_fw 2>/dev/null || true
    "$_ipt" -w 2 -F flow_fw_new 2>/dev/null || true
    "$_ipt" -w 2 -X flow_fw_new 2>/dev/null || true
    while "$_ipt" -w 2 -t mangle -D OUTPUT -j flow_game_net 2>/dev/null; do :; done
    "$_ipt" -w 2 -t mangle -F flow_game_net 2>/dev/null || true
    "$_ipt" -w 2 -t mangle -X flow_game_net 2>/dev/null || true
done
if [ -f /dev/.flow_engine_rt/thermal_paused ]; then
    _th_svc="$(cat /dev/.flow_engine_rt/thermal_paused 2>/dev/null | tr -d ' \t\r\n')"
    [ -n "$_th_svc" ] || _th_svc="thermal-engine"
    start "$_th_svc" >/dev/null 2>&1 || true
    rm -f /dev/.flow_engine_rt/thermal_paused
fi
if [ -f /dev/.flow_engine_rt/game_net_snap.conf ]; then
    _wifi_ll_restore=0
    while IFS='|' read -r _k _a _b _c _d _e; do
        case "$_k" in
            TC)
                [ -d "/sys/class/net/$_a" ] || continue
                if [ "$_b" = "root" ]; then
                    tc qdisc replace dev "$_a" root fq_codel quantum "$_c" target "$_d" interval "$_e" ecn >/dev/null 2>&1 || \
                    tc qdisc replace dev "$_a" root fq_codel quantum "$_c" target "$_d" interval "$_e" >/dev/null 2>&1 || true
                else
                    _par="${_b#parent }"
                    tc qdisc replace dev "$_a" parent "$_par" fq_codel quantum "$_c" target "$_d" interval "$_e" ecn >/dev/null 2>&1 || \
                    tc qdisc replace dev "$_a" parent "$_par" fq_codel quantum "$_c" target "$_d" interval "$_e" >/dev/null 2>&1 || true
                fi
                ;;
            IRQ)
                [ -w "/proc/irq/$_a/smp_affinity" ] && printf '%s\n' "$_b" > "/proc/irq/$_a/smp_affinity" 2>/dev/null || true
                ;;
            WIFI_LL)
                _wifi_ll_restore=1
                ;;
        esac
    done < /dev/.flow_engine_rt/game_net_snap.conf
    if [ "$_wifi_ll_restore" = "1" ]; then
        cmd wifi force-low-latency-mode disabled </dev/null >/dev/null 2>&1 || true
    fi
    rm -f /dev/.flow_engine_rt/game_net_snap.conf
fi
for _f2gc in /sys/fs/f2fs/*/gc_urgent; do
    [ -w "$_f2gc" ] || continue
    _gcv="$(cat "$_f2gc" 2>/dev/null | tr -d ' \t\r\n')"
    [ "$_gcv" = "0" ] || printf '0\n' > "$_f2gc" 2>/dev/null || true
done
_um_m="/proc/1/mounts"
[ -r "$_um_m" ] || _um_m="/proc/mounts"
_um_i=0
while grep -q ' /system/etc/hosts ' "$_um_m" 2>/dev/null && [ "$_um_i" -lt 6 ]; do
    (nsenter -t 1 -m -- umount -l /system/etc/hosts 2>/dev/null || umount -l /system/etc/hosts 2>/dev/null) || break
    _um_i=$((_um_i + 1))
done
if [ -f /dev/.flow_engine_rt/adblock_kumount.managed ] || [ -f /data/adb/flow_engine/adblock/umount_managed ]; then
    command -v ksud >/dev/null 2>&1 && ksud kernel umount del /system/etc/hosts >/dev/null 2>&1 || true
    rm -f /dev/.flow_engine_rt/adblock_kumount.managed 2>/dev/null || true
fi
if [ -f /data/adb/flow_engine/adblock/umount_managed ]; then
    command -v ksud >/dev/null 2>&1 && ksud umount-config del /system/etc/hosts >/dev/null 2>&1 || true
    rm -f /data/adb/flow_engine/adblock/umount_managed 2>/dev/null || true
fi
if [ -f /data/misc/net/hosts_cache ]; then
    if [ -f /dev/.flow_engine_rt/adblock_susfs.registered ]; then
        # Live uninstall with active SUSFS open_redirect: restore stock hosts in-place so netd never sees ENOENT
        printf '127.0.0.1       localhost\n::1             ip6-localhost\n' > /data/misc/net/hosts_cache 2>/dev/null || true
        chmod 644 /data/misc/net/hosts_cache 2>/dev/null || true
        chcon u:object_r:net_data_file:s0 /data/misc/net/hosts_cache 2>/dev/null || true
    else
        # Post-fs-data / reboot uninstall: no open_redirect active, delete completely for zero disk trace
        rm -f /data/misc/net/hosts_cache 2>/dev/null || true
    fi
fi

# Restore stock charging state without hardcoding device current or charger node
[ -r /dev/.flow_engine_hw_caps.env ] && . /dev/.flow_engine_hw_caps.env 2>/dev/null || true

if [ -n "$CHG_SW_PATH" ] && [ -w "$CHG_SW_PATH" ]; then
    echo "${CHG_SW_EN:-1}" > "$CHG_SW_PATH" 2>/dev/null
else
    for _sw in \
        "/sys/class/power_supply/battery/charging_enabled:1" \
        "/sys/class/power_supply/battery/charge_enabled:1" \
        "/sys/class/power_supply/battery/input_suspend:0" \
        "/sys/class/power_supply/battery/charge_disable:0" \
        "/sys/class/power_supply/battery/batt_slate_mode:0" \
        "/sys/class/power_supply/battery/store_mode:0" \
        "/sys/class/power_supply/mtk-master-charger/charging_enabled:1" \
        "/sys/class/power_supply/google,charger/charge_disable:0" \
        "/sys/class/oplus_chg/battery/mmi_charging_enable:1" \
        "/sys/class/qcom-battery/input_suspend:0"
    do
        _p="${_sw%:*}"; _v="${_sw##*:}"
        [ -w "$_p" ] && echo "$_v" > "$_p" 2>/dev/null
    done
fi

if [ -e /sys/class/qcom-battery/restrict_chg ]; then
    case "$(stat -c '%a' /sys/class/qcom-battery/restrict_chg 2>/dev/null)" in
        *[2367]*) [ -w /sys/class/qcom-battery/restrict_chg ] && echo 0 > /sys/class/qcom-battery/restrict_chg 2>/dev/null ;;
    esac
fi

STOCK_CHG_CUR="/dev/.flow_engine_stock_chg_ua"
if [ -r "$STOCK_CHG_CUR" ]; then
    _stock_ua="$(cat "$STOCK_CHG_CUR" 2>/dev/null | tr -d '\r\n')"
    case "$_stock_ua" in
        ''|*[!0-9]*) _stock_ua=0 ;;
    esac
    if [ "${_stock_ua:-0}" -ge 500000 ] 2>/dev/null; then
        if [ "${CUR_LIMIT_MODE:-}" != "qcom_restrict" ] && [ -n "$CUR_MAX_PATH" ]; then
            case "$(stat -c '%a' "$CUR_MAX_PATH" 2>/dev/null)" in
                *[2367]*) [ -w "$CUR_MAX_PATH" ] && echo "$_stock_ua" > "$CUR_MAX_PATH" 2>/dev/null ;;
            esac
        elif [ "${CUR_LIMIT_MODE:-}" != "qcom_restrict" ]; then
            for _cp in /sys/class/power_supply/battery/constant_charge_current_max /sys/class/power_supply/main/constant_charge_current_max; do
                case "$(stat -c '%a' "$_cp" 2>/dev/null)" in
                    *[2367]*) [ -w "$_cp" ] && echo "$_stock_ua" > "$_cp" 2>/dev/null && break ;;
                esac
            done
        fi
    fi
fi
rm -rf "$STOCK_CHG_CUR" /dev/.flow_engine_hw_caps.env /dev/.flow_engine_stock_tuning.conf /dev/.flow_engine_rt

# Reset any lingering cgroup v2 memory.low UI shield protections
for _cg_f in \
    /sys/fs/cgroup/apps/memory.low \
    /sys/fs/cgroup/system/memory.low \
    /sys/fs/cgroup/apps/uid_*/memory.low \
    /sys/fs/cgroup/apps/uid_*/pid_*/memory.low \
    /sys/fs/cgroup/system/uid_*/memory.low \
    /sys/fs/cgroup/system/uid_*/pid_*/memory.low
do
    [ -w "$_cg_f" ] || continue
    _cg_v="$(cat "$_cg_f" 2>/dev/null)"
    [ "$_cg_v" != "0" ] && echo 0 > "$_cg_f" 2>/dev/null
done

if command -v resetprop >/dev/null 2>&1; then
    resetprop -p --delete persist.sys.sf.disable_blurs >/dev/null 2>&1 || true
    [ "$(getprop persist.sys.sf.disable_blurs 2>/dev/null | tr -d '\r\n ')" = "1" ] && \
        resetprop -n persist.sys.sf.disable_blurs 0 >/dev/null 2>&1 || true
    if [ "$(getprop persist.traced.enable 2>/dev/null | tr -d '\r\n ')" = "0" ]; then
        resetprop -p --delete persist.traced.enable >/dev/null 2>&1 || true
        [ "$(getprop persist.traced.enable 2>/dev/null | tr -d '\r\n ')" != "1" ] && \
            resetprop -n persist.traced.enable 1 >/dev/null 2>&1 || true
    fi
else
    [ "$(getprop persist.sys.sf.disable_blurs 2>/dev/null | tr -d '\r\n ')" = "1" ] && setprop persist.sys.sf.disable_blurs 0 >/dev/null 2>&1 || true
    [ "$(getprop persist.traced.enable 2>/dev/null | tr -d '\r\n ')" = "0" ] && setprop persist.traced.enable 1 >/dev/null 2>&1 || true
fi

# Restore factory KCAL display calibration
if [ -d /sys/devices/platform/kcal_ctrl.0 ]; then
    echo "256 256 256" > /sys/devices/platform/kcal_ctrl.0/kcal 2>/dev/null
    echo 255 > /sys/devices/platform/kcal_ctrl.0/kcal_sat 2>/dev/null
    echo 255 > /sys/devices/platform/kcal_ctrl.0/kcal_cont 2>/dev/null
    echo 255 > /sys/devices/platform/kcal_ctrl.0/kcal_val 2>/dev/null
fi

# uninstall.sh normally executes during post-fs-data before system_server/pm/settings exist.
# Detach post-boot cleanup so framework reverts, receiver re-enables, and APK uninstall reliably execute.
(
    trap '' HUP
    _bw=0
    _pm_ok=0
    while [ "$_bw" -lt 300 ]; do
        if [ "$(getprop sys.boot_completed 2>/dev/null)" = "1" ] && pm path android >/dev/null 2>&1; then
            _pm_ok=1
            break
        fi
        sleep 1
        _bw=$((_bw + 1))
    done

    if [ -r /data/local/tmp/.flow_notify.dex ]; then
        _app="/system/bin/app_process64"
        [ -x "$_app" ] || _app="/system/bin/app_process"
        if [ -x "$_app" ]; then
            su 2000 -c "CLASSPATH='/data/local/tmp/.flow_notify.dex' $_app /system/bin FlowNotify clear" >/dev/null 2>&1 || true
            su 2000 -c "CLASSPATH='/data/local/tmp/.flow_notify.dex' $_app /system/bin FlowNotify clear_saver" >/dev/null 2>&1 || true
            su 2000 -c "CLASSPATH='/data/local/tmp/.flow_notify.dex' $_app /system/bin FlowNotify clear_warn" >/dev/null 2>&1 || true
            su 2000 -c "CLASSPATH='/data/local/tmp/.flow_notify.dex' $_app /system/bin FlowNotify clear_charge_alerts" >/dev/null 2>&1 || true
            CLASSPATH="/data/local/tmp/.flow_notify.dex" "$_app" /system/bin FlowOverlay cleanup >/dev/null 2>&1 || true
        fi
    fi
    rm -f /data/local/tmp/.flow_notify.dex

    for _upkg in com.flow.app com.flow.monitor.ui; do
        pm uninstall --user 0 "$_upkg" >/dev/null 2>&1 || true
        pm uninstall "$_upkg" >/dev/null 2>&1 || true
        _u_seen=" "
        for _udir in /data/user/* /data/user_de/*; do
            [ -d "$_udir" ] || continue
            _uid="${_udir##*/}"
            case "$_uid" in 0|''|*[!0-9]*) continue ;; esac
            case "$_u_seen" in *" $_uid "*) continue ;; esac
            _u_seen="${_u_seen}${_uid} "
            if [ -d "/data/user/$_uid/$_upkg" ] || [ -d "/data/user_de/$_uid/$_upkg" ]; then
                pm uninstall --user "$_uid" "$_upkg" >/dev/null 2>&1 || true
            fi
        done
    done

    for _ov in \
        android:aosp_scroll_long_glide \
        android:aosp_scroll_smooth \
        android:aosp_scroll_silky \
        android:aosp_scroll_snappy \
        android:aosp_touch_responsive \
        com.flow.engine.overlay.scroll.long_glide \
        com.flow.engine.overlay.scroll.smooth \
        com.flow.engine.overlay.scroll.silky \
        com.flow.engine.overlay.scroll.snappy \
        com.flow.engine.overlay.touch.responsive
    do
        cmd overlay disable "$_ov" >/dev/null 2>&1 || true
    done

    if [ -r "$SNAP_DIR/autostart_blocked.list" ]; then
        awk -F'|' 'NF>=2 && $2!="" {print $2}' "$SNAP_DIR/autostart_blocked.list" 2>/dev/null | while IFS= read -r _comp; do
            case "$_comp" in
                *[!a-zA-Z0-9._/$]*) continue ;;
                */*) pm enable "$_comp" </dev/null >/dev/null 2>&1 || true ;;
            esac
        done
    fi

    if [ -r "$SNAP_DIR/gamelist.txt" ]; then
        awk 'NF>=1 && !/^#/ {print $1}' "$SNAP_DIR/gamelist.txt" 2>/dev/null | while IFS= read -r _gpkg; do
            _gpkg="${_gpkg%%:*}"
            case "$_gpkg" in
                *[!a-zA-Z0-9._]*) continue ;;
                *.*) cmd game reset "$_gpkg" </dev/null >/dev/null 2>&1 || true ;;
            esac
        done
    fi

    settings delete global cached_apps_freezer >/dev/null 2>&1 || true
    device_config delete activity_manager bg_current_drain_auto_restrict_abusive_apps_enabled >/dev/null 2>&1 || true

    cmd deviceidle unforce >/dev/null 2>&1 || true
    cmd power set-adaptive-power-saver-enabled false >/dev/null 2>&1 || true
    for _ak in advertise_is_enabled disable_vibration disable_animation defer_full_backup defer_keyvalue_backup enable_firewall enable_datasaver disable_launch_boost enable_brightness_adjustment adjust_brightness_factor location_mode force_all_apps_standby force_background_check disable_optional_sensors disable_aod soundtrigger_mode enable_quick_doze enable_night_mode; do
        device_config clear_override battery_saver "${_ak}_adaptive" >/dev/null 2>&1 || true
        device_config delete battery_saver "${_ak}_adaptive" >/dev/null 2>&1 || true
    done

    if [ -r "$SNAP_DIR/sleep_snap.conf" ]; then
        _sdw="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="did_wifi"){print substr($0,i+1); exit}}' "$SNAP_DIR/sleep_snap.conf" 2>/dev/null)"
        _sow="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_wifi"){print substr($0,i+1); exit}}' "$SNAP_DIR/sleep_snap.conf" 2>/dev/null)"
        _sdb="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="did_bt"){print substr($0,i+1); exit}}' "$SNAP_DIR/sleep_snap.conf" 2>/dev/null)"
        _sob="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_bt"){print substr($0,i+1); exit}}' "$SNAP_DIR/sleep_snap.conf" 2>/dev/null)"
        if [ "$_sdw" = "1" ] && [ "$_sow" = "1" ]; then
            cmd wifi set-wifi-enabled enabled >/dev/null 2>&1 || svc wifi enable >/dev/null 2>&1 || true
        fi
        if [ "$_sdb" = "1" ] && [ "$_sob" = "1" ]; then
            cmd bluetooth_manager enable >/dev/null 2>&1 || svc bluetooth enable >/dev/null 2>&1 || true
        fi
    fi

    if [ -r "$SNAP_DIR/saver_snap.conf" ]; then
        _sws="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_wifi_scan"){print substr($0,i+1); exit}}' "$SNAP_DIR/saver_snap.conf" 2>/dev/null)"
        _sbs="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_ble_scan"){print substr($0,i+1); exit}}' "$SNAP_DIR/saver_snap.conf" 2>/dev/null)"
        _smd="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_mobile_data"){print substr($0,i+1); exit}}' "$SNAP_DIR/saver_snap.conf" 2>/dev/null)"
        _slp="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_low_power"){print substr($0,i+1); exit}}' "$SNAP_DIR/saver_snap.conf" 2>/dev/null)"
        _sdlp="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="did_low_power"){print substr($0,i+1); exit}}' "$SNAP_DIR/saver_snap.conf" 2>/dev/null)"
        _sdbc="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="did_bs_const"){print substr($0,i+1); exit}}' "$SNAP_DIR/saver_snap.conf" 2>/dev/null)"
        _sbc="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_bs_const"){print substr($0,i+1); exit}}' "$SNAP_DIR/saver_snap.conf" 2>/dev/null)"
        if [ "$_sdbc" = "1" ]; then
            if [ "$_sbc" = "__NULL__" ] || [ -z "$_sbc" ]; then
                settings delete global battery_saver_constants >/dev/null 2>&1 || true
            else
                settings put global battery_saver_constants "$_sbc" >/dev/null 2>&1 || true
            fi
        fi
        if [ "$_sdlp" = "1" ]; then
            if [ "${_slp:-0}" = "1" ]; then
                cmd power set-mode 1 >/dev/null 2>&1 || settings put global low_power 1 >/dev/null 2>&1 || true
            else
                cmd power set-mode 0 >/dev/null 2>&1 || settings put global low_power 0 >/dev/null 2>&1 || true
            fi
        fi
        [ -n "$_sws" ] && settings put global wifi_scan_always_enabled "$_sws" >/dev/null 2>&1 || true
        [ -n "$_sbs" ] && settings put global ble_scan_always_enabled "$_sbs" >/dev/null 2>&1 || true
        [ -n "$_smd" ] && settings put global mobile_data_always_on "$_smd" >/dev/null 2>&1 || true
    else
        cmd power set-mode 0 >/dev/null 2>&1 || true
        settings put global low_power 0 >/dev/null 2>&1 || true
        settings put global wifi_scan_always_enabled 1 >/dev/null 2>&1 || true
        settings put global ble_scan_always_enabled 1 >/dev/null 2>&1 || true
    fi

    if [ -r "$SNAP_DIR/private_dns_snap.conf" ]; then
        _pdm="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_mode"){print substr($0,i+1); exit}}' "$SNAP_DIR/private_dns_snap.conf" 2>/dev/null | tr -d '\r\n')"
        _pds="$(awk '{i=index($0,"="); if(i>0 && substr($0,1,i-1)=="orig_spec"){print substr($0,i+1); exit}}' "$SNAP_DIR/private_dns_snap.conf" 2>/dev/null | tr -d '\r\n')"
        if [ "$_pdm" = "__NULL__" ] || [ -z "$_pdm" ]; then
            settings delete global private_dns_mode >/dev/null 2>&1 || true
        else
            settings put global private_dns_mode "$_pdm" >/dev/null 2>&1 || true
        fi
        if [ "$_pds" = "__NULL__" ] || [ -z "$_pds" ]; then
            settings delete global private_dns_specifier >/dev/null 2>&1 || true
        else
            settings put global private_dns_specifier "$_pds" >/dev/null 2>&1 || true
        fi
    fi

    rm -rf /data/adb/flow_engine
    [ "$_pm_ok" = "1" ] && rm -rf "$SNAP_DIR"
) </dev/null >/dev/null 2>&1 &
