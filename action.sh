#!/system/bin/sh
MODDIR=${0%/*}
export PATH="/system/bin:/vendor/bin:/system/xbin:/data/adb/ksu/bin:/data/adb/ap/bin:/data/adb/magisk:${PATH}"
if ! command -v awk >/dev/null 2>&1; then
    for _bb in /data/adb/ksu/bin/busybox /data/adb/ap/bin/busybox /data/adb/magisk/busybox /system/xbin/busybox; do
        if [ -x "$_bb" ]; then
            awk() { "$_bb" awk "$@"; }
            break
        fi
    done
fi

echo "=== FLOW ENGINE — STATUS & MAINTENANCE ==="
KVER="$(uname -r)"
echo "Kernel : $KVER"

PID_FILE="/data/adb/flow_engine/run/flow_engined.pid"
DPID="$(cat "$PID_FILE" 2>/dev/null | tr -dc '0-9')"
if [ -n "$DPID" ] && kill -0 "$DPID" 2>/dev/null && [ -r "/proc/$DPID/cmdline" ] && tr '\0' ' ' < "/proc/$DPID/cmdline" 2>/dev/null | grep -q "flow_engined"; then
    echo "Engine : Running (PID $DPID)"
else
    echo "Engine : Starting..."
    "$MODDIR/bin/flow_engined" --daemon >/dev/null 2>&1 &
fi

CAP="$(cat /sys/class/power_supply/battery/capacity 2>/dev/null)"
TEMP="$(cat /sys/class/power_supply/battery/temp 2>/dev/null)"
T_C="$(awk -v t="${TEMP:-0}" 'BEGIN{printf "%.1f", t/10}')"
echo "Battery: ${CAP}% • Temp ${T_C}°C"

echo ""
echo "Running 1-tap maintenance (ART app compile + storage TRIM)..."
RES="$("$MODDIR/bin/flow_ctl.sh" maintenance)"
CHK="$(printf '%s' "$RES" | sed -nE 's/.*"checked":([0-9]+).*/\1/p')"
CMP="$(printf '%s' "$RES" | sed -nE 's/.*"compiled":([0-9]+).*/\1/p')"
FTM="$(printf '%s' "$RES" | sed -nE 's/.*"fstrim":"([^"]+)".*/\1/p')"
echo "Unoptimized apps found : ${CHK:-0}"
echo "Apps compiled (profile): ${CMP:-0}"
echo "Storage TRIM           : ${FTM:-ok}"
echo "=== DONE ==="
