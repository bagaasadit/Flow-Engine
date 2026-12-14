package com.flow.monitor.ui;

import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.ConnectException;
import java.net.HttpURLConnection;
import java.net.SocketException;
import java.net.URL;

/**
 * Thread-safe loopback IPC client communicating with flow_engined over 127.0.0.1.
 * Reads the per-boot ephemeral port & 256-bit token from app-private files/.flow_ipc.json.
 */
public final class FlowIpcClient {
    private static final Object CFG_LOCK = new Object();
    private static int sPort = 0;
    private static String sToken = "";

    private FlowIpcClient() {
    }

    private static void reloadConfigLocked(Context ctx) {
        sPort = 0;
        sToken = "";
        if (ctx == null) return;
        File f = new File(ctx.getFilesDir(), ".flow_ipc.json");
        if (!f.isFile() || !f.canRead()) return;
        FileInputStream fis = null;
        try {
            fis = new FileInputStream(f);
            byte[] buf = new byte[1024];
            int n = fis.read(buf);
            if (n > 0) {
                String raw = new String(buf, 0, n, "UTF-8");
                JSONObject obj = new JSONObject(raw);
                int p = obj.optInt("port", 0);
                String t = obj.optString("token", "");
                if (p > 0 && t.length() == 64) {
                    sPort = p;
                    sToken = t;
                }
            }
        } catch (Exception ignored) {
        } finally {
            if (fis != null) {
                try {
                    fis.close();
                } catch (Exception ignored) {
                }
            }
        }
    }

    public static String request(Context ctx, String method, String path, String jsonBody) {
        return requestWithRetry(ctx, method, path, jsonBody, false);
    }

    public static byte[] requestBytes(Context ctx, String path) {
        return requestBytesWithRetry(ctx, path, false);
    }

    public static boolean downloadToFile(Context ctx, String path, File outFile) {
        if (outFile == null) return false;
        for (int attempt = 0; attempt < 2; attempt++) {
            boolean retried = (attempt > 0);
            int port;
            String token;
            synchronized (CFG_LOCK) {
                if (sPort <= 0 || sToken.length() != 64 || retried) {
                    reloadConfigLocked(ctx);
                }
                port = sPort;
                token = sToken;
            }
            if (port <= 0 || token.length() != 64) {
                return false;
            }
            HttpURLConnection conn = null;
            FileOutputStream fos = null;
            boolean ok = false;
            boolean willRetry = false;
            try {
                String safePath = (path != null && path.startsWith("/")) ? path : "/api/ping";
                URL url = new URL("http://127.0.0.1:" + port + safePath);
                conn = (HttpURLConnection) url.openConnection();
                conn.setInstanceFollowRedirects(false);
                conn.setRequestMethod("GET");
                conn.setConnectTimeout(2500);
                conn.setReadTimeout(60000);
                conn.setUseCaches(false);
                conn.setRequestProperty("X-Flow-Token", token);

                int code = conn.getResponseCode();
                if (code == 401 && !retried) {
                    willRetry = true;
                    continue;
                }
                if (code != 200) {
                    return false;
                }
                InputStream is = conn.getInputStream();
                if (is == null) return false;
                File parent = outFile.getParentFile();
                if (parent != null && !parent.exists()) parent.mkdirs();
                fos = new FileOutputStream(outFile);
                byte[] buf = new byte[16384];
                int r;
                while ((r = is.read(buf)) != -1) {
                    fos.write(buf, 0, r);
                }
                fos.flush();
                is.close();
                ok = true;
                return true;
            } catch (Exception e) {
                if (!retried && isRetryableNetErr(e)) {
                    willRetry = true;
                    continue;
                }
                return false;
            } finally {
                if (fos != null) {
                    try {
                        fos.close();
                    } catch (Exception ignored) {
                    }
                }
                if (!ok && outFile.exists()) {
                    outFile.delete();
                }
                if (conn != null) {
                    try {
                        conn.disconnect();
                    } catch (Exception ignored) {
                    }
                }
                if (!willRetry && !ok) {
                    // Nothing left to retry; loop exits via explicit return above.
                }
            }
        }
        return false;
    }

