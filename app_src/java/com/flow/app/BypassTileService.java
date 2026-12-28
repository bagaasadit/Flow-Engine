package com.flow.app;

import android.service.quicksettings.Tile;
import org.json.JSONObject;

public class BypassTileService extends BaseFlowTileService {
    @Override
    protected String getTileKey() {
        return "bypass";
    }

    @Override
    protected void renderFromState(Tile tile, JSONObject s) {
        if (!s.optBoolean("bypass_supported", true)) {
            tile.setState(Tile.STATE_UNAVAILABLE);
            setTileSubtitleSafe(tile, "Unsupported");
            return;
        }
        boolean active = s.optBoolean("bypass_charging", false);
        boolean usb = s.optBoolean("usb_online", false);
        String cs = s.optString("charge_state", "discharging");
        tile.setState(active ? Tile.STATE_ACTIVE : Tile.STATE_INACTIVE);
        if (active && usb) {
            setTileSubtitleSafe(tile, "USB power");
        } else if (active) {
            setTileSubtitleSafe(tile, "Ready");
        } else if ("bypass".equals(cs) && usb) {
            setTileSubtitleSafe(tile, "Gaming");
        } else if ("thermal_cooldown".equals(cs) && usb) {
            setTileSubtitleSafe(tile, "Temp limit");
        } else if ("limit_reached".equals(cs) && usb) {
            setTileSubtitleSafe(tile, "Limit active");
        } else if (usb) {
            setTileSubtitleSafe(tile, "Charging");
        } else {
            setTileSubtitleSafe(tile, "Off");
        }
    }
}
