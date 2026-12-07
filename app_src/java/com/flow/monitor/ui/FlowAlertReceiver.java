package com.flow.monitor.ui;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.media.AudioAttributes;
import android.media.RingtoneManager;
import android.net.Uri;
import android.os.Build;

/**
 * Receives user-facing alert triggers from root daemon / flow_ctl.sh so
 * Charge Limit, Charge Full, and Thermal Alert notifications belong to
 * Flow Engine and are customizable in Android App Notification Settings.
 */
public class FlowAlertReceiver extends BroadcastReceiver {
    private static final String CH_CHARGE = "flow_charge_alert_v2";
    private static final String CH_TEMP = "flow_temp_alert_v2";
    private static final String CH_STATUS = "flow_status_ongoing_v1";

    private static final String TAG_BYPASS = "flow_bypass";
    private static final int ID_BYPASS = 2020;
    private static final String TAG_SAVER = "flow_saver";
    private static final int ID_SAVER = 2022;
    private static final String TAG_FULL = "flow_charge_full";
    private static final int ID_FULL = 2023;
    private static final String TAG_LIMIT = "flow_charge_limit";
    private static final int ID_LIMIT = 2024;
    private static final String TAG_THERM_GUARD = "flow_thermal_guard";
    private static final int ID_THERM_GUARD = 2025;
    private static final String TAG_WARN = "flow_temp_warn";
    private static final int ID_WARN = 2021;

    private static final int FLAG_IMMUTABLE_COMPAT = 0x04000000;

