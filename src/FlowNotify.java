import java.lang.reflect.Array;
import java.lang.reflect.Constructor;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.util.Collections;
import java.util.List;

/**
 * Minimal pure-reflection notification helper for Android 17 shell UID (2000).
 * Posts an ongoing, Clear-All-proof notification without external SDK jars.
 */
public class FlowNotify {
    private static final String PKG = "com.android.shell";
    private static final String TAG = "flow_bypass";
    private static final int NOTIF_ID = 2020;
    private static final String SAVER_TAG = "flow_saver";
    private static final int SAVER_ID = 2022;
    private static final String SAVER_CHANNEL = "flow_saver";
    private static final String WARN_TAG = "flow_temp_warn";
    private static final int WARN_ID = 2021;
    private static final String WARN_CHANNEL = "flow_alert_v2";
    private static final String FULL_TAG = "flow_charge_full";
    private static final int FULL_ID = 2023;
    private static final String LIMIT_TAG = "flow_charge_limit";
    private static final int LIMIT_ID = 2024;
    private static final String CHARGE_ALERT_CHANNEL = "flow_charge_alert_v2";

    private static void setField(Class<?> cls, Object obj, String name, Object val) throws Exception {
        Field f = cls.getDeclaredField(name);
        f.setAccessible(true);
        f.set(obj, val);
    }

    private static Object getNotifManager() throws Exception {
        Class<?> smCls = Class.forName("android.os.ServiceManager");
        Method getSvc = smCls.getMethod("getService", String.class);
        Object binder = getSvc.invoke(null, "notification");
        Class<?> stubCls = Class.forName("android.app.INotificationManager$Stub");
        Class<?> binderCls = Class.forName("android.os.IBinder");
        Method asIface = stubCls.getMethod("asInterface", binderCls);
        return asIface.invoke(null, binder);
    }

    private static String ensureChannel(Object nm, String chId, String chName, int importance, boolean alert) {
        try {
            Class<?> chCls = Class.forName("android.app.NotificationChannel");
            Object ch = chCls.getConstructor(String.class, CharSequence.class, int.class)
                    .newInstance(chId, chName, Integer.valueOf(importance));
            Class<?> uriCls = Class.forName("android.net.Uri");
            Class<?> aaCls = Class.forName("android.media.AudioAttributes");
            if (!alert) {
                chCls.getMethod("setSound", uriCls, aaCls).invoke(ch, null, null);
            } else {
                try {
                    Class<?> rmCls = Class.forName("android.media.RingtoneManager");
                    Object soundUri = rmCls.getMethod("getDefaultUri", int.class).invoke(null, Integer.valueOf(2));
                    Class<?> aaBldCls = Class.forName("android.media.AudioAttributes$Builder");
                    Object aaBld = aaBldCls.getConstructor().newInstance();
                    aaBldCls.getMethod("setUsage", int.class).invoke(aaBld, Integer.valueOf(10));
                    aaBldCls.getMethod("setContentType", int.class).invoke(aaBld, Integer.valueOf(4));
                    Object aa = aaBldCls.getMethod("build").invoke(aaBld);
                    chCls.getMethod("setSound", uriCls, aaCls).invoke(ch, soundUri, aa);
                    chCls.getMethod("setVibrationPattern", long[].class)
                            .invoke(ch, (Object) new long[]{0L, 220L, 120L, 220L});
                } catch (Throwable se) {
                    System.err.println("Channel sound warn: " + se.toString());
                }
            }
            chCls.getMethod("enableVibration", boolean.class).invoke(ch, Boolean.valueOf(alert));
            chCls.getMethod("enableLights", boolean.class).invoke(ch, Boolean.valueOf(alert));
            chCls.getMethod("setShowBadge", boolean.class).invoke(ch, Boolean.FALSE);

            Class<?> sliceCls = Class.forName("android.content.pm.ParceledListSlice");
            Object slice = sliceCls.getConstructor(List.class)
                    .newInstance(Collections.singletonList(ch));
            Method createCh = nm.getClass().getMethod("createNotificationChannels", String.class, sliceCls);
            createCh.invoke(nm, PKG, slice);
            return chId;
        } catch (Throwable err) {
            System.err.println("ensureChannel warn: " + err.toString());
            return "shell_cmd";
        }
    }

