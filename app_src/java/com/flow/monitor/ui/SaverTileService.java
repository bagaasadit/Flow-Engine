package com.flow.monitor.ui;

import android.service.quicksettings.Tile;
import org.json.JSONObject;

public class SaverTileService extends BaseFlowTileService {
    @Override
    protected String getTileKey() {
        return "saver";
    }

    @Override
    protected void renderFromState(Tile tile, JSONObject s) {
        boolean enabled = s.optBoolean("battery_saver_enabled", false);
        boolean active = s.optBoolean("saver_active", false);
        String lvl = s.optString("battery_saver_level", "daily");
        boolean sleep = s.optBoolean("auto_sleep_active", false);
        tile.setState((enabled || active) ? Tile.STATE_ACTIVE : Tile.STATE_INACTIVE);
        if (sleep) {
            setTileSubtitleSafe(tile, "Auto-Sleep");
        } else if (enabled || active) {
            setTileSubtitleSafe(tile, "extreme".equals(lvl) ? "Extreme" : "Daily");
        } else {
            setTileSubtitleSafe(tile, "Off");
        }
    }
}
