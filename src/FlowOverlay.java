import java.lang.reflect.Constructor;
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/**
 * Pure-reflection FabricatedOverlay helper compiled into flow_notify.dex.
 * Applies AOSP Scroll Physics & Touch Slop via native Android OverlayManagerService
 * (Android 12+ / API 31+) with zero /product/overlay APKs and zero mount footprint.
 */
public class FlowOverlay {
    private static final String OWNER_PKG = "android";
    private static final String TARGET_PKG = "android";

    private static final int TYPE_FLOAT = 0x04;
    private static final int TYPE_DIMENSION = 0x05;
    private static final int COMPLEX_UNIT_DIP = 1;

    private static final String RES_SCROLL_FRICTION = "android:dimen/config_scrollFriction";
    private static final String RES_MAX_FLING_VEL = "android:dimen/config_viewMaxFlingVelocity";
    private static final String RES_TOUCH_SLOP = "android:dimen/config_viewConfigurationTouchSlop";

    private static final String OV_SCROLL_LONG = "aosp_scroll_long_glide";
    private static final String OV_SCROLL_SMOOTH = "aosp_scroll_smooth";
    private static final String OV_SCROLL_SILKY = "aosp_scroll_silky";
    private static final String OV_SCROLL_SNAPPY = "aosp_scroll_snappy";
    private static final String OV_TOUCH_RESP = "aosp_touch_responsive";

    private static final String[] ALL_SCROLL_FAB = {
        OV_SCROLL_LONG, OV_SCROLL_SMOOTH, OV_SCROLL_SILKY, OV_SCROLL_SNAPPY
    };

    private static final String[] LEGACY_SCROLL_PKGS = {
        "com.flow.engine.overlay.scroll.long_glide",
        "com.flow.engine.overlay.scroll.smooth",
        "com.flow.engine.overlay.scroll.silky",
        "com.flow.engine.overlay.scroll.snappy"
    };

    private static final String LEGACY_TOUCH_PKG = "com.flow.engine.overlay.touch.responsive";

    private static int encodeDipInt(int dp) {
        return ((dp & 0xFFFFFF) << 8) | COMPLEX_UNIT_DIP;
    }

    private static Object getOverlayManager() throws Exception {
        Class<?> smCls = Class.forName("android.os.ServiceManager");
        Object binder = smCls.getMethod("getService", String.class).invoke(null, "overlay");
        if (binder == null) {
            throw new IllegalStateException("overlay service unavailable");
        }
        Class<?> stubCls = Class.forName("android.content.om.IOverlayManager$Stub");
        Class<?> binderCls = Class.forName("android.os.IBinder");
        return stubCls.getMethod("asInterface", binderCls).invoke(null, binder);
    }

    private static Map<String, Boolean> getCurrentOverlays(Object om) throws Exception {
        Map<String, Boolean> map = new HashMap<String, Boolean>();
        Object rawList = om.getClass()
                .getMethod("getOverlayInfosForTarget", String.class, int.class)
                .invoke(om, TARGET_PKG, Integer.valueOf(0));
        if (!(rawList instanceof List<?>)) {
            return map;
        }
        List<?> list = (List<?>) rawList;
        for (int i = 0; i < list.size(); i++) {
            Object info = list.get(i);
            if (info == null) continue;
            Class<?> ic = info.getClass();
            String pkg = (String) ic.getMethod("getPackageName").invoke(info);
            String ovName = null;
            try {
                ovName = (String) ic.getMethod("getOverlayName").invoke(info);
            } catch (Throwable ignored) {
            }
            boolean enabled = ((Boolean) ic.getMethod("isEnabled").invoke(info)).booleanValue();
            if (pkg != null && pkg.length() > 0) {
                String key = (ovName != null && ovName.length() > 0) ? (pkg + ":" + ovName) : pkg;
                map.put(key, Boolean.valueOf(enabled));
            }
        }
        return map;
    }

    private static Object makeOverlayId(String pkg, String ovName) throws Exception {
        Class<?> oidCls = Class.forName("android.content.om.OverlayIdentifier");
        if (ovName != null && ovName.length() > 0) {
            Constructor<?> c = oidCls.getConstructor(String.class, String.class);
            return c.newInstance(pkg, ovName);
        }
        Constructor<?> c = oidCls.getConstructor(String.class);
        return c.newInstance(pkg);
    }

    private static Object makeEntry(Class<?> entryCls, String resName, int dataType, int data) throws Exception {
        Object e = entryCls.getConstructor().newInstance();
        entryCls.getField("resourceName").set(e, resName);
        entryCls.getField("dataType").setInt(e, dataType);
        entryCls.getField("data").setInt(e, data);
        return e;
    }