    private static Object createActivityPendingIntent(String targetPkg, String targetCls, int reqCode, String extraTab) {
        if (targetPkg == null || targetPkg.isEmpty() || targetCls == null || targetCls.isEmpty()) {
            return null;
        }
        try {
            Class<?> intentCls = Class.forName("android.content.Intent");
            Object intent = intentCls.getConstructor(String.class)
                    .newInstance("android.intent.action.MAIN");
            intentCls.getMethod("addCategory", String.class)
                    .invoke(intent, "android.intent.category.LAUNCHER");
            intentCls.getMethod("setClassName", String.class, String.class)
                    .invoke(intent, targetPkg, targetCls);
            if (extraTab != null && !extraTab.isEmpty()) {
                intentCls.getMethod("putExtra", String.class, String.class)
                        .invoke(intent, "flow_tab", extraTab);
            }
            // FLAG_ACTIVITY_NEW_TASK (0x10000000) | FLAG_ACTIVITY_CLEAR_TOP (0x04000000) | FLAG_ACTIVITY_SINGLE_TOP (0x20000000)
            intentCls.getMethod("addFlags", int.class)
                    .invoke(intent, Integer.valueOf(0x34000000));

            Class<?> amCls = Class.forName("android.app.ActivityManager");
            Object am = amCls.getMethod("getService").invoke(null);
            Class<?> iamCls = Class.forName("android.app.IActivityManager");

            Object intentsArr = Array.newInstance(intentCls, 1);
            Array.set(intentsArr, 0, intent);
            String[] resolvedTypes = new String[]{null};

            Method[] methods = iamCls.getMethods();
            Object sender = null;
            for (int i = 0; i < methods.length && sender == null; i++) {
                Method m = methods[i];
                String mName = m.getName();
                Class<?>[] pt = m.getParameterTypes();
                if ("getIntentSenderWithFeature".equals(mName) && pt.length == 11
                        && pt[0] == int.class && pt[1] == String.class && pt[2] == String.class) {
                    sender = m.invoke(am,
                            Integer.valueOf(2), PKG, null, null, null,
                            Integer.valueOf(reqCode), intentsArr, resolvedTypes,
                            Integer.valueOf(0x0C000000), null, Integer.valueOf(0));
                }
            }
            for (int i = 0; i < methods.length && sender == null; i++) {
                Method m = methods[i];
                String mName = m.getName();
                Class<?>[] pt = m.getParameterTypes();
                if ("getIntentSender".equals(mName) && pt.length == 10
                        && pt[0] == int.class && pt[1] == String.class) {
                    sender = m.invoke(am,
                            Integer.valueOf(2), PKG, null, null,
                            Integer.valueOf(reqCode), intentsArr, resolvedTypes,
                            Integer.valueOf(0x0C000000), null, Integer.valueOf(0));
                }
            }
            if (sender == null) return null;

            Class<?> iisCls = Class.forName("android.content.IIntentSender");
            Class<?> piCls = Class.forName("android.app.PendingIntent");
            Constructor<?> piCtor = piCls.getDeclaredConstructor(iisCls);
            piCtor.setAccessible(true);
            return piCtor.newInstance(sender);
        } catch (Throwable e) {
            System.err.println("PendingIntent warn: " + e.toString());
            return null;
        }
    }

    private static Object newIconCanvas(Object[] outBmpCv) throws Exception {
        Class<?> bmpCls = Class.forName("android.graphics.Bitmap");
        Class<?> cfgCls = Class.forName("android.graphics.Bitmap$Config");
        Object argb8888 = cfgCls.getField("ARGB_8888").get(null);
        Object bmp = bmpCls.getMethod("createBitmap", int.class, int.class, cfgCls)
                .invoke(null, Integer.valueOf(72), Integer.valueOf(72), argb8888);

        Class<?> cvCls = Class.forName("android.graphics.Canvas");
        Object cv = cvCls.getConstructor(bmpCls).newInstance(bmp);
        cvCls.getMethod("scale", float.class, float.class)
                .invoke(cv, Float.valueOf(3.0f), Float.valueOf(3.0f));

        Class<?> pCls = Class.forName("android.graphics.Paint");
        Object paint = pCls.getConstructor(int.class).newInstance(Integer.valueOf(1));
        pCls.getMethod("setColor", int.class).invoke(paint, Integer.valueOf(0xFFFFFFFF));
        Class<?> stCls = Class.forName("android.graphics.Paint$Style");
        Object fill = stCls.getField("FILL").get(null);
        pCls.getMethod("setStyle", stCls).invoke(paint, fill);

        outBmpCv[0] = bmp;
        outBmpCv[1] = cv;
        outBmpCv[2] = paint;
        return bmp;
    }

