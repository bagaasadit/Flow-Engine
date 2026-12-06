package com.flow.monitor.ui;

import android.service.quicksettings.Tile;
import org.json.JSONObject;

public class GameBoosterTileService extends BaseFlowTileService {
    @Override
    protected String getTileKey() {
        return "game";
    }

    @Override
    protected void renderFromState(Tile tile, JSONObject s) {
        boolean en = s.optBoolean("game_booster_enabled", false);
        boolean active = s.optBoolean("game_active", false);
        String lvl = s.optString("game_mode_level", "balanced_plus");
        tile.setState(en ? Tile.STATE_ACTIVE : Tile.STATE_INACTIVE);
        String lbl = "competitive".equals(lvl) ? "Competitive"
                : ("lite".equals(lvl) ? "Lite" : "Balanced+");
        if (active) {
            setTileSubtitleSafe(tile, "Boosting • " + lbl);
        } else if (en) {
            setTileSubtitleSafe(tile, "Armed • " + lbl);
        } else {
            setTileSubtitleSafe(tile, "Off");
        }
    }
}