    private static Object buildFabricatedOverlay(String ovName, List<Object> entries) throws Exception {
        Class<?> foiCls = Class.forName("android.os.FabricatedOverlayInternal");
        Object foi = foiCls.getConstructor().newInstance();
        foiCls.getField("packageName").set(foi, OWNER_PKG);
        foiCls.getField("overlayName").set(foi, ovName);
        foiCls.getField("targetPackageName").set(foi, TARGET_PKG);
        foiCls.getField("targetOverlayable").set(foi, "");
        foiCls.getField("entries").set(foi, entries);

        Class<?> foCls = Class.forName("android.content.om.FabricatedOverlay");
        Constructor<?> foCtor = foCls.getDeclaredConstructor(foiCls);
        foCtor.setAccessible(true);
        return foCtor.newInstance(foi);
    }

    private static void txSetEnabled(Class<?> txBldCls, Object txBld, Object oid, boolean enabled) throws Exception {
        Class<?> oidCls = Class.forName("android.content.om.OverlayIdentifier");
        try {
            Method m = txBldCls.getMethod("setEnabled", oidCls, boolean.class, int.class);
            m.invoke(txBld, oid, Boolean.valueOf(enabled), Integer.valueOf(0));
            return;
        } catch (NoSuchMethodException ignored) {
        }
        Method m2 = txBldCls.getMethod("setEnabled", oidCls, boolean.class);
        m2.invoke(txBld, oid, Boolean.valueOf(enabled));
    }

    private static void commitTx(Object om, Class<?> txBldCls, Object txBld) throws Exception {
        Object tx = txBldCls.getMethod("build").invoke(txBld);
        Class<?> txCls = Class.forName("android.content.om.OverlayManagerTransaction");
        om.getClass().getMethod("commit", txCls).invoke(om, tx);
    }

    private static void setHighestPriorityBestEffort(Object om, String fullOverlayKey) {
        try {
            Method m = om.getClass().getMethod("setHighestPriority", String.class, int.class);
            m.invoke(om, fullOverlayKey, Integer.valueOf(0));
        } catch (Throwable ignored) {
        }
    }

    private static void applyScroll(Object om, String mode) throws Exception {
        String targetOv = null;
        float friction = 0.0f;
        int maxVelDp = 0;

        if ("long_glide".equals(mode)) {
            targetOv = OV_SCROLL_LONG;
            friction = 0.0022f;
            maxVelDp = 26000;
        } else if ("smooth".equals(mode)) {
            targetOv = OV_SCROLL_SMOOTH;
            friction = 0.0055f;
            maxVelDp = 18000;
        } else if ("silky".equals(mode)) {
            targetOv = OV_SCROLL_SILKY;
            friction = 0.0086f;
            maxVelDp = 14000;
        } else if ("snappy".equals(mode)) {
            targetOv = OV_SCROLL_SNAPPY;
            friction = 0.032f;
            maxVelDp = 8000;
        } else if (!"stock".equals(mode)) {
            throw new IllegalArgumentException("Unknown scroll mode: " + mode);
        }

        Map<String, Boolean> cur = getCurrentOverlays(om);
        Class<?> txBldCls = Class.forName("android.content.om.OverlayManagerTransaction$Builder");
        Object txBld = txBldCls.getConstructor().newInstance();
        Class<?> oidCls = Class.forName("android.content.om.OverlayIdentifier");
        Class<?> foCls = Class.forName("android.content.om.FabricatedOverlay");
        Method regM = txBldCls.getMethod("registerFabricatedOverlay", foCls);
        Method unregM = txBldCls.getMethod("unregisterFabricatedOverlay", oidCls);

        boolean dirty = false;

        // Disable any enabled legacy /product/overlay scroll APKs
        for (int i = 0; i < LEGACY_SCROLL_PKGS.length; i++) {
            String lpkg = LEGACY_SCROLL_PKGS[i];
            Boolean en = cur.get(lpkg);
            if (en != null && en.booleanValue()) {
                txSetEnabled(txBldCls, txBld, makeOverlayId(lpkg, null), false);
                dirty = true;
            }
        }

        // Unregister all other fabricated scroll overlays
        for (int i = 0; i < ALL_SCROLL_FAB.length; i++) {
            String ov = ALL_SCROLL_FAB[i];
            if (ov.equals(targetOv)) continue;
            String key = OWNER_PKG + ":" + ov;
            if (cur.containsKey(key)) {
                unregM.invoke(txBld, makeOverlayId(OWNER_PKG, ov));
                dirty = true;
            }
        }

        if (targetOv != null) {
            String targetKey = OWNER_PKG + ":" + targetOv;
            Boolean curEn = cur.get(targetKey);
            if (curEn == null) {
                Class<?> entryCls = Class.forName("android.os.FabricatedOverlayInternalEntry");
                ArrayList<Object> entries = new ArrayList<Object>(2);
                entries.add(makeEntry(entryCls, RES_SCROLL_FRICTION, TYPE_FLOAT, Float.floatToRawIntBits(friction)));
                entries.add(makeEntry(entryCls, RES_MAX_FLING_VEL, TYPE_DIMENSION, encodeDipInt(maxVelDp)));
                Object fo = buildFabricatedOverlay(targetOv, entries);
                regM.invoke(txBld, fo);
                txSetEnabled(txBldCls, txBld, makeOverlayId(OWNER_PKG, targetOv), true);
                dirty = true;
            } else if (!curEn.booleanValue()) {
                txSetEnabled(txBldCls, txBld, makeOverlayId(OWNER_PKG, targetOv), true);
                dirty = true;
            }
        }

        if (dirty) {
            commitTx(om, txBldCls, txBld);
            if (targetOv != null) {
                setHighestPriorityBestEffort(om, OWNER_PKG + ":" + targetOv);
            }
        }
    }