    private static void drawBatteryOutline(Object cv, Object paint, boolean openRight) throws Exception {
        Class<?> cvCls = cv.getClass();
        Class<?> pCls = paint.getClass();
        Method drawRect = cvCls.getMethod("drawRect",
                float.class, float.class, float.class, float.class, pCls);
        drawRect.invoke(cv, Float.valueOf(9.5f), Float.valueOf(2.0f), Float.valueOf(14.5f), Float.valueOf(4.0f), paint);
        drawRect.invoke(cv, Float.valueOf(6.0f), Float.valueOf(4.0f), Float.valueOf(18.0f), Float.valueOf(6.0f), paint);
        drawRect.invoke(cv, Float.valueOf(6.0f), Float.valueOf(4.0f), Float.valueOf(8.0f), Float.valueOf(22.0f), paint);
        drawRect.invoke(cv, Float.valueOf(6.0f), Float.valueOf(20.0f), Float.valueOf(18.0f), Float.valueOf(22.0f), paint);
        if (openRight) {
            drawRect.invoke(cv, Float.valueOf(16.0f), Float.valueOf(4.0f), Float.valueOf(18.0f), Float.valueOf(7.5f), paint);
            drawRect.invoke(cv, Float.valueOf(16.0f), Float.valueOf(16.5f), Float.valueOf(18.0f), Float.valueOf(22.0f), paint);
        } else {
            drawRect.invoke(cv, Float.valueOf(16.0f), Float.valueOf(4.0f), Float.valueOf(18.0f), Float.valueOf(22.0f), paint);
        }
    }

    private static Object createBypassBitmap() throws Exception {
        Object[] st = new Object[3];
        Object bmp = newIconCanvas(st);
        Object cv = st[1];
        Object paint = st[2];
        drawBatteryOutline(cv, paint, true);

        Class<?> pathCls = Class.forName("android.graphics.Path");
        Object path = pathCls.getConstructor().newInstance();
        Method moveTo = pathCls.getMethod("moveTo", float.class, float.class);
        Method lineTo = pathCls.getMethod("lineTo", float.class, float.class);
        moveTo.invoke(path, Float.valueOf(11.0f), Float.valueOf(15.5f));
        lineTo.invoke(path, Float.valueOf(11.0f), Float.valueOf(14.0f));
        lineTo.invoke(path, Float.valueOf(14.0f), Float.valueOf(11.0f));
        lineTo.invoke(path, Float.valueOf(18.0f), Float.valueOf(11.0f));
        lineTo.invoke(path, Float.valueOf(18.0f), Float.valueOf(9.0f));
        lineTo.invoke(path, Float.valueOf(21.0f), Float.valueOf(12.0f));
        lineTo.invoke(path, Float.valueOf(18.0f), Float.valueOf(15.0f));
        lineTo.invoke(path, Float.valueOf(18.0f), Float.valueOf(13.0f));
        lineTo.invoke(path, Float.valueOf(14.0f), Float.valueOf(13.0f));
        lineTo.invoke(path, Float.valueOf(13.0f), Float.valueOf(14.0f));
        lineTo.invoke(path, Float.valueOf(13.0f), Float.valueOf(15.5f));
        pathCls.getMethod("close").invoke(path);
        cv.getClass().getMethod("drawPath", pathCls, paint.getClass()).invoke(cv, path, paint);
        return bmp;
    }

    private static Object createSaverBitmap() throws Exception {
        Object[] st = new Object[3];
        Object bmp = newIconCanvas(st);
        Object cv = st[1];
        Object paint = st[2];
        drawBatteryOutline(cv, paint, false);

        Method drawRect = cv.getClass().getMethod("drawRect",
                float.class, float.class, float.class, float.class, paint.getClass());
        drawRect.invoke(cv, Float.valueOf(9.5f), Float.valueOf(12.0f), Float.valueOf(14.5f), Float.valueOf(14.2f), paint);
        drawRect.invoke(cv, Float.valueOf(9.5f), Float.valueOf(15.5f), Float.valueOf(14.5f), Float.valueOf(18.5f), paint);
        return bmp;
    }

