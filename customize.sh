#!/system/bin/sh
SKIPMOUNT=false
PROPFILE=false
POSTFSDATA=true
LATESTARTSERVICE=true

ui_print "*****************************************"
ui_print " Flow Engine v2.5.5 — Native & Universal "
ui_print "*****************************************"

# Architecture check (arm64-v8a / aarch64 binary)
_arch="${ARCH:-$(uname -m 2>/dev/null)}"
case "$_arch" in
    arm64|aarch64) ;;
    *)
        abort "! Unsupported architecture '$_arch'. Flow Engine requires arm64 (aarch64)."
        ;;
esac

KVER="$(uname -r)"
_is_flow=0
case "$KVER" in
    *Flow*)
        _is_flow=1
        ui_print "- Kernel: $KVER (Flow Ecosystem Synced)"
        ;;
    *)
        ui_print "- Kernel: $KVER (Universal Auto-Discovery Mode)"
        ;;
esac

# Device & SDK detection
_is_miatoll=0
_dev_name=""
for _prop in ro.product.vendor.device ro.product.device ro.build.product ro.product.system.device; do
    _dev="$(getprop "$_prop" 2>/dev/null | tr 'A-Z' 'a-z' | tr -d '\r\n')"
    [ -z "$_dev_name" ] && [ -n "$_dev" ] && _dev_name="$_dev"
    case "$_dev" in
        curtana|curtana_*|joyeuse|joyeuse_*|excalibur|excalibur_*|gram|gram_*|miatoll)
            _is_miatoll=1
            break
            ;;
    esac
done

_sdk="${API:-$(getprop ro.build.version.sdk 2>/dev/null | tr -d '\r\n')}"
case "$_sdk" in
    ''|*[!0-9]*) _sdk=0 ;;
esac

ui_print "- Initializing persistent config directory..."
DATA_ROOT="/data/adb/flow_engine"
mkdir -p "$DATA_ROOT/data" "$DATA_ROOT/run"

if [ ! -f "$DATA_ROOT/config.conf" ]; then
    cp -f "$MODPATH/config/default.conf" "$DATA_ROOT/config.conf"
    # Mirror live Android ROM settings if available (fallback to neutral default.conf in recovery)
    _live_blur="$(settings get global disable_window_blurs 2>/dev/null | tr -d '\r\n ')"
    _live_anim="$(settings get global window_animation_scale 2>/dev/null | tr -d '\r\n ')"
    _live_mdata="$(settings get global mobile_data_always_on 2>/dev/null | tr -d '\r\n ')"
    case "$_live_blur" in
        0|1)
            sed "s/^disable_blurs=.*/disable_blurs=$_live_blur/" "$DATA_ROOT/config.conf" > "$DATA_ROOT/config.conf.tmp" && mv -f "$DATA_ROOT/config.conf.tmp" "$DATA_ROOT/config.conf"
            ;;
    esac
    case "$_live_mdata" in
        0|1)
            sed "s/^mobile_data_always_on=.*/mobile_data_always_on=$_live_mdata/" "$DATA_ROOT/config.conf" > "$DATA_ROOT/config.conf.tmp" && mv -f "$DATA_ROOT/config.conf.tmp" "$DATA_ROOT/config.conf"
            ;;
    esac
    case "$_live_anim" in
        ''|null|*[!0-9.]*) ;;
        *)
            sed "s/^anim_scale=.*/anim_scale=$_live_anim/" "$DATA_ROOT/config.conf" > "$DATA_ROOT/config.conf.tmp" && mv -f "$DATA_ROOT/config.conf.tmp" "$DATA_ROOT/config.conf"
            ;;
    esac
    ui_print "- Created config synchronized with device settings: $DATA_ROOT/config.conf"
else
    ui_print "- Preserved existing config"
fi

if [ ! -f "$DATA_ROOT/gamelist.txt" ]; then
    cp -f "$MODPATH/config/gamelist_default.txt" "$DATA_ROOT/gamelist.txt"
    ui_print "- Created default game list: $DATA_ROOT/gamelist.txt"
else
    ui_print "- Preserved existing game list"
fi

if [ ! -f "$DATA_ROOT/hibernatelist.txt" ]; then
    printf '# Flow Hibernator App List (one package per line)\n' > "$DATA_ROOT/hibernatelist.txt"
    chmod 644 "$DATA_ROOT/hibernatelist.txt"
    ui_print "- Created default hibernate list: $DATA_ROOT/hibernatelist.txt"
else
    ui_print "- Preserved existing hibernate list"
fi

# Gate RRO overlays to SDK >= 30 with /product/overlay present
if [ "$_sdk" -gt 0 ] && [ "$_sdk" -lt 30 ]; then
    ui_print "- Android SDK $_sdk < 30: removing RRO overlays cleanly"
    rm -rf "$MODPATH/system/product/overlay"
elif [ ! -d /product/overlay ]; then
    ui_print "- /product/overlay missing: skipping RRO overlays"
    rm -rf "$MODPATH/system/product/overlay"
fi
rmdir "$MODPATH/system/product" 2>/dev/null || true

# Preserve stock ROM / kernel PowerHAL powerhint.json cleanly (Zero-Regression policy)
ui_print "- Preserving ROM stock PowerHAL config (powerhint.json)"

# One-time cleanup of legacy <= v2.5.4 persistent props (Zero-Trace migration)
if command -v resetprop >/dev/null 2>&1; then
    _prev_vc="$(sed -n 's/^versionCode=//p' /data/adb/modules/flow_engine/module.prop 2>/dev/null | head -n 1 | tr -dc '0-9')"
    case "$_prev_vc" in ''|*[!0-9]*) _prev_vc=0 ;; esac
    if [ "$_prev_vc" -gt 0 ] && [ "$_prev_vc" -le 255 ] && [ "$(getprop persist.traced.enable 2>/dev/null | tr -d '\r\n ')" = "0" ]; then
        resetprop -p --delete persist.traced.enable >/dev/null 2>&1 || true
        resetprop -n persist.traced.enable 1 >/dev/null 2>&1 || true
    fi
    _cur_blur="$(getprop persist.sys.sf.disable_blurs 2>/dev/null | tr -d '\r\n ')"
    if [ -n "$_cur_blur" ]; then
        resetprop -p --delete persist.sys.sf.disable_blurs >/dev/null 2>&1 || true
        [ "$_cur_blur" = "1" ] && [ "$(settings get global disable_window_blurs 2>/dev/null | tr -d '\r\n ')" = "1" ] && \
            resetprop -n persist.sys.sf.disable_blurs 1 >/dev/null 2>&1 || true
    fi
fi

ui_print "- Setting permissions..."
set_perm_recursive "$MODPATH" 0 0 0755 0644
set_perm "$MODPATH/bin/flow_engined" 0 0 0755
set_perm "$MODPATH/bin/flow_ctl.sh" 0 0 0755
set_perm "$MODPATH/post-fs-data.sh" 0 0 0755
set_perm "$MODPATH/service.sh" 0 0 0755
set_perm "$MODPATH/action.sh" 0 0 0755
set_perm "$MODPATH/uninstall.sh" 0 0 0755
[ -f "$MODPATH/app/FlowEngine.apk" ] && set_perm "$MODPATH/app/FlowEngine.apk" 0 0 0644

ui_print "- Done! Reboot once, then open the Flow Engine app (or add Quick Settings tiles / use Root Manager WebUI)."