    private static boolean isRetryableNetErr(Exception e) {
        return (e instanceof ConnectException)
                || (e instanceof SocketException)
                || (e instanceof EOFException);
    }

    private static byte[] requestBytesWithRetry(Context ctx, String path, boolean retriedArg) {
        final int maxBytes = 16 * 1024 * 1024;
        for (int attempt = 0; attempt < 2; attempt++) {
            boolean retried = retriedArg || (attempt > 0);
            int port;
            String token;
            synchronized (CFG_LOCK) {
                if (sPort <= 0 || sToken.length() != 64 || retried) {
                    reloadConfigLocked(ctx);
                }
                port = sPort;
                token = sToken;
            }
            if (port <= 0 || token.length() != 64) {
                return null;
            }

            HttpURLConnection conn = null;
            try {
                String safePath = (path != null && path.startsWith("/")) ? path : "/api/ping";
                URL url = new URL("http://127.0.0.1:" + port + safePath);
                conn = (HttpURLConnection) url.openConnection();
                conn.setInstanceFollowRedirects(false);
                conn.setRequestMethod("GET");
                conn.setConnectTimeout(2500);
                conn.setReadTimeout(15000);
                conn.setUseCaches(false);
                conn.setRequestProperty("X-Flow-Token", token);

                int code = conn.getResponseCode();
                if (code == 401 && !retried) {
                    continue;
                }
                if (code != 200) {
                    return null;
                }
                InputStream is = conn.getInputStream();
                if (is == null) return null;
                ByteArrayOutputStream baos = new ByteArrayOutputStream(4096);
                byte[] tmp = new byte[4096];
                int total = 0;
                int r;
                while ((r = is.read(tmp)) != -1) {
                    if (total + r > maxBytes) {
                        is.close();
                        return null;
                    }
                    baos.write(tmp, 0, r);
                    total += r;
                }
                is.close();
                byte[] data = baos.toByteArray();
                return (data.length > 0) ? data : null;
            } catch (Exception e) {
                if (!retried && isRetryableNetErr(e)) {
                    continue;
                }
                return null;
            } finally {
                if (conn != null) {
                    try {
                        conn.disconnect();
                    } catch (Exception ignored) {
                    }
                }
            }
        }
        return null;
    }