    private static Object createChargeFullBitmap() throws Exception {
        Object[] st = new Object[3];
        Object bmp = newIconCanvas(st);
        Object cv = st[1];
        Object paint = st[2];
        drawBatteryOutline(cv, paint, false);

        // Bold checkmark inside full battery frame
        Class<?> pCls = paint.getClass();
        Class<?> stCls = Class.forName("android.graphics.Paint$Style");
        pCls.getMethod("setStyle", stCls).invoke(paint, stCls.getField("STROKE").get(null));
        pCls.getMethod("setStrokeWidth", float.class).invoke(paint, Float.valueOf(2.1f));
        Class<?> capCls = Class.forName("android.graphics.Paint$Cap");
        pCls.getMethod("setStrokeCap", capCls).invoke(paint, capCls.getField("ROUND").get(null));
        Class<?> joinCls = Class.forName("android.graphics.Paint$Join");
        pCls.getMethod("setStrokeJoin", joinCls).invoke(paint, joinCls.getField("ROUND").get(null));

        Class<?> pathCls = Class.forName("android.graphics.Path");
        Object path = pathCls.getConstructor().newInstance();
        pathCls.getMethod("moveTo", float.class, float.class).invoke(path, Float.valueOf(9.2f), Float.valueOf(13.2f));
        pathCls.getMethod("lineTo", float.class, float.class).invoke(path, Float.valueOf(11.3f), Float.valueOf(15.6f));
        pathCls.getMethod("lineTo", float.class, float.class).invoke(path, Float.valueOf(15.0f), Float.valueOf(10.6f));
        cv.getClass().getMethod("drawPath", pathCls, pCls).invoke(cv, path, paint);
        return bmp;
    }

    private static Object createChargeLimitBitmap() throws Exception {
        Object[] st = new Object[3];
        Object bmp = newIconCanvas(st);
        Object cv = st[1];
        Object paint = st[2];
        drawBatteryOutline(cv, paint, false);

        // Horizontal limit cap bar + capped charge block inside battery
        Method drawRect = cv.getClass().getMethod("drawRect",
                float.class, float.class, float.class, float.class, paint.getClass());
        drawRect.invoke(cv, Float.valueOf(8.8f), Float.valueOf(9.2f), Float.valueOf(15.2f), Float.valueOf(11.2f), paint);
        drawRect.invoke(cv, Float.valueOf(9.5f), Float.valueOf(13.2f), Float.valueOf(14.5f), Float.valueOf(18.5f), paint);
        return bmp;
    }

    private static Object createWarnBitmap() throws Exception {
        Object[] st = new Object[3];
        Object bmp = newIconCanvas(st);
        Object cv = st[1];
        Object paint = st[2];

        Class<?> pCls = paint.getClass();
        Class<?> stCls = Class.forName("android.graphics.Paint$Style");
        pCls.getMethod("setStyle", stCls).invoke(paint, stCls.getField("STROKE").get(null));
        pCls.getMethod("setStrokeWidth", float.class).invoke(paint, Float.valueOf(2.0f));
        Class<?> capCls = Class.forName("android.graphics.Paint$Cap");
        pCls.getMethod("setStrokeCap", capCls).invoke(paint, capCls.getField("ROUND").get(null));
        Class<?> joinCls = Class.forName("android.graphics.Paint$Join");
        pCls.getMethod("setStrokeJoin", joinCls).invoke(paint, joinCls.getField("ROUND").get(null));

        Class<?> pathCls = Class.forName("android.graphics.Path");
        Object tri = pathCls.getConstructor().newInstance();
        pathCls.getMethod("moveTo", float.class, float.class).invoke(tri, Float.valueOf(12.0f), Float.valueOf(3.0f));
        pathCls.getMethod("lineTo", float.class, float.class).invoke(tri, Float.valueOf(21.0f), Float.valueOf(19.5f));
        pathCls.getMethod("lineTo", float.class, float.class).invoke(tri, Float.valueOf(3.0f), Float.valueOf(19.5f));
        pathCls.getMethod("close").invoke(tri);
        cv.getClass().getMethod("drawPath", pathCls, pCls).invoke(cv, tri, paint);

        pCls.getMethod("setStyle", stCls).invoke(paint, stCls.getField("FILL").get(null));
        Method drawRect = cv.getClass().getMethod("drawRect",
                float.class, float.class, float.class, float.class, pCls);
        drawRect.invoke(cv, Float.valueOf(11.0f), Float.valueOf(8.5f), Float.valueOf(13.0f), Float.valueOf(14.0f), paint);
        drawRect.invoke(cv, Float.valueOf(11.0f), Float.valueOf(15.5f), Float.valueOf(13.0f), Float.valueOf(17.5f), paint);
        return bmp;
    }

