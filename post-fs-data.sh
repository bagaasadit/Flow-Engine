#!/system/bin/sh
# Conditionally apply Flow-X calibrated userspace properties on miatoll / Flow kernels only.

export PATH="/system/bin:/vendor/bin:/system/xbin:/data/adb/ksu/bin:/data/adb/ap/bin:/data/adb/magisk:${PATH}"

command -v resetprop >/dev/null 2>&1 || exit 0

_is_miatoll=0
for _prop in ro.product.vendor.device ro.product.device ro.build.product ro.product.system.device; do
    _dev="$(getprop "$_prop" 2>/dev/null | tr 'A-Z' 'a-z' | tr -d '\r\n')"
    case "$_dev" in
        curtana|curtana_*|joyeuse|joyeuse_*|excalibur|excalibur_*|gram|gram_*|miatoll)
            _is_miatoll=1
            break
            ;;
    esac
done

_is_flow=0
case "$(uname -r 2>/dev/null)" in
    *Flow*) _is_flow=1 ;;
esac

if [ "$_is_miatoll" = "1" ] || [ "$_is_flow" = "1" ]; then
    # 1. Calibrate lmkd to Flow-X 4 GiB zRAM (A/B proven 70/20/50)
    resetprop -n ro.lmk.swap_free_low_percentage 20 >/dev/null 2>&1
    resetprop -n ro.lmk.psi_partial_stall_ms 70 >/dev/null 2>&1
    resetprop -n ro.lmk.psi_complete_stall_ms 700 >/dev/null 2>&1
    resetprop -n ro.lmk.thrashing_limit 50 >/dev/null 2>&1
    resetprop -n ro.lmk.thrashing_limit_decay 10 >/dev/null 2>&1
    resetprop -n ro.lmk.kill_timeout_ms 100 >/dev/null 2>&1

    # 2. Re-enable Android USAP pre-fork pool for faster cold app launches
    resetprop -n dalvik.vm.usap_pool_enabled true >/dev/null 2>&1

    # 3. Disable unused Perfetto developer tracer & silence top logd spammers
    resetprop persist.traced.enable 0 >/dev/null 2>&1
    resetprop -n log.tag.vendor.qti.vibratorOL E >/dev/null 2>&1
    resetprop -n log.tag.stats_log E >/dev/null 2>&1
    resetprop -n log.tag.APM_AudioPolicyManager E >/dev/null 2>&1
fi
