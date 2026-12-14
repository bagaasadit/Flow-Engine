package com.flow.monitor.ui;

import android.content.Context;
import android.os.Handler;
import android.os.Looper;
import android.service.quicksettings.Tile;
import android.service.quicksettings.TileService;
import android.widget.Toast;
import org.json.JSONObject;

import java.util.concurrent.atomic.AtomicBoolean;

/**
 * 1-Tap Action Quick Settings Tile that immediately hibernates listed background apps.
 */
public class HibernateNowTileService extends TileService {
    private final AtomicBoolean mBusy = new AtomicBoolean(false);
    private final Handler mMain = new Handler(Looper.getMainLooper());

    private void showToast(final Context ctx, final String msg) {
        mMain.post(new Runnable() {
            @Override
            public void run() {
                Toast.makeText(ctx, msg, Toast.LENGTH_SHORT).show();
            }
        });
    }

    @Override
    public void onStartListening() {
        super.onStartListening();
        BaseFlowTileService.QS_EXEC.execute(new Runnable() {
            @Override
            public void run() {
                String raw = FlowIpcClient.request(getApplicationContext(), "GET", "/api/qs/state", null);
                Tile tile = getQsTile();
                if (tile == null) return;
                try {
                    JSONObject obj = new JSONObject(raw);
                    if (obj.optBoolean("ok", false)) {
                        int cnt = obj.optInt("hib_listed", 0);
                        tile.setState(Tile.STATE_INACTIVE);
                        BaseFlowTileService.setTileSubtitleSafe(tile, cnt + " apps");
                        tile.updateTile();
                        return;
                    }
                } catch (Exception ignored) {
                }
                tile.setState(Tile.STATE_INACTIVE);
                BaseFlowTileService.setTileSubtitleSafe(tile, "Service Offline");
                tile.updateTile();
            }
        });
    }

    @Override
    public void onClick() {
        super.onClick();
        if (isLocked()) {
            unlockAndRun(new Runnable() {
                @Override
                public void run() {
                    triggerNow();
                }
            });
            return;
        }
        triggerNow();
    }

    private void triggerNow() {
        if (!mBusy.compareAndSet(false, true)) {
            return;
        }
        Tile cur = getQsTile();
        if (cur != null) {
            cur.setState(Tile.STATE_ACTIVE);
            BaseFlowTileService.setTileSubtitleSafe(cur, "Hibernating...");
            cur.updateTile();
        }
        final Context appCtx = getApplicationContext();
        try {
            BaseFlowTileService.QS_EXEC.execute(new Runnable() {
                @Override
                public void run() {
                    String subtitle = "Failed";
                    String toastMsg = "Hibernator unavailable";
                    try {
                        String raw = FlowIpcClient.request(appCtx, "POST", "/api/hib/now", "{\"mode\":\"auto\"}");
                        JSONObject obj = new JSONObject(raw);
                        if (obj.optBoolean("ok", false)) {
                            int hib = obj.optInt("hibernated", 0);
                            int total = obj.optInt("total_listed", 0);
                            if (total <= 0) {
                                subtitle = "Empty list";
                                toastMsg = "No apps in Hibernator list";
                            } else if (hib > 0) {
                                subtitle = "Slept " + hib + " app" + (hib == 1 ? "" : "s");
                                toastMsg = "Hibernated " + hib + " app(s)";
                            } else {
                                subtitle = "All idle";
                                toastMsg = "All listed apps idle";
                            }
                        }
                    } catch (Exception ignored) {
                    } finally {
                        mBusy.set(false);
                    }
                    showToast(appCtx, toastMsg);
                    Tile tile = getQsTile();
                    if (tile != null) {
                        tile.setState(Tile.STATE_INACTIVE);
                        BaseFlowTileService.setTileSubtitleSafe(tile, subtitle);
                        tile.updateTile();
                    }
                }
            });
        } catch (Throwable t) {
            mBusy.set(false);
            Tile tile = getQsTile();
            if (tile != null) {
                tile.setState(Tile.STATE_INACTIVE);
                BaseFlowTileService.setTileSubtitleSafe(tile, "Failed");
                tile.updateTile();
            }
        }
    }
}