    private static Object buildNotification(String title, String body, String channelId,
                                            Object smallIcon, int legacyIcon,
                                            Object contentIntent, int flags,
                                            int color, String category, boolean alert) throws Exception {
        Class<?> notifCls = Class.forName("android.app.Notification");
        Object n = notifCls.getConstructor().newInstance();

        setField(notifCls, n, "flags", Integer.valueOf(flags));
        setField(notifCls, n, "when", Long.valueOf(System.currentTimeMillis()));
        setField(notifCls, n, "icon", Integer.valueOf(legacyIcon));
        setField(notifCls, n, "visibility", Integer.valueOf(1)); // VISIBILITY_PUBLIC
        setField(notifCls, n, "color", Integer.valueOf(color));
        setField(notifCls, n, "category", category);
        setField(notifCls, n, "mChannelId", channelId);
        setField(notifCls, n, "mSmallIcon", smallIcon);
        if (alert) {
            setField(notifCls, n, "defaults", Integer.valueOf(-1)); // DEFAULT_ALL
            setField(notifCls, n, "priority", Integer.valueOf(1));  // PRIORITY_HIGH
        }
        if (contentIntent != null) {
            setField(notifCls, n, "contentIntent", contentIntent);
        }

        Field extrasField = notifCls.getDeclaredField("extras");
        extrasField.setAccessible(true);
        Object extras = extrasField.get(n);
        Class<?> bundleCls = Class.forName("android.os.Bundle");
        if (extras == null) {
            extras = bundleCls.getConstructor().newInstance();
            extrasField.set(n, extras);
        }
        bundleCls.getMethod("putCharSequence", String.class, CharSequence.class)
                .invoke(extras, "android.title", title);
        bundleCls.getMethod("putCharSequence", String.class, CharSequence.class)
                .invoke(extras, "android.text", body);
        bundleCls.getMethod("putCharSequence", String.class, CharSequence.class)
                .invoke(extras, "android.bigText", body);
        bundleCls.getMethod("putString", String.class, String.class)
                .invoke(extras, "android.template", "android.app.Notification$BigTextStyle");
        bundleCls.getMethod("putBoolean", String.class, boolean.class)
                .invoke(extras, "android.showWhen", Boolean.TRUE);
        return n;
    }

    private static int resolveFrameworkWarnIcon() {
        try {
            Class<?> drCls = Class.forName("android.R$drawable");
            return drCls.getField("stat_sys_warning").getInt(null);
        } catch (Throwable ignored) {
            return 17301642;
        }
    }

    private static String normalizeArg(String s) {
        if (s == null || "-".equals(s)) return "";
        return s;
    }

    private static Object makeBitmapByKind(int bmpKind) throws Exception {
        if (bmpKind == 1) return createWarnBitmap();
        if (bmpKind == 2) return createSaverBitmap();
        if (bmpKind == 3) return createChargeFullBitmap();
        if (bmpKind == 4) return createChargeLimitBitmap();
        return createBypassBitmap();
    }

