package com.flow.monitor.ui;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.widget.Toast;
import org.json.JSONObject;

import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * Headless 1-tap homescreen shortcut activity that hibernates listed apps in the background.
 */
public class HibernateShortcutActivity extends Activity {
    private static final ExecutorService EXEC = Executors.newSingleThreadExecutor();
    private static final AtomicBoolean BUSY = new AtomicBoolean(false);
    private static final Handler MAIN = new Handler(Looper.getMainLooper());

    private static void toast(final Context ctx, final String msg) {
        MAIN.post(new Runnable() {
            @Override
            public void run() {
                Toast.makeText(ctx, msg, Toast.LENGTH_SHORT).show();
            }
        });
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        final Context appCtx = getApplicationContext();
        if (BUSY.compareAndSet(false, true)) {
            try {
                EXEC.execute(new Runnable() {
                    @Override
                    public void run() {
                        String msg = "Flow: Service offline";
                        try {
                            String raw = FlowIpcClient.request(appCtx, "POST", "/api/hib/now", "{\"mode\":\"auto\"}");
                            JSONObject obj = new JSONObject(raw);
                            if (obj.optBoolean("ok", false)) {
                                int hib = obj.optInt("hibernated", 0);
                                int total = obj.optInt("total_listed", 0);
                                if (total <= 0) {
                                    msg = "Flow: No apps in Hibernator list";
                                } else if (hib > 0) {
                                    msg = "Flow: Hibernated " + hib + " app(s)";
                                } else {
                                    msg = "Flow: All listed apps idle";
                                }
                            }
                        } catch (Exception ignored) {
                        } finally {
                            BUSY.set(false);
                        }
                        toast(appCtx, msg);
                    }
                });
            } catch (Throwable t) {
                BUSY.set(false);
                toast(appCtx, "Flow: Hibernator failed");
            }
        }
        finish();
        overridePendingTransition(0, 0);
    }
}
