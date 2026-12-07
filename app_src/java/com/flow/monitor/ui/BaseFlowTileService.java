package com.flow.monitor.ui;

import android.content.SharedPreferences;
import android.os.Build;
import android.service.quicksettings.Tile;
import android.service.quicksettings.TileService;
import org.json.JSONObject;

import java.lang.reflect.Method;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * Shared base class for all on-demand Flow Engine Quick Settings tiles.
 * Binds only when QS panel is open (0% CPU & 0 RAM when closed).
 */
public abstract class BaseFlowTileService extends TileService {
    protected static final ExecutorService QS_EXEC = Executors.newFixedThreadPool(3);
    private final AtomicBoolean mBusy = new AtomicBoolean(false);
    private static final String PREFS_NAME = "flow_qs_prefs";
    private static final long QS_CACHE_TTL_MS = 800L;
    private static final Object sQsLock = new Object();
    private static String sCachedQsRaw = null;
    private static long sCachedQsTs = 0L;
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

    private String fetchQsStateCached(boolean force) {
        long now = System.currentTimeMillis();
        synchronized (sQsLock) {
            if (!force && sCachedQsRaw != null && (now - sCachedQsTs) < QS_CACHE_TTL_MS) {
                return sCachedQsRaw;
            }
        }
        String raw = FlowIpcClient.request(getApplicationContext(), "GET", "/api/qs/state", null);
        if (raw != null && raw.length() > 2) {
            try {
                if (new JSONObject(raw).optBoolean("ok", false)) {
                    synchronized (sQsLock) {
                        sCachedQsRaw = raw;
                        sCachedQsTs = System.currentTimeMillis();
                    }
                }
            } catch (Exception ignored) {
            }
        }
        return raw;
    }

    private void revertTileState(int prevState) {
        Tile tile = getQsTile();
        if (tile != null) {
            tile.setState(prevState);
            tile.updateTile();
        }
    }

    @Override
    public void onStartListening() {
        super.onStartListening();
        QS_EXEC.execute(new Runnable() {
            @Override
            public void run() {
                String raw = fetchQsStateCached(false);
                try {
                    JSONObject obj = new JSONObject(raw);
                    if (!obj.optBoolean("ok", false)) {
                        Tile tile = getQsTile();
                        if (tile != null) {
                            tile.setState(Tile.STATE_INACTIVE);
                            setTileSubtitleSafe(tile, "Service Offline");
                            tile.updateTile();
                        }
                        return;
                    }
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
                        setTileSubtitleSafe(tile, "Service Offline");
                        tile.updateTile();
                    }
                }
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
                    handleClick();
                }
            });
            return;
        }
        handleClick();
    }

    private void handleClick() {
        Tile curTile = getQsTile();
        if (curTile == null || curTile.getState() == Tile.STATE_UNAVAILABLE) {
            return;
        }
        if (!mBusy.compareAndSet(false, true)) {
            return;
        }
        final int prevState = curTile.getState();
        int nextState = (prevState == Tile.STATE_ACTIVE)
                ? Tile.STATE_INACTIVE : Tile.STATE_ACTIVE;
        curTile.setState(nextState);
        curTile.updateTile();

        synchronized (sQsLock) {
            sCachedQsTs = 0L;
            sCachedQsRaw = null;
        }

        final String key = getTileKey();
        final String pref = getPreferredParam();
        try {
            QS_EXEC.execute(new Runnable() {
                @Override
                public void run() {
                    try {
                        JSONObject req = new JSONObject();
                        req.put("tile", key);
                        if (pref != null && pref.length() > 0) {
                            req.put("preferred", pref);
                        }
                        String togRaw = FlowIpcClient.request(getApplicationContext(), "POST", "/api/qs/toggle", req.toString());
                        JSONObject togObj = new JSONObject(togRaw);
                        if (!togObj.optBoolean("ok", false)) {
                            revertTileState(prevState);
                            return;
                        }
                        // Give daemon main loop a brief tick to apply & sync QS snapshot, then refresh
                        Thread.sleep(60);
                        String raw = fetchQsStateCached(true);
                        JSONObject obj = new JSONObject(raw);
                        Tile tile = getQsTile();
                        if (tile != null) {
                            if (obj.optBoolean("ok", false)) {
                                renderFromState(tile, obj);
                                tile.updateTile();
                            } else {
                                revertTileState(prevState);
                            }
                        }
                    } catch (Exception ignored) {
                        revertTileState(prevState);
                    } finally {
                        mBusy.set(false);
                    }
                }
            });
        } catch (Throwable t) {
            mBusy.set(false);
            revertTileState(prevState);
        }
    }
}
