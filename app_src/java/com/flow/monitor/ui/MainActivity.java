package com.flow.monitor.ui;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.util.Base64;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.webkit.JavascriptInterface;
import android.webkit.MimeTypeMap;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.net.URLEncoder;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class MainActivity extends Activity {
    private static final ExecutorService API_POOL = Executors.newFixedThreadPool(6);
    private WebView mWebView;
    private String mPendingRoute = "";
    private int mInsetTopDp = 0;
    private int mInsetBotDp = 0;
    private boolean mPageReady = false;
    private boolean mLightTheme = false;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        applyBarTheme(false);

        mPendingRoute = FlowIpcClient.resolveRouteFromIntent(getIntent());

        mWebView = new WebView(this);
        mWebView.setLayoutParams(new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        mWebView.setBackgroundColor(0xFF0B0E14);
        mWebView.setOverScrollMode(View.OVER_SCROLL_NEVER);

        WebSettings ws = mWebView.getSettings();
        ws.setJavaScriptEnabled(true);
        ws.setDomStorageEnabled(true);
        ws.setAllowFileAccess(true);
        ws.setAllowFileAccessFromFileURLs(true);
        ws.setAllowUniversalAccessFromFileURLs(false);
        ws.setBuiltInZoomControls(false);
        ws.setDisplayZoomControls(false);
        ws.setCacheMode(WebSettings.LOAD_NO_CACHE);

        mWebView.setOnApplyWindowInsetsListener(new View.OnApplyWindowInsetsListener() {
            @Override
            public WindowInsets onApplyWindowInsets(View v, WindowInsets insets) {
                float density = getResources().getDisplayMetrics().density;
                if (density <= 0.0f) density = 1.0f;
                int topPx = insets.getSystemWindowInsetTop();
                int botPx = insets.getSystemWindowInsetBottom();
                mInsetTopDp = Math.round(topPx / density);
                mInsetBotDp = Math.round(botPx / density);
                pushInsetsToJs();
                return insets;
            }
        });

        mWebView.setWebChromeClient(new WebChromeClient());
        mWebView.setWebViewClient(new WebViewClient() {
            @Override
            public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
                if (request != null && request.getUrl() != null) {
                    Uri u = request.getUrl();
                    if ("https".equalsIgnoreCase(u.getScheme()) && "flow-icon.local".equalsIgnoreCase(u.getHost())) {
                        String p = u.getPath();
                        if (p != null && p.startsWith("/icon/") && p.endsWith(".png")) {
                            String pkg = p.substring(6, p.length() - 4);
                            if (isSafePkgName(pkg)) {
                                return buildMediaResponse("/api/app/icon?pkg=" + pkg, "image/png");
                            }
                        } else if ("/thumb".equals(p) || "/apk-icon".equals(p)) {
                            String rawPath = u.getQueryParameter("path");
                            if (rawPath != null && rawPath.length() > 0 && !rawPath.contains("..")) {
                                try {
                                    String enc = URLEncoder.encode(rawPath, "UTF-8");
                                    boolean isApk = "/apk-icon".equals(p);
                                    String ep = "/api/files/thumb?" + (isApk ? "apk=1&" : "") + "path=" + enc;
                                    return buildMediaResponse(ep, isApk ? "image/png" : "image/jpeg");
                                } catch (Exception ignored) {
                                }
                            }
                        }
                    }
                }
                return super.shouldInterceptRequest(view, request);
            }

            @Override
            public boolean shouldOverrideUrlLoading(WebView view, String url) {
                if (url != null && url.startsWith("file:///android_asset/")) {
                    return false;
                }
                openExternalUrl(url);
                return true;
            }

            @Override
            public void onPageFinished(WebView view, String url) {
                super.onPageFinished(view, url);
                mPageReady = true;
                pushInsetsToJs();
                if (mPendingRoute != null && mPendingRoute.length() > 0) {
                    final String r = mPendingRoute;
                    mPendingRoute = "";
                    navigateJs(r);
                }
            }
        });

        mWebView.addJavascriptInterface(new FlowBridge(), "FlowNative");
        setContentView(mWebView);
        mWebView.loadUrl("file:///android_asset/webroot/index.html");
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        String route = FlowIpcClient.resolveRouteFromIntent(intent);
        if (route != null && route.length() > 0) {
            if (mPageReady) {
                navigateJs(route);
            } else {
                mPendingRoute = route;
            }
        }
    }

    private void applyBarTheme(final boolean light) {
        mLightTheme = light;
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                Window w = getWindow();
                if (w == null) return;
                w.addFlags(0x80000000); // FLAG_DRAWS_SYSTEM_BAR_BACKGROUNDS
                w.setStatusBarColor(light ? Color.parseColor("#F4F6FA") : Color.parseColor("#0B0E14"));
                w.setNavigationBarColor(light ? Color.parseColor("#FFFFFF") : Color.parseColor("#111722"));
                View decor = w.getDecorView();
                if (decor != null) {
                    int flags = decor.getSystemUiVisibility();
                    // SYSTEM_UI_FLAG_LAYOUT_STABLE | SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                    flags |= 0x0100 | 0x0400 | 0x0200;
                    if (light && Build.VERSION.SDK_INT >= 23) {
                        flags |= 0x2000; // SYSTEM_UI_FLAG_LIGHT_STATUS_BAR
                        if (Build.VERSION.SDK_INT >= 26) {
                            flags |= 0x0010; // SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR
                        }
                    } else {
                        flags &= ~0x2000;
                        flags &= ~0x0010;
                    }
                    decor.setSystemUiVisibility(flags);
                }
                if (mWebView != null) {
                    mWebView.setBackgroundColor(light ? 0xFFF4F6FA : 0xFF0B0E14);
                }
            }
        });
    }

    private void pushInsetsToJs() {
        if (mWebView == null) return;
        final String js = "document.documentElement.style.setProperty('--sat','" + mInsetTopDp + "px');"
                + "document.documentElement.style.setProperty('--sab','" + mInsetBotDp + "px');";
        mWebView.post(new Runnable() {
            @Override
            public void run() {
                mWebView.evaluateJavascript(js, null);
            }
        });
    }

    private void navigateJs(final String route) {
        if (mWebView == null || route == null || route.length() == 0) return;
        final String safe = route.replace("\\", "").replace("'", "");
        mWebView.post(new Runnable() {
            @Override
            public void run() {
                mWebView.evaluateJavascript("if(window.__flowNavigate)window.__flowNavigate('" + safe + "');", null);
            }
        });
    }

    private WebResourceResponse buildMediaResponse(String apiPath, String mimeType) {
        byte[] bytes = FlowIpcClient.requestBytes(getApplicationContext(), apiPath);
        Map<String, String> hdrs = new HashMap<String, String>();
        hdrs.put("Access-Control-Allow-Origin", "*");
        if (bytes != null && bytes.length > 16) {
            hdrs.put("Cache-Control", "public, max-age=86400");
            return new WebResourceResponse(mimeType, null, 200, "OK", hdrs,
                    new ByteArrayInputStream(bytes));
        }
        return new WebResourceResponse("text/plain", "utf-8", 404, "Not Found", hdrs,
                new ByteArrayInputStream(new byte[0]));
    }

    private void resolveJsCallback(final String cbId, final String json) {
        String b64;
        try {
            b64 = Base64.encodeToString(json.getBytes("UTF-8"), Base64.NO_WRAP);
        } catch (Exception e) {
            b64 = Base64.encodeToString("{\"ok\":false,\"err\":\"encode\"}".getBytes(), Base64.NO_WRAP);
        }
        final String safeId = (cbId != null) ? cbId.replace("'", "") : "";
        final String safeB64 = b64;
        final WebView wv = mWebView;
        if (wv != null) {
            wv.post(new Runnable() {
                @Override
                public void run() {
                    if (mWebView != null) {
                        mWebView.evaluateJavascript(
                                "if(window.__flowNativeResolve)window.__flowNativeResolve('" + safeId + "','" + safeB64 + "');",
                                null);
                    }
                }
            });
        }
    }

    private static boolean isSafePkgName(String pkg) {
        if (pkg == null || pkg.length() < 3 || pkg.length() > 140 || pkg.contains("..")) {
            return false;
        }
        boolean hasDot = false;
        for (int i = 0; i < pkg.length(); i++) {
            char c = pkg.charAt(i);
            if (c == '.') {
                hasDot = true;
            } else if (!Character.isLetterOrDigit(c) && c != '_') {
                return false;
            }
        }
        return hasDot;
    }

    private void openExternalUrl(String url) {
        if (url == null || (!url.startsWith("https://") && !url.startsWith("http://"))) return;
        try {
            Intent i = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
            i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(i);
        } catch (Exception ignored) {
        }
    }

    @Override
    public void onBackPressed() {
        if (mWebView != null && mPageReady) {
            mWebView.evaluateJavascript("window.__flowHandleBack ? window.__flowHandleBack() : 'exit'",
                    new ValueCallback<String>() {
                        @Override
                        public void onReceiveValue(String value) {
                            if (value == null || value.indexOf("exit") >= 0) {
                                MainActivity.super.onBackPressed();
                            }
                        }
                    });
            return;
        }
        super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        if (mWebView != null) {
            mWebView.removeJavascriptInterface("FlowNative");
            mWebView.destroy();
            mWebView = null;
        }
        super.onDestroy();
    }

    public final class FlowBridge {
        @JavascriptInterface
        public void callApi(final String cbId, final String method, final String path, final String bodyJson) {
            API_POOL.execute(new Runnable() {
                @Override
                public void run() {
                    String json = FlowIpcClient.request(getApplicationContext(), method, path, bodyJson);
                    resolveJsCallback(cbId, json);
                }
            });
        }

        @JavascriptInterface
        public void openFile(final String cbId, final String filePath, final String mimeType) {
            API_POOL.execute(new Runnable() {
                @Override
                public void run() {
                    if (filePath == null || filePath.length() == 0 || filePath.contains("..")) {
                        resolveJsCallback(cbId, "{\"ok\":false,\"err\":\"invalid_path\"}");
                        return;
                    }
                    File openDir = new File(getCacheDir(), "open");
                    if (!openDir.exists()) openDir.mkdirs();
                    File[] old = openDir.listFiles();
                    if (old != null && old.length > 8) {
                        Arrays.sort(old, new Comparator<File>() {
                            @Override
                            public int compare(File a, File b) {
                                return Long.compare(a.lastModified(), b.lastModified());
                            }
                        });
                        long cutoff = System.currentTimeMillis() - 1800000L;
                        for (int i = 0; i < old.length; i++) {
                            if (i < old.length - 8 || old[i].lastModified() < cutoff) {
                                old[i].delete();
                            }
                        }
                    }

                    int slash = filePath.lastIndexOf('/');
                    String rawBase = (slash >= 0 && slash + 1 < filePath.length()) ? filePath.substring(slash + 1) : "file";
                    String safeBase = rawBase.replaceAll("[^a-zA-Z0-9._-]", "_");
                    if (safeBase.length() == 0 || ".".equals(safeBase) || "..".equals(safeBase)) safeBase = "file";
                    if (safeBase.length() > 96) safeBase = safeBase.substring(safeBase.length() - 96);
                    File dest = new File(openDir, safeBase);
                    if (dest.exists()) dest.delete();

                    String enc;
                    try {
                        enc = URLEncoder.encode(filePath, "UTF-8");
                    } catch (Exception e) {
                        resolveJsCallback(cbId, "{\"ok\":false,\"err\":\"encode_failed\"}");
                        return;
                    }
                    if (!FlowIpcClient.downloadToFile(getApplicationContext(), "/api/files/raw?path=" + enc, dest)) {
                        resolveJsCallback(cbId, "{\"ok\":false,\"err\":\"download_failed\"}");
                        return;
                    }

                    String mime = (mimeType != null && mimeType.length() > 0) ? mimeType : "";
                    if (mime.length() == 0) {
                        int dot = safeBase.lastIndexOf('.');
                        if (dot >= 0 && dot + 1 < safeBase.length()) {
                            String ext = safeBase.substring(dot + 1).toLowerCase(Locale.US);
                            String m = MimeTypeMap.getSingleton().getMimeTypeFromExtension(ext);
                            if (m != null) mime = m;
                        }
                    }
                    if (mime.length() == 0) mime = "*/*";

                    final Uri uri = Uri.parse("content://" + FlowFileProvider.AUTHORITY + "/" + Uri.encode(safeBase));
                    final String finalMime = mime;
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            try {
                                Intent i = new Intent(Intent.ACTION_VIEW);
                                i.setDataAndType(uri, finalMime);
                                i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
                                startActivity(i);
                                resolveJsCallback(cbId, "{\"ok\":true}");
                            } catch (Exception e) {
                                try {
                                    Intent fb = new Intent(Intent.ACTION_VIEW);
                                    fb.setDataAndType(uri, "*/*");
                                    fb.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
                                    startActivity(fb);
                                    resolveJsCallback(cbId, "{\"ok\":true}");
                                } catch (Exception e2) {
                                    resolveJsCallback(cbId, "{\"ok\":false,\"err\":\"no_viewer_app\"}");
                                }
                            }
                        }
                    });
                }
            });
        }

        @JavascriptInterface
        public String getInitialTab() {
            return (mPendingRoute != null) ? mPendingRoute : "";
        }

        @JavascriptInterface
        public void setThemeColors(final boolean isLight) {
            if (isLight != mLightTheme) {
                applyBarTheme(isLight);
            }
        }

        @JavascriptInterface
        public void openUrl(final String url) {
            openExternalUrl(url);
        }

        @JavascriptInterface
        public boolean copyText(final String text) {
            try {
                ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
                if (cm != null && text != null) {
                    cm.setPrimaryClip(ClipData.newPlainText("Flow Engine", text));
                    return true;
                }
            } catch (Exception ignored) {
            }
            return false;
        }
    }
}