    private static void applyTouch(Object om, String mode) throws Exception {
        boolean wantResp;
        if ("responsive".equals(mode)) {
            wantResp = true;
        } else if ("stock".equals(mode)) {
            wantResp = false;
        } else {
            throw new IllegalArgumentException("Unknown touch mode: " + mode);
        }

        Map<String, Boolean> cur = getCurrentOverlays(om);
        Class<?> txBldCls = Class.forName("android.content.om.OverlayManagerTransaction$Builder");
        Object txBld = txBldCls.getConstructor().newInstance();
        Class<?> oidCls = Class.forName("android.content.om.OverlayIdentifier");
        Class<?> foCls = Class.forName("android.content.om.FabricatedOverlay");
        Method regM = txBldCls.getMethod("registerFabricatedOverlay", foCls);
        Method unregM = txBldCls.getMethod("unregisterFabricatedOverlay", oidCls);

        boolean dirty = false;

        Boolean legacyEn = cur.get(LEGACY_TOUCH_PKG);
        if (legacyEn != null && legacyEn.booleanValue()) {
            txSetEnabled(txBldCls, txBld, makeOverlayId(LEGACY_TOUCH_PKG, null), false);
            dirty = true;
        }

        String targetKey = OWNER_PKG + ":" + OV_TOUCH_RESP;
        Boolean curEn = cur.get(targetKey);
        if (wantResp) {
            if (curEn == null) {
                Class<?> entryCls = Class.forName("android.os.FabricatedOverlayInternalEntry");
                ArrayList<Object> entries = new ArrayList<Object>(1);
                entries.add(makeEntry(entryCls, RES_TOUCH_SLOP, TYPE_DIMENSION, encodeDipInt(4)));
                Object fo = buildFabricatedOverlay(OV_TOUCH_RESP, entries);
                regM.invoke(txBld, fo);
                txSetEnabled(txBldCls, txBld, makeOverlayId(OWNER_PKG, OV_TOUCH_RESP), true);
                dirty = true;
            } else if (!curEn.booleanValue()) {
                txSetEnabled(txBldCls, txBld, makeOverlayId(OWNER_PKG, OV_TOUCH_RESP), true);
                dirty = true;
            }
        } else {
            if (curEn != null) {
                unregM.invoke(txBld, makeOverlayId(OWNER_PKG, OV_TOUCH_RESP));
                dirty = true;
            }
        }

        if (dirty) {
            commitTx(om, txBldCls, txBld);
            if (wantResp) {
                setHighestPriorityBestEffort(om, targetKey);
            }
        }
    }

    private static void cleanupAll(Object om) throws Exception {
        applyScroll(om, "stock");
        applyTouch(om, "stock");
    }

    private static boolean checkSupported() {
        try {
            Class.forName("android.content.om.FabricatedOverlay");
            Class.forName("android.os.FabricatedOverlayInternal");
            Class.forName("android.os.FabricatedOverlayInternalEntry");
            Class.forName("android.content.om.OverlayManagerTransaction$Builder");
            Class.forName("android.content.om.OverlayIdentifier");
            return getOverlayManager() != null;
        } catch (Throwable t) {
            return false;
        }
    }

    public static void main(String[] args) {
        if (args == null || args.length < 1) {
            System.exit(2);
            return;
        }
        String cmd = args[0];
        try {
            if ("check".equals(cmd)) {
                if (checkSupported()) {
                    System.out.println("OK");
                    System.exit(0);
                } else {
                    System.exit(1);
                }
                return;
            }
            Object om = getOverlayManager();
            if ("scroll".equals(cmd) && args.length >= 2) {
                applyScroll(om, args[1]);
                System.out.println("OK");
            } else if ("touch".equals(cmd) && args.length >= 2) {
                applyTouch(om, args[1]);
                System.out.println("OK");
            } else if ("cleanup".equals(cmd)) {
                cleanupAll(om);
                System.out.println("OK");
            } else {
                System.exit(2);
            }
        } catch (Throwable t) {
            System.err.println("FlowOverlay err: " + t.toString());
            System.exit(1);
        }
    }
}