    private static void enqueueTagged(String tag, int id, String channelId,
                                      String title, String body,
                                      int iconResId, String iconPkg, int bmpKind,
                                      String clickPkg, String clickCls, String extraTab,
                                      int flags, int color, String category, boolean alert) throws Exception {
        Object nm = getNotifManager();
        Object contentIntent = createActivityPendingIntent(
                normalizeArg(clickPkg), normalizeArg(clickCls), id, normalizeArg(extraTab));
        Class<?> notifCls = Class.forName("android.app.Notification");
        Class<?> iconCls = Class.forName("android.graphics.drawable.Icon");
        Method enq = nm.getClass().getMethod("enqueueNotificationWithTag",
                String.class, String.class, String.class, int.class, notifCls, int.class);

        Object smallIcon;
        int legacyIcon = 0;

        if ("android".equals(iconPkg) && iconResId > 0) {
            try {
                smallIcon = iconCls.getMethod("createWithResource", String.class, int.class)
                        .invoke(null, "android", Integer.valueOf(iconResId));
                legacyIcon = iconResId;
            } catch (Throwable ignored) {
                Class<?> bmpCls = Class.forName("android.graphics.Bitmap");
                Object bmp = makeBitmapByKind(bmpKind);
                smallIcon = iconCls.getMethod("createWithBitmap", bmpCls).invoke(null, bmp);
            }
        } else {
            try {
                Class<?> bmpCls = Class.forName("android.graphics.Bitmap");
                Object bmp = makeBitmapByKind(bmpKind);
                smallIcon = iconCls.getMethod("createWithBitmap", bmpCls).invoke(null, bmp);
            } catch (Throwable ignored) {
                int fwIcon = resolveFrameworkWarnIcon();
                smallIcon = iconCls.getMethod("createWithResource", String.class, int.class)
                        .invoke(null, "android", Integer.valueOf(fwIcon));
                legacyIcon = fwIcon;
            }
        }

        Object n = buildNotification(title, body, channelId, smallIcon, legacyIcon,
                contentIntent, flags, color, category, alert);
        enq.invoke(nm, PKG, PKG, tag, Integer.valueOf(id), n, Integer.valueOf(0));
    }

    private static void doPost(String title, String body, String clickPkg, String clickCls, String extraTab) throws Exception {
        Object nm = getNotifManager();
        String channelId = ensureChannel(nm, TAG, "Bypass Charging", 3, false);
        // FLAG_ONGOING_EVENT (2) | FLAG_ONLY_ALERT_ONCE (8) | FLAG_NO_CLEAR (32) = 42
        enqueueTagged(TAG, NOTIF_ID, channelId, title, body, 0, null, 0,
                clickPkg, clickCls, extraTab, 42, 0xFF38BDF8, "status", false);
    }

    private static void doSaver(String title, String body, String clickPkg, String clickCls, String extraTab) throws Exception {
        Object nm = getNotifManager();
        String channelId = ensureChannel(nm, SAVER_CHANNEL, "Battery Saver", 3, false);
        // FLAG_ONGOING_EVENT (2) | FLAG_ONLY_ALERT_ONCE (8) | FLAG_NO_CLEAR (32) = 42
        enqueueTagged(SAVER_TAG, SAVER_ID, channelId, title, body, 0, null, 2,
                clickPkg, clickCls, extraTab, 42, 0xFF34D399, "status", false);
    }

    private static void doWarn(String title, String body, String clickPkg, String clickCls, String extraTab) throws Exception {
        Object nm = getNotifManager();
        String channelId = ensureChannel(nm, WARN_CHANNEL, "Thermal Alerts", 4, true);
        // FLAG_AUTO_CANCEL (16) -> swipeable / dismissible alert
        enqueueTagged(WARN_TAG, WARN_ID, channelId, title, body,
                resolveFrameworkWarnIcon(), "android", 1, clickPkg, clickCls, extraTab, 16, 0xFFF85149, "alarm", true);
    }

    private static void doChargeFull(String title, String body, String clickPkg, String clickCls, String extraTab) throws Exception {
        Object nm = getNotifManager();
        String channelId = ensureChannel(nm, CHARGE_ALERT_CHANNEL, "Charging Alerts", 4, true);
        enqueueTagged(FULL_TAG, FULL_ID, channelId, title, body,
                0, null, 3, clickPkg, clickCls, extraTab, 16, 0xFF34D399, "reminder", true);
    }

    private static void doChargeLimit(String title, String body, String clickPkg, String clickCls, String extraTab) throws Exception {
        Object nm = getNotifManager();
        String channelId = ensureChannel(nm, CHARGE_ALERT_CHANNEL, "Charging Alerts", 4, true);
        enqueueTagged(LIMIT_TAG, LIMIT_ID, channelId, title, body,
                0, null, 4, clickPkg, clickCls, extraTab, 16, 0xFF38BDF8, "reminder", true);
    }