    private static void ensureChannel(NotificationManager nm, String id, String name) {
        if (nm == null || Build.VERSION.SDK_INT < 26) return;
        NotificationChannel existing = nm.getNotificationChannel(id);
        if (existing != null) return;
        NotificationChannel ch = new NotificationChannel(id, name, NotificationManager.IMPORTANCE_HIGH);
        Uri soundUri = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_NOTIFICATION);
        AudioAttributes aa = new AudioAttributes.Builder()
                .setUsage(AudioAttributes.USAGE_NOTIFICATION_EVENT)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                .build();
        ch.setSound(soundUri, aa);
        ch.enableVibration(true);
        ch.setVibrationPattern(new long[]{0L, 220L, 120L, 220L});
        ch.enableLights(true);
        ch.setShowBadge(false);
        nm.createNotificationChannel(ch);
    }

    private static void ensureStatusChannel(NotificationManager nm) {
        if (nm == null || Build.VERSION.SDK_INT < 26) return;
        NotificationChannel existing = nm.getNotificationChannel(CH_STATUS);
        if (existing != null) return;
        NotificationChannel ch = new NotificationChannel(
                CH_STATUS, "Ongoing Power Status", NotificationManager.IMPORTANCE_LOW);
        ch.setSound(null, null);
        ch.enableVibration(false);
        ch.enableLights(false);
        ch.setShowBadge(false);
        nm.createNotificationChannel(ch);
    }

    public static void ensureAllChannels(Context context) {
        if (context == null || Build.VERSION.SDK_INT < 26) return;
        NotificationManager nm = (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
        if (nm == null) return;
        ensureChannel(nm, CH_CHARGE, "Charging Alerts");
        ensureChannel(nm, CH_TEMP, "Thermal Alerts");
        ensureStatusChannel(nm);
    }

    private static PendingIntent buildClickIntent(Context ctx, int reqCode, String tab) {
        Intent i = new Intent(ctx, MainActivity.class);
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TOP | Intent.FLAG_ACTIVITY_SINGLE_TOP);
        if (tab != null && tab.length() > 0) {
            i.putExtra("flow_tab", tab);
        }
        return PendingIntent.getActivity(ctx, reqCode, i, PendingIntent.FLAG_UPDATE_CURRENT | FLAG_IMMUTABLE_COMPAT);
    }

    @Override
    public void onReceive(Context context, Intent intent) {
        if (context == null || intent == null) {
            setResultCode(0);
            return;
        }
        NotificationManager nm = (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
        if (nm == null) {
            setResultCode(0);
            return;
        }

        String kind = intent.getStringExtra("kind");
        if (kind == null) kind = "";

        if ("clear_bypass".equals(kind)) {
            nm.cancel(TAG_BYPASS, ID_BYPASS);
            setResultCode(1);
            return;
        }
        if ("clear_saver".equals(kind)) {
            nm.cancel(TAG_SAVER, ID_SAVER);
            setResultCode(1);
            return;
        }
        if ("clear_full".equals(kind)) {
            nm.cancel(TAG_FULL, ID_FULL);
            setResultCode(1);
            return;
        }
        if ("clear_limit".equals(kind)) {
            nm.cancel(TAG_LIMIT, ID_LIMIT);
            setResultCode(1);
            return;
        }
        if ("clear_thermal_guard".equals(kind)) {
            nm.cancel(TAG_THERM_GUARD, ID_THERM_GUARD);
            setResultCode(1);
            return;
        }
        if ("clear_all".equals(kind)) {
            nm.cancel(TAG_FULL, ID_FULL);
            nm.cancel(TAG_LIMIT, ID_LIMIT);
            nm.cancel(TAG_THERM_GUARD, ID_THERM_GUARD);
            setResultCode(1);
            return;
        }
        if ("clear_warn".equals(kind)) {
            nm.cancel(TAG_WARN, ID_WARN);
            setResultCode(1);
            return;
        }

        boolean isBypass = "bypass".equals(kind);
        boolean isSaver = "saver".equals(kind);
        boolean isThermGuard = "thermal_guard".equals(kind);
        boolean isFull = "charge_full".equals(kind);
        boolean isLimit = "charge_limit".equals(kind);
        boolean isWarn = "temp_warn".equals(kind);
        if (!isBypass && !isSaver && !isThermGuard && !isFull && !isLimit && !isWarn) {
            setResultCode(0);
            return;
        }

        if (Build.VERSION.SDK_INT >= 33) {
            if (context.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != PackageManager.PERMISSION_GRANTED) {
                setResultCode(2);
                return;
            }
        }
        if (!nm.areNotificationsEnabled()) {
            setResultCode(2);
            return;
        }

        String title = intent.getStringExtra("title");
        String body = intent.getStringExtra("body");
        String tab = intent.getStringExtra("tab");
        if (title == null || title.length() == 0) {
            if (isBypass) title = "Bypass Charging Active";
            else if (isSaver) title = "Battery Saver Active";
            else if (isThermGuard) title = "Thermal Charge Guard";
            else if (isWarn) title = "Battery Temperature Warning";
            else if (isFull) title = "Battery Full";
            else title = "Charge Limit Reached";
        }
        if (body == null) body = "";
        if (tab == null || tab.length() == 0) {
            tab = isSaver ? "power:pwr-live" : "power:pwr-charge";
        }

        String chId;
        if (isBypass || isSaver) {
            chId = CH_STATUS;
            ensureStatusChannel(nm);
        } else if (isWarn) {
            chId = CH_TEMP;
            ensureChannel(nm, chId, "Thermal Alerts");
        } else {
            chId = CH_CHARGE;
            ensureChannel(nm, chId, "Charging Alerts");
        }

        String tag;
        int id;
        int iconRes;
        int color;
        String category;
        boolean ongoing = false;
        boolean onlyAlertOnce = false;

        if (isBypass) {
            tag = TAG_BYPASS;
            id = ID_BYPASS;
            iconRes = R.drawable.ic_notif_bypass;
            color = 0xFF38BDF8;
            category = Notification.CATEGORY_SERVICE;
            ongoing = true;
            onlyAlertOnce = true;
        } else if (isSaver) {
            tag = TAG_SAVER;
            id = ID_SAVER;
            iconRes = R.drawable.ic_notif_saver;
            color = 0xFF34D399;
            category = Notification.CATEGORY_SERVICE;
            ongoing = true;
            onlyAlertOnce = true;
        } else if (isThermGuard) {
            tag = TAG_THERM_GUARD;
            id = ID_THERM_GUARD;
            iconRes = R.drawable.ic_notif_thermal_guard;
            color = 0xFFF59E0B;
            category = Notification.CATEGORY_STATUS;
            onlyAlertOnce = true;
        } else if (isWarn) {
            tag = TAG_WARN;
            id = ID_WARN;
            iconRes = android.R.drawable.stat_sys_warning;
            color = 0xFFF85149;
            category = Notification.CATEGORY_ALARM;
        } else if (isFull) {
            tag = TAG_FULL;
            id = ID_FULL;
            iconRes = R.drawable.ic_notif_charge_full;
            color = 0xFF34D399;
            category = Notification.CATEGORY_REMINDER;
        } else {
            tag = TAG_LIMIT;
            id = ID_LIMIT;
            iconRes = R.drawable.ic_notif_charge_limit;
            color = 0xFF38BDF8;
            category = Notification.CATEGORY_REMINDER;
            onlyAlertOnce = true;
        }

        Notification.Builder b = new Notification.Builder(context, chId);
        b.setContentTitle(title)
         .setContentText(body)
         .setStyle(new Notification.BigTextStyle().bigText(body))
         .setSmallIcon(iconRes)
         .setColor(color)
         .setCategory(category)
         .setVisibility(Notification.VISIBILITY_PUBLIC)
         .setOngoing(ongoing)
         .setAutoCancel(!ongoing)
         .setOnlyAlertOnce(onlyAlertOnce)
         .setShowWhen(!ongoing)
         .setContentIntent(buildClickIntent(context, id, tab));
        if (!ongoing) {
            b.setWhen(System.currentTimeMillis());
        }

        nm.notify(tag, id, b.build());
        setResultCode(1);
    }
}
