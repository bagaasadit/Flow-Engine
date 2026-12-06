package com.flow.monitor.ui;

import android.service.quicksettings.Tile;
import org.json.JSONObject;

public class HibernatorTileService extends BaseFlowTileService {
    @Override
    protected String getTileKey() {
        return "hibernator";
    }

    @Override
    protected void renderFromState(Tile tile, JSONObject s) {
        boolean en = s.optBoolean("hibernator_enabled", false);
        int cnt = s.optInt("hib_listed", 0);
        tile.setState(en ? Tile.STATE_ACTIVE : Tile.STATE_INACTIVE);
        setTileSubtitleSafe(tile, cnt + (en ? " apps On" : " apps Off"));
    }
}
