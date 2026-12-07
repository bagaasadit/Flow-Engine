package com.flow.monitor.ui;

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
            setTileSubtitleSafe(tile, "Direct USB");
        } else if (active) {
            setTileSubtitleSafe(tile, "Armed");
        } else if ("bypass".equals(cs) && usb) {
            setTileSubtitleSafe(tile, "Game Auto");
        } else if ("thermal_cooldown".equals(cs) && usb) {
            setTileSubtitleSafe(tile, "Thermal Guard");
        } else if ("limit_reached".equals(cs) && usb) {
            setTileSubtitleSafe(tile, "Limit Reached");
        } else if (usb) {
            setTileSubtitleSafe(tile, "Charging");
        } else {
            setTileSubtitleSafe(tile, "Off");
        }
    }
}
