package com.flow.monitor.ui;

import android.content.SharedPreferences;
import android.os.Build;
import android.service.quicksettings.Tile;
import android.service.quicksettings.TileService;
import org.json.JSONObject;

import java.lang.reflect.Method;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * Shared base class for all on-demand Flow Engine Quick Settings tiles.
 * Binds only when QS panel is open (0% CPU & 0 RAM when closed).
 */
public abstract class BaseFlowTileService extends TileService {
    protected static final ExecutorService QS_EXEC = Executors.newSingleThreadExecutor();
    private static final String PREFS_NAME = "flow_qs_prefs";
    private static Method sSetSubtitleMethod = null;
    private static boolean sCheckedSubtitle = false;

    protected abstract String getTileKey();

    protected abstract void renderFromState(Tile tile, JSONObject state);

    protected String getPreferredParam() {
        return "";
    }

    protected SharedPreferences getPrefs() {
        return getSharedPreferences(PREFS_NAME, MODE_PRIVATE);
    }

    protected static void setTileSubtitleSafe(Tile tile, String subtitle) {
        if (tile == null || Build.VERSION.SDK_INT < 29) return;
        try {
            if (!sCheckedSubtitle) {
                sCheckedSubtitle = true;
                sSetSubtitleMethod = Tile.class.getMethod("setSubtitle", CharSequence.class);
            }
            if (sSetSubtitleMethod != null) {
                sSetSubtitleMethod.invoke(tile, subtitle);
            }
        } catch (Throwable ignored) {
        }
    }

    @Override
    public void onStartListening() {
        super.onStartListening();
        QS_EXEC.execute(new Runnable() {
            @Override
            public void run() {
                String raw = FlowIpcClient.request(getApplicationContext(), "GET", "/api/qs/state", null);
                try {
                    JSONObject obj = new JSONObject(raw);
                    if (!obj.optBoolean("ok", false)) return;
                    if (obj.has("scroll_mode")) {
                        String sm = obj.optString("scroll_mode", "stock");
                        if (!"stock".equals(sm) && sm.length() > 0) {
                            getPrefs().edit().putString("pref_physics", sm).apply();
                        }
                    }
                    Tile tile = getQsTile();
                    if (tile != null) {
                        renderFromState(tile, obj);
                        tile.updateTile();
                    }
                } catch (Exception ignored) {
                    Tile tile = getQsTile();
                    if (tile != null) {
                        tile.setState(Tile.STATE_INACTIVE);
                        setTileSubtitleSafe(tile, "Waiting Daemon");
                        tile.updateTile();
                    }
                }
            }
        });
    }

    @Override
    public void onClick() {
        super.onClick();
        Tile curTile = getQsTile();
        if (curTile != null) {
            int nextState = (curTile.getState() == Tile.STATE_ACTIVE)
                    ? Tile.STATE_INACTIVE : Tile.STATE_ACTIVE;
            curTile.setState(nextState);
            curTile.updateTile();
        }
        final String key = getTileKey();
        final String pref = getPreferredParam();
        QS_EXEC.execute(new Runnable() {
            @Override
            public void run() {
                try {
                    JSONObject req = new JSONObject();
                    req.put("tile", key);
                    if (pref != null && pref.length() > 0) {
                        req.put("preferred", pref);
                    }
                    FlowIpcClient.request(getApplicationContext(), "POST", "/api/qs/toggle", req.toString());
                    // Give daemon main loop a brief tick to apply & sync QS snapshot, then refresh
                    Thread.sleep(60);
                    String raw = FlowIpcClient.request(getApplicationContext(), "GET", "/api/qs/state", null);
                    JSONObject obj = new JSONObject(raw);
                    Tile tile = getQsTile();
                    if (tile != null && obj.optBoolean("ok", false)) {
                        renderFromState(tile, obj);
                        tile.updateTile();
                    }
                } catch (Exception ignored) {
                }
            }
        });
    }
}
