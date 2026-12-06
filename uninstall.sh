#!/system/bin/sh
# Cleanly revert all runtime states when Flow Engine is uninstalled

MODDIR="${0%/*}"
export PATH="/system/bin:/vendor/bin:/system/xbin:/data/adb/ksu/bin:/data/adb/ap/bin:/data/adb/magisk:${PATH}"

PID_FILE="/data/adb/flow_engine/run/flow_engined.pid"
if [ -f "$PID_FILE" ]; then
    p="$(cat "$PID_FILE" 2>/dev/null | tr -d '\r\n')"
    if [ -n "$p" ] && kill -0 "$p" 2>/dev/null; then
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

# Clear persistent Bypass & thermal notifications cleanly via FlowNotify (zero raw binder IDs)
CTL_SH="$MODDIR/bin/flow_ctl.sh"
[ -x "$CTL_SH" ] || CTL_SH="/data/adb/modules/flow_engine/bin/flow_ctl.sh"
if [ -x "$CTL_SH" ]; then
    "$CTL_SH" notify_bypass clear >/dev/null 2>&1
    "$CTL_SH" notify_saver clear >/dev/null 2>&1
    "$CTL_SH" notify_temp_warn clear >/dev/null 2>&1
    "$CTL_SH" notify_charge_alert clear_all >/dev/null 2>&1
elif [ -r /data/local/tmp/.flow_notify.dex ]; then
    _app="/system/bin/app_process64"
    [ -x "$_app" ] || _app="/system/bin/app_process"
    su 2000 -c "CLASSPATH='/data/local/tmp/.flow_notify.dex' $_app /system/bin FlowNotify clear" >/dev/null 2>&1
    su 2000 -c "CLASSPATH='/data/local/tmp/.flow_notify.dex' $_app /system/bin FlowNotify clear_saver" >/dev/null 2>&1
    su 2000 -c "CLASSPATH='/data/local/tmp/.flow_notify.dex' $_app /system/bin FlowNotify clear_warn" >/dev/null 2>&1
    su 2000 -c "CLASSPATH='/data/local/tmp/.flow_notify.dex' $_app /system/bin FlowNotify clear_charge_alert" >/dev/null 2>&1
fi
rm -f /data/local/tmp/.flow_notify.dex
pm uninstall com.flow.monitor.ui >/dev/null 2>&1 || true

# Clean up Flow Firewall rules & System Adblock bind mount
for _ipt in /system/bin/iptables /system/bin/ip6tables; do
    [ -x "$_ipt" ] || continue
    while "$_ipt" -w 2 -D OUTPUT -j flow_fw 2>/dev/null; do :; done
    "$_ipt" -w 2 -F flow_fw 2>/dev/null || true
    "$_ipt" -w 2 -X flow_fw 2>/dev/null || true
done
if grep -q ' /system/etc/hosts ' /proc/mounts 2>/dev/null; then
    umount -l /system/etc/hosts 2>/dev/null || true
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

STOCK_CHG_CUR="/dev/.flow_engine_stock_chg_ua"
if [ -r "$STOCK_CHG_CUR" ]; then
    _stock_ua="$(cat "$STOCK_CHG_CUR" 2>/dev/null | tr -d '\r\n')"
    case "$_stock_ua" in
        ''|*[!0-9]*) _stock_ua=0 ;;
    esac
    if [ "${_stock_ua:-0}" -ge 500000 ] 2>/dev/null; then
        if [ -n "$CUR_MAX_PATH" ] && [ -w "$CUR_MAX_PATH" ]; then
            echo "$_stock_ua" > "$CUR_MAX_PATH" 2>/dev/null
        else
            for _cp in /sys/class/power_supply/battery/constant_charge_current_max /sys/class/power_supply/main/constant_charge_current_max; do
                [ -w "$_cp" ] && echo "$_stock_ua" > "$_cp" 2>/dev/null && break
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

# Disable Flow Engine RRO overlays
cmd overlay disable com.flow.engine.overlay.scroll.long_glide >/dev/null 2>&1
cmd overlay disable com.flow.engine.overlay.scroll.smooth >/dev/null 2>&1
cmd overlay disable com.flow.engine.overlay.scroll.silky >/dev/null 2>&1
cmd overlay disable com.flow.engine.overlay.scroll.snappy >/dev/null 2>&1
cmd overlay disable com.flow.engine.overlay.touch.responsive >/dev/null 2>&1

# Restore stock ROM & persistent settings
settings put global mobile_data_always_on 1 >/dev/null 2>&1
settings put global window_animation_scale 1.0 >/dev/null 2>&1
settings put global transition_animation_scale 1.0 >/dev/null 2>&1
settings put global animator_duration_scale 1.0 >/dev/null 2>&1
settings delete global disable_window_blurs >/dev/null 2>&1
settings delete global cached_apps_freezer >/dev/null 2>&1
device_config delete activity_manager bg_current_drain_auto_restrict_abusive_apps_enabled >/dev/null 2>&1

if command -v resetprop >/dev/null 2>&1; then
    resetprop --delete persist.sys.sf.disable_blurs >/dev/null 2>&1 || resetprop persist.sys.sf.disable_blurs 0 >/dev/null 2>&1
    resetprop --delete persist.traced.enable >/dev/null 2>&1 || resetprop persist.traced.enable 1 >/dev/null 2>&1
else
    setprop persist.sys.sf.disable_blurs 0 >/dev/null 2>&1
    setprop persist.traced.enable 1 >/dev/null 2>&1
fi

# Restore factory KCAL display calibration
if [ -d /sys/devices/platform/kcal_ctrl.0 ]; then
    echo "256 256 256" > /sys/devices/platform/kcal_ctrl.0/kcal 2>/dev/null
    echo 255 > /sys/devices/platform/kcal_ctrl.0/kcal_sat 2>/dev/null
    echo 255 > /sys/devices/platform/kcal_ctrl.0/kcal_cont 2>/dev/null
    echo 255 > /sys/devices/platform/kcal_ctrl.0/kcal_val 2>/dev/null
fi

cmd deviceidle unforce >/dev/null 2>&1
if [ -f /data/adb/flow_engine/run/sleep_snap.conf ]; then
    if [ -x "$CTL_SH" ]; then
        "$CTL_SH" sleep_exit >/dev/null 2>&1
    else
        _sdw="$(awk -F= '$1=="did_wifi"{print $2}' /data/adb/flow_engine/run/sleep_snap.conf 2>/dev/null)"
        _sow="$(awk -F= '$1=="orig_wifi"{print $2}' /data/adb/flow_engine/run/sleep_snap.conf 2>/dev/null)"
        _sdb="$(awk -F= '$1=="did_bt"{print $2}' /data/adb/flow_engine/run/sleep_snap.conf 2>/dev/null)"
        _sob="$(awk -F= '$1=="orig_bt"{print $2}' /data/adb/flow_engine/run/sleep_snap.conf 2>/dev/null)"
        if [ "$_sdw" = "1" ] && [ "$_sow" = "1" ]; then
            cmd wifi set-wifi-enabled enabled >/dev/null 2>&1 || svc wifi enable >/dev/null 2>&1
        fi
        if [ "$_sdb" = "1" ] && [ "$_sob" = "1" ]; then
            cmd bluetooth_manager enable >/dev/null 2>&1 || svc bluetooth enable >/dev/null 2>&1
        fi
    fi
fi
settings put global low_power 0 >/dev/null 2>&1
settings put global wifi_scan_always_enabled 1 >/dev/null 2>&1
settings put global ble_scan_always_enabled 1 >/dev/null 2>&1

rm -rf /data/adb/flow_engine/run
