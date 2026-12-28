#!/system/bin/sh
MODDIR=${0%/*}
export PATH="/system/bin:/vendor/bin:/system/xbin:/data/adb/ksu/bin:/data/adb/ap/bin:/data/adb/magisk:${PATH}"

while [ "$(getprop sys.boot_completed)" != "1" ]; do
    sleep 2
done

# Let Android settings/overlay/device_config services settle briefly
sleep 3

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
APK_SRC="$MODDIR/app/Flow.apk"
if [ -f "$APK_SRC" ]; then
    (
        COMP_PKG="com.flow.app"
        LEGACY_COMP_PKG="com.flow.monitor.ui"
        TARGET_VC="$(sed -n 's/^versionCode=//p' "$MODDIR/module.prop" 2>/dev/null | head -n 1 | tr -dc '0-9')"
        [ -n "$TARGET_VC" ] || TARGET_VC=259
        _w=0
        while [ "$_w" -lt 150 ]; do
            if [ -d /data/user/0/android ] && pm path android >/dev/null 2>&1; then
                break
            fi
            sleep 2
            _w=$((_w + 1))
        done
        _need_install=0
        _apk_installed=0
        _inst_apk="$(pm path --user 0 "$COMP_PKG" 2>/dev/null | sed -n 's/^package://p' | head -n 1)"
        [ -n "$_inst_apk" ] || _inst_apk="$(pm path "$COMP_PKG" 2>/dev/null | sed -n 's/^package://p' | head -n 1)"
        if [ ! -d "/data/user/0/$COMP_PKG" ] || [ -z "$_inst_apk" ] || [ ! -r "$_inst_apk" ]; then
            _need_install=1
        else
            _apk_same=0
            if command -v cmp >/dev/null 2>&1; then
                cmp -s "$APK_SRC" "$_inst_apk" 2>/dev/null && _apk_same=1
            else
                _src_sz="$(stat -c %s "$APK_SRC" 2>/dev/null || wc -c < "$APK_SRC" 2>/dev/null | tr -d ' \r\n')"
                _dst_sz="$(stat -c %s "$_inst_apk" 2>/dev/null || wc -c < "$_inst_apk" 2>/dev/null | tr -d ' \r\n')"
                [ -n "$_src_sz" ] && [ "$_src_sz" = "$_dst_sz" ] && _apk_same=1
            fi
            if [ "$_apk_same" != "1" ]; then
                CUR_VC="$(dumpsys package "$COMP_PKG" 2>/dev/null | sed -nE 's/.*versionCode=([0-9]+).*/\1/p' | head -n 1)"
                case "$CUR_VC" in ''|*[!0-9]*) CUR_VC=0 ;; esac
                [ "$CUR_VC" -le "$TARGET_VC" ] 2>/dev/null && _need_install=1
            fi
        fi
        if [ "$_need_install" = "1" ]; then
            _sz="$(stat -c %s "$APK_SRC" 2>/dev/null || wc -c < "$APK_SRC" 2>/dev/null | tr -d ' \r\n')"
            if [ "${_sz:-0}" -gt 0 ] 2>/dev/null && pm install --user 0 -r -S "$_sz" < "$APK_SRC" >/dev/null 2>&1; then
                _apk_installed=1
            else
                TMP_APK="/data/local/tmp/.flow_companion.apk"
                rm -f "$TMP_APK"
                if cp -f "$APK_SRC" "$TMP_APK" 2>/dev/null; then
                    chmod 0644 "$TMP_APK"
                    pm install --user 0 -r "$TMP_APK" >/dev/null 2>&1 && _apk_installed=1 || true
                    rm -f "$TMP_APK"
                fi
            fi
        fi
        # Safe upgrade cleanup: remove legacy com.flow.monitor.ui on user 0 + all profiles
        # and remove stale com.flow.app copies auto-cloned onto non-zero Clone/Dual/Work profiles
        if [ -d "/data/user/0/$LEGACY_COMP_PKG" ] || [ -d "/data/user_de/0/$LEGACY_COMP_PKG" ] || pm path --user 0 "$LEGACY_COMP_PKG" >/dev/null 2>&1 || pm path "$LEGACY_COMP_PKG" >/dev/null 2>&1; then
            pm uninstall --user 0 "$LEGACY_COMP_PKG" >/dev/null 2>&1 || pm uninstall "$LEGACY_COMP_PKG" >/dev/null 2>&1 || true
        fi
        _seen_uids=" "
        for _udir in /data/user/* /data/user_de/*; do
            [ -d "$_udir" ] || continue
            _uid="${_udir##*/}"
            case "$_uid" in
                0|''|*[!0-9]*) continue ;;
            esac
            case "$_seen_uids" in
                *" $_uid "*) continue ;;
            esac
            _seen_uids="${_seen_uids}${_uid} "
            if [ -d "/data/user/$_uid/$LEGACY_COMP_PKG" ] || [ -d "/data/user_de/$_uid/$LEGACY_COMP_PKG" ]; then
                pm uninstall --user "$_uid" "$LEGACY_COMP_PKG" >/dev/null 2>&1 || true
            fi
            if [ -d "/data/user/$_uid/$COMP_PKG" ] || [ -d "/data/user_de/$_uid/$COMP_PKG" ]; then
                pm uninstall --user "$_uid" "$COMP_PKG" >/dev/null 2>&1 || true
            fi
        done
        if pm path --user 0 "$COMP_PKG" >/dev/null 2>&1 || pm path "$COMP_PKG" >/dev/null 2>&1; then
            pm grant --user 0 "$COMP_PKG" android.permission.POST_NOTIFICATIONS >/dev/null 2>&1 || true
            cmd appops set --user 0 "$COMP_PKG" POST_NOTIFICATION allow >/dev/null 2>&1 || true
        fi
        if [ "$_apk_installed" = "1" ]; then
            DPID="$(cat /data/adb/flow_engine/run/flow_engined.pid 2>/dev/null | tr -dc '0-9')"
            if [ -n "$DPID" ] && [ -r "/proc/$DPID/cmdline" ] && tr '\0' ' ' < "/proc/$DPID/cmdline" 2>/dev/null | grep -q "flow_engined"; then
                kill -HUP "$DPID" 2>/dev/null || true
            fi
        fi
    ) >/dev/null 2>&1 &
fi