    private static String requestWithRetry(Context ctx, String method, String path, String jsonBody, boolean retriedArg) {
        final int maxBytes = 16 * 1024 * 1024;
        final boolean allowNetRetry = "GET".equalsIgnoreCase(method);
        Exception lastErr = null;
        for (int attempt = 0; attempt < 2; attempt++) {
            boolean retried = retriedArg || (attempt > 0);
            int port;
            String token;
            synchronized (CFG_LOCK) {
                if (sPort <= 0 || sToken.length() != 64 || retried) {
                    reloadConfigLocked(ctx);
                }
                port = sPort;
                token = sToken;
            }
            if (port <= 0 || token.length() != 64) {
                return "{\"ok\":false,\"err\":\"ipc_not_ready\"}";
            }

            HttpURLConnection conn = null;
            try {
                String safePath = (path != null && path.startsWith("/")) ? path : "/api/ping";
                URL url = new URL("http://127.0.0.1:" + port + safePath);
                conn = (HttpURLConnection) url.openConnection();
                conn.setInstanceFollowRedirects(false);
                conn.setRequestMethod(method != null ? method : "GET");
                conn.setConnectTimeout(2500);
                int readTimeout = 20000;
                if (safePath.startsWith("/api/clean/") || safePath.indexOf("/api/ctl") >= 0) {
                    readTimeout = 125000;
                } else if (safePath.indexOf("/api/files/op") >= 0) {
                    readTimeout = 95000;
                } else if (safePath.startsWith("/api/storage/")
                        || safePath.startsWith("/api/appctrl/")
                        || safePath.startsWith("/api/files/list")
                        || safePath.startsWith("/api/hib/")
                        || safePath.startsWith("/api/apps")
                        || safePath.startsWith("/api/game/")
                        || safePath.startsWith("/api/doze/")
                        || safePath.indexOf("/api/battery_details") >= 0
                        || safePath.indexOf("/api/app/meta") >= 0
                        || safePath.indexOf("/api/firewall/") >= 0
                        || safePath.indexOf("/api/adblock/") >= 0) {
                    readTimeout = 45000;
                }
                conn.setReadTimeout(readTimeout);
                conn.setUseCaches(false);
                conn.setRequestProperty("X-Flow-Token", token);

                if (jsonBody != null && jsonBody.length() > 0 && "POST".equalsIgnoreCase(method)) {
                    conn.setDoOutput(true);
                    conn.setRequestProperty("Content-Type", "application/json; charset=utf-8");
                    byte[] outBytes = jsonBody.getBytes("UTF-8");
                    conn.setFixedLengthStreamingMode(outBytes.length);
                    OutputStream os = conn.getOutputStream();
                    os.write(outBytes);
                    os.flush();
                    os.close();
                }

                int code = conn.getResponseCode();
                if (code == 401 && !retried) {
                    continue;
                }

                InputStream is = (code >= 400) ? conn.getErrorStream() : conn.getInputStream();
                if (is == null) {
                    return "{\"ok\":false,\"err\":\"empty_response\",\"http\":" + code + "}";
                }
                ByteArrayOutputStream baos = new ByteArrayOutputStream();
                byte[] tmp = new byte[4096];
                int total = 0;
                int r;
                while ((r = is.read(tmp)) != -1) {
                    if (total + r > maxBytes) {
                        is.close();
                        return "{\"ok\":false,\"err\":\"response_too_large\"}";
                    }
                    baos.write(tmp, 0, r);
                    total += r;
                }
                is.close();
                return new String(baos.toByteArray(), "UTF-8");
            } catch (Exception e) {
                lastErr = e;
                if (!retried && allowNetRetry && isRetryableNetErr(e)) {
                    continue;
                }
                break;
            } finally {
                if (conn != null) {
                    try {
                        conn.disconnect();
                    } catch (Exception ignored) {
                    }
                }
            }
        }
        try {
            JSONObject err = new JSONObject();
            err.put("ok", false);
            err.put("err", "ipc_io");
            err.put("msg", (lastErr != null && lastErr.getMessage() != null) ? lastErr.getMessage() : "connect_failed");
            return err.toString();
        } catch (Exception ignored) {
            return "{\"ok\":false,\"err\":\"ipc_io\",\"msg\":\"connect_failed\"}";
        }
    }

    public static String resolveRouteFromIntent(Intent intent) {
        if (intent == null) return "";
        String directTab = intent.getStringExtra("flow_tab");
        if (directTab != null && directTab.length() > 0) {
            return directTab;
        }
        try {
            ComponentName cn = (ComponentName) intent.getParcelableExtra("android.intent.extra.COMPONENT_NAME");
            if (cn != null) {
                String cls = cn.getClassName();
                if (cls.endsWith("BypassTileService")) return "power:pwr-charge";
                if (cls.endsWith("SaverTileService")) return "power:pwr-live";
                if (cls.endsWith("PhysicsTileService")) return "system:sys-tweaks";
                if (cls.endsWith("HibernatorTileService") || cls.endsWith("HibernateNowTileService")) return "system:sys-hib";
                if (cls.endsWith("GameBoosterTileService")) return "perf:perf-gb";
            }
        } catch (Exception ignored) {
        }
        return "";
    }
}