    private static void cancelExact(String pkg, String tag, int id) throws Exception {
        if (pkg == null || pkg.isEmpty()) pkg = PKG;
        Object nm = getNotifManager();
        try {
            Method cancel5 = nm.getClass().getMethod("cancelNotificationWithTag",
                    String.class, String.class, String.class, int.class, int.class);
            cancel5.invoke(nm, pkg, pkg, tag, Integer.valueOf(id), Integer.valueOf(0));
            return;
        } catch (NoSuchMethodException ignored) {
        }
        Method cancel4 = nm.getClass().getMethod("cancelNotificationWithTag",
                String.class, String.class, int.class, int.class);
        cancel4.invoke(nm, pkg, tag, Integer.valueOf(id), Integer.valueOf(0));
    }

    private static void cancelTagged(String tag, int id) throws Exception {
        cancelExact(PKG, tag, id);
    }

    public static void main(String[] args) throws Exception {
        if (args.length < 1) {
            System.err.println("Usage: FlowNotify <post|saver|warn <title> <body> [clickPkg] [clickCls] [tab]|clear|clear_saver|clear_warn|cancel_exact <pkg> <tag> <id>>");
            System.exit(1);
        }
        if ("clear".equals(args[0])) {
            cancelTagged(TAG, NOTIF_ID);
            return;
        }
        if ("clear_saver".equals(args[0])) {
            cancelTagged(SAVER_TAG, SAVER_ID);
            return;
        }
        if ("clear_warn".equals(args[0])) {
            cancelTagged(WARN_TAG, WARN_ID);
            return;
        }
        if ("clear_charge_full".equals(args[0])) {
            cancelTagged(FULL_TAG, FULL_ID);
            return;
        }
        if ("clear_charge_limit".equals(args[0])) {
            cancelTagged(LIMIT_TAG, LIMIT_ID);
            return;
        }
        if ("clear_charge_alerts".equals(args[0])) {
            cancelTagged(FULL_TAG, FULL_ID);
            cancelTagged(LIMIT_TAG, LIMIT_ID);
            return;
        }
        if ("cancel_exact".equals(args[0]) && args.length >= 4) {
            cancelExact(args[1], args[2], Integer.parseInt(args[3]));
            return;
        }
        if ("post".equals(args[0]) && args.length >= 3) {
            String clickPkg = (args.length >= 4) ? normalizeArg(args[3]) : "";
            String clickCls = (args.length >= 5) ? normalizeArg(args[4]) : "";
            String extraTab = (args.length >= 6) ? normalizeArg(args[5]) : "";
            doPost(args[1], args[2], clickPkg, clickCls, extraTab);
            return;
        }
        if ("saver".equals(args[0]) && args.length >= 3) {
            String clickPkg = (args.length >= 4) ? normalizeArg(args[3]) : "";
            String clickCls = (args.length >= 5) ? normalizeArg(args[4]) : "";
            String extraTab = (args.length >= 6) ? normalizeArg(args[5]) : "";
            doSaver(args[1], args[2], clickPkg, clickCls, extraTab);
            return;
        }
        if ("warn".equals(args[0]) && args.length >= 3) {
            String clickPkg = (args.length >= 4) ? normalizeArg(args[3]) : "";
            String clickCls = (args.length >= 5) ? normalizeArg(args[4]) : "";
            String extraTab = (args.length >= 6) ? normalizeArg(args[5]) : "";
            doWarn(args[1], args[2], clickPkg, clickCls, extraTab);
            return;
        }
        if ("charge_full".equals(args[0]) && args.length >= 3) {
            String clickPkg = (args.length >= 4) ? normalizeArg(args[3]) : "";
            String clickCls = (args.length >= 5) ? normalizeArg(args[4]) : "";
            String extraTab = (args.length >= 6) ? normalizeArg(args[5]) : "";
            doChargeFull(args[1], args[2], clickPkg, clickCls, extraTab);
            return;
        }
        if ("charge_limit".equals(args[0]) && args.length >= 3) {
            String clickPkg = (args.length >= 4) ? normalizeArg(args[3]) : "";
            String clickCls = (args.length >= 5) ? normalizeArg(args[4]) : "";
            String extraTab = (args.length >= 6) ? normalizeArg(args[5]) : "";
            doChargeLimit(args[1], args[2], clickPkg, clickCls, extraTab);
            return;
        }
        System.err.println("Invalid args");
        System.exit(1);
    }
}
