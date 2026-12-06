#!/system/bin/sh
MODDIR=${0%/*}
export PATH="/system/bin:/vendor/bin:/system/xbin:/data/adb/ksu/bin:/data/adb/ap/bin:/data/adb/magisk:${PATH}"

while [ "$(getprop sys.boot_completed)" != "1" ]; do
    sleep 2
done

# Let Android settings/overlay/device_config services settle briefly
sleep 3

# Reload PowerHAL ONLY if Flow Engine's miatoll powerhint.json overlay is active and AIDL PowerHAL is present
PH_MOD="$MODDIR/vendor/etc/powerhint.json"
[ -f "$PH_MOD" ] || PH_MOD="$MODDIR/system/vendor/etc/powerhint.json"
if [ -f "$PH_MOD" ] && [ -f /vendor/etc/powerhint.json ] && [ -n "$(getprop init.svc.vendor.power-hal-aidl 2>/dev/null)" ]; then
    chcon u:object_r:vendor_configs_file:s0 "$PH_MOD" >/dev/null 2>&1 || true
    stop vendor.power-hal-aidl >/dev/null 2>&1
    sleep 1
    start vendor.power-hal-aidl >/dev/null 2>&1
fi

if [ "$(getprop persist.traced.enable 2>/dev/null)" = "0" ]; then
    stop traced >/dev/null 2>&1 || true
    stop traced_probes >/dev/null 2>&1 || true
fi

# Wait briefly for PackageManager / Settings binder readiness before probing caps and applying boot config
_pw=0
while [ "$_pw" -lt 30 ] && ! pm path android >/dev/null 2>&1; do
    sleep 1
    _pw=$((_pw + 1))
done

if [ -x "$MODDIR/bin/flow_engined" ]; then
    "$MODDIR/bin/flow_engined" --init-caps >/dev/null 2>&1 || true
fi

"$MODDIR/bin/flow_ctl.sh" apply_boot >/dev/null 2>&1

if [ -x "$MODDIR/bin/flow_engined" ]; then
    "$MODDIR/bin/flow_engined" --daemon >/dev/null 2>&1 &
fi

# Install or upgrade Companion App without /system overlay (zero Play Integrity / Zygisk footprint)
APK_SRC="$MODDIR/app/FlowEngine.apk"
if [ -f "$APK_SRC" ]; then
    (
        COMP_PKG="com.flow.monitor.ui"
        TARGET_VC="$(sed -n 's/^versionCode=//p' "$MODDIR/module.prop" 2>/dev/null | head -n 1 | tr -dc '0-9')"
        [ -n "$TARGET_VC" ] || TARGET_VC=251
        _w=0
        while [ "$_w" -lt 150 ]; do
            if [ -d /data/user/0/android ] && pm path android >/dev/null 2>&1; then
                break
            fi
            sleep 2
            _w=$((_w + 1))
        done
        CUR_VC="$(dumpsys package "$COMP_PKG" 2>/dev/null | sed -nE 's/.*versionCode=([0-9]+).*/\1/p' | head -n 1)"
        case "$CUR_VC" in ''|*[!0-9]*) CUR_VC=0 ;; esac
        if [ ! -d "/data/user/0/$COMP_PKG" ] || [ "$CUR_VC" -lt "$TARGET_VC" ] 2>/dev/null; then
            _sz="$(stat -c %s "$APK_SRC" 2>/dev/null || wc -c < "$APK_SRC" 2>/dev/null | tr -d ' \r\n')"
            if ! [ "${_sz:-0}" -gt 0 ] 2>/dev/null || ! pm install -r -S "$_sz" < "$APK_SRC" >/dev/null 2>&1; then
                TMP_APK="/data/local/tmp/.flow_companion.apk"
                rm -f "$TMP_APK"
                if cp -f "$APK_SRC" "$TMP_APK" 2>/dev/null; then
                    chmod 0644 "$TMP_APK"
                    pm install -r "$TMP_APK" >/dev/null 2>&1 || true
                    rm -f "$TMP_APK"
                fi
            fi
        fi
        if pm path "$COMP_PKG" >/dev/null 2>&1; then
            pm grant "$COMP_PKG" android.permission.POST_NOTIFICATIONS >/dev/null 2>&1 || true
            cmd appops set "$COMP_PKG" POST_NOTIFICATION allow >/dev/null 2>&1 || true
        fi
        DPID="$(cat /data/adb/flow_engine/run/flow_engined.pid 2>/dev/null | tr -dc '0-9')"
        if [ -n "$DPID" ] && [ -r "/proc/$DPID/cmdline" ] && tr '\0' ' ' < "/proc/$DPID/cmdline" 2>/dev/null | grep -q "flow_engined"; then
            kill -HUP "$DPID" 2>/dev/null || true
        fi
    ) >/dev/null 2>&1 &
fi
