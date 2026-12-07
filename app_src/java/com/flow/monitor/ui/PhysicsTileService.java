package com.flow.monitor.ui;

import android.service.quicksettings.Tile;
import org.json.JSONObject;

public class PhysicsTileService extends BaseFlowTileService {
    @Override
    protected String getTileKey() {
        return "physics";
    }

    @Override
    protected String getPreferredParam() {
        return getPrefs().getString("pref_physics", "silky");
    }

    @Override
    protected void renderFromState(Tile tile, JSONObject s) {
        String sm = s.optString("scroll_mode", "stock");
        boolean active = !"stock".equals(sm);
        tile.setState(active ? Tile.STATE_ACTIVE : Tile.STATE_INACTIVE);
        if ("long_glide".equals(sm)) {
            setTileSubtitleSafe(tile, "Ultra");
        } else if ("smooth".equals(sm)) {
            setTileSubtitleSafe(tile, "Fluid");
        } else if ("silky".equals(sm)) {
            setTileSubtitleSafe(tile, "Silky");
        } else if ("snappy".equals(sm)) {
            setTileSubtitleSafe(tile, "Crisp");
        } else {
            setTileSubtitleSafe(tile, "Stock");
        }
    }
}
