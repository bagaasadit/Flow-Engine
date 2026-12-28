package com.flow.app;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ShortcutInfo;
import android.content.pm.ShortcutManager;
import android.graphics.Color;
import android.graphics.drawable.Icon;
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
import java.io.InputStream;
import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Method;
import java.lang.reflect.Proxy;
import java.net.URLEncoder;
import java.util.Arrays;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Semaphore;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

public class MainActivity extends Activity {
    private static final ExecutorService API_POOL = Executors.newFixedThreadPool(6);
    private static final Semaphore MEDIA_SEM = new Semaphore(4);
    private static final AtomicInteger sOpenSeq = new AtomicInteger(0);
    private static final Set<String> sActiveOpenDirs = Collections.synchronizedSet(new HashSet<String>());
    private WebView mWebView;
    private String mPendingRoute = "";
    private int mInsetTopDp = 0;
    private int mInsetBotDp = 0;
    private boolean mPageReady = false;
    private boolean mLightTheme = false;
    private Object mOnBackCallback = null;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        FlowAlertReceiver.ensureAllChannels(this);
        API_POOL.execute(new Runnable() {
            @Override
            public void run() {
                pruneOpenCacheDir(new File(getCacheDir(), "open"));
            }
        });
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        applyBarTheme(false);

        mPendingRoute = FlowIpcClient.resolveRouteFromIntent(getIntent());

        mWebView = new WebView(this);
        mWebView.setLayoutParams(new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        mWebView.setBackgroundColor(0xFF090A0D);
        mWebView.setOverScrollMode(View.OVER_SCROLL_NEVER);

        WebSettings ws = mWebView.getSettings();
        ws.setJavaScriptEnabled(true);
        ws.setDomStorageEnabled(true);
        ws.setAllowFileAccess(false);
        ws.setAllowFileAccessFromFileURLs(false);
        ws.setAllowUniversalAccessFromFileURLs(false);
        ws.setSupportZoom(false);
        ws.setBuiltInZoomControls(false);
        ws.setDisplayZoomControls(false);
        ws.setCacheMode(WebSettings.LOAD_NO_CACHE);

        mWebView.setOnApplyWindowInsetsListener(new View.OnApplyWindowInsetsListener() {
            @Override
            public WindowInsets onApplyWindowInsets(View v, WindowInsets insets) {
                float density = getResources().getDisplayMetrics().density;
                if (density <= 0.0f) density = 1.0f;
                int topPx = -1;
                int botPx = -1;
                if (Build.VERSION.SDK_INT >= 30) {
                    try {
                        Class<?> typeCls = Class.forName("android.view.WindowInsets$Type");
                        int sysBars = ((Integer) typeCls.getMethod("systemBars").invoke(null)).intValue();
                        int cutout = ((Integer) typeCls.getMethod("displayCutout").invoke(null)).intValue();
                        Object ins = insets.getClass().getMethod("getInsets", int.class)
                                .invoke(insets, Integer.valueOf(sysBars | cutout));
                        if (ins != null) {
                            topPx = ins.getClass().getField("top").getInt(ins);
                            botPx = ins.getClass().getField("bottom").getInt(ins);
                        }
                        try {
                            int ime = ((Integer) typeCls.getMethod("ime").invoke(null)).intValue();
                            Object imeIns = insets.getClass().getMethod("getInsets", int.class)
                                    .invoke(insets, Integer.valueOf(ime));
                            if (imeIns != null) {
                                int imeBot = imeIns.getClass().getField("bottom").getInt(imeIns);
                                if (imeBot > botPx) botPx = imeBot;
                            }
                        } catch (Throwable ignoredIme) {
                        }
                    } catch (Throwable ignored) {
                    }
                }
                if (topPx < 0 || botPx < 0) {
                    topPx = insets.getSystemWindowInsetTop();
                    botPx = insets.getSystemWindowInsetBottom();
                }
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
                    String scheme = u.getScheme();
                    String host = u.getHost();
                    if ("https".equalsIgnoreCase(scheme) && "flow-ui.local".equalsIgnoreCase(host)) {
                        return buildUiAssetResponse(u.getPath());
                    }
                    if ("https".equalsIgnoreCase(scheme) && "flow-icon.local".equalsIgnoreCase(host)) {
                        String p = u.getPath();
                        if (p != null && p.startsWith("/icon/") && p.endsWith(".png")) {
                            String pkg = p.substring(6, p.length() - 4);
                            if (isSafePkgName(pkg)) {
                                return buildMediaResponse("/api/app/icon?pkg=" + pkg, "image/png");
                            }
                        } else if ("/thumb".equals(p) || "/apk-icon".equals(p)) {
                            String rawPath = u.getQueryParameter("path");
                            if (isSafeStoragePath(rawPath)) {
                                try {
                                    String enc = URLEncoder.encode(rawPath, "UTF-8");
                                    boolean isApk = "/apk-icon".equals(p);
                                    String ep = "/api/files/thumb?" + (isApk ? "apk=1&" : "") + "path=" + enc;
                                    return buildMediaResponse(ep, isApk ? "image/png" : "image/jpeg");
                                } catch (Exception ignored) {
                                }
                            }
                        }
                        return buildEmptyStatus(404, "Not Found");
                    }
                }
                return super.shouldInterceptRequest(view, request);
            }

            @Override
            public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                String url = (request != null && request.getUrl() != null) ? request.getUrl().toString() : null;
                if (url != null && url.startsWith("https://flow-ui.local/")) {
                    return false;
                }
                openExternalUrl(url);
                return true;
            }

            @Override
            public boolean shouldOverrideUrlLoading(WebView view, String url) {
                if (url != null && url.startsWith("https://flow-ui.local/")) {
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
        registerPredictiveBack();
        mWebView.loadUrl("https://flow-ui.local/index.html");
    }

    private void registerPredictiveBack() {
        if (Build.VERSION.SDK_INT < 33 || mOnBackCallback != null) return;
        try {
            Object dispatcher = Activity.class.getMethod("getOnBackInvokedDispatcher").invoke(this);
            final Class<?> cbCls = Class.forName("android.window.OnBackInvokedCallback");
            if (dispatcher == null) return;
            Object cb = Proxy.newProxyInstance(
                    cbCls.getClassLoader(),
                    new Class<?>[]{cbCls},
                    new InvocationHandler() {
                        @Override
                        public Object invoke(Object proxy, Method method, Object[] args) {
                            String mName = (method != null) ? method.getName() : "";
                            if ("hashCode".equals(mName)) {
                                return Integer.valueOf(System.identityHashCode(proxy));
                            }
                            if ("equals".equals(mName)) {
                                return Boolean.valueOf(args != null && args.length > 0 && proxy == args[0]);
                            }
                            if ("toString".equals(mName)) {
                                return "FlowOnBackInvokedCallback";
                            }
                            if ("onBackInvoked".equals(mName)) {
                                handleBackNavigation(true);
                            }
                            return null;
                        }
                    });
            dispatcher.getClass().getMethod("registerOnBackInvokedCallback", int.class, cbCls)
                    .invoke(dispatcher, Integer.valueOf(0), cb);
            mOnBackCallback = cb;
        } catch (Throwable ignored) {
        }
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
                w.setStatusBarColor(light ? Color.parseColor("#F3F4F6") : Color.parseColor("#090A0D"));
                w.setNavigationBarColor(light ? Color.parseColor("#F3F4F6") : Color.parseColor("#090A0D"));
                View decor = w.getDecorView();
                boolean usedNewApi = false;
                if (Build.VERSION.SDK_INT >= 30) {
                    try {
                        Object ic = Window.class.getMethod("getInsetsController").invoke(w);
                        if (ic != null) {
                            Class<?> icCls = Class.forName("android.view.WindowInsetsController");
                            int lightSb = icCls.getField("APPEARANCE_LIGHT_STATUS_BARS").getInt(null);
                            int lightNb = icCls.getField("APPEARANCE_LIGHT_NAVIGATION_BARS").getInt(null);
                            int mask = lightSb | lightNb;
                            int app = light ? mask : 0;
                            icCls.getMethod("setSystemBarsAppearance", int.class, int.class)
                                    .invoke(ic, Integer.valueOf(app), Integer.valueOf(mask));
                            usedNewApi = true;
                        }
                    } catch (Throwable ignored) {
                    }
                }
                if (!usedNewApi && decor != null) {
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
                    mWebView.setBackgroundColor(light ? 0xFFF3F4F6 : 0xFF090A0D);
                }
            }
        });
    }

    private void pushInsetsToJs() {
        final WebView wv = mWebView;
        if (wv == null) return;
        final String js = "document.documentElement.style.setProperty('--sat','" + mInsetTopDp + "px');"
                + "document.documentElement.style.setProperty('--sab','" + mInsetBotDp + "px');";
        wv.post(new Runnable() {
            @Override
            public void run() {
                if (mWebView == null || mWebView != wv) return;
                wv.evaluateJavascript(js, null);
            }
        });
    }

    private void navigateJs(final String route) {
        final WebView wv = mWebView;
        if (wv == null || route == null || route.length() == 0) return;
        final String safe = route.replace("\\", "").replace("'", "");
        wv.post(new Runnable() {
            @Override
            public void run() {
                if (mWebView == null || mWebView != wv) return;
                wv.evaluateJavascript("if(window.__flowNavigate)window.__flowNavigate('" + safe + "');", null);
            }
        });
    }

    private WebResourceResponse buildEmptyStatus(int code, String reason) {
        Map<String, String> hdrs = new HashMap<String, String>();
        hdrs.put("Cache-Control", "no-store");
        return new WebResourceResponse("text/plain", "utf-8", code, reason, hdrs,
                new ByteArrayInputStream(new byte[0]));
    }

    private WebResourceResponse buildUiAssetResponse(String rawPath) {
        String name = (rawPath == null || rawPath.length() == 0 || "/".equals(rawPath))
                ? "index.html"
                : (rawPath.startsWith("/") ? rawPath.substring(1) : rawPath);
        String mime;
        String enc;
        if ("index.html".equals(name)) {
            mime = "text/html";
            enc = "utf-8";
        } else if ("style.css".equals(name)) {
            mime = "text/css";
            enc = "utf-8";
        } else if ("app.js".equals(name) || "i18n.js".equals(name)) {
            mime = "application/javascript";
            enc = "utf-8";
        } else if ("icon.png".equals(name)) {
            mime = "image/png";
            enc = null;
        } else {
            return buildEmptyStatus(404, "Not Found");
        }
        try {
            InputStream is = getAssets().open("webroot/" + name);
            Map<String, String> hdrs = new HashMap<String, String>();
            hdrs.put("Cache-Control", "no-cache");
            return new WebResourceResponse(mime, enc, 200, "OK", hdrs, is);
        } catch (Exception ignored) {
            return buildEmptyStatus(404, "Not Found");
        }
    }

    private static boolean isSafeStoragePath(String p) {
        if (p == null || p.length() == 0 || p.length() >= 4096) return false;
        for (int i = 0; i < p.length(); i++) {
            char c = p.charAt(i);
            if (c < 0x20 || c == '\\') return false;
        }
        int start = 0;
        int n = p.length();
        while (start <= n) {
            int slash = p.indexOf('/', start);
            String seg = (slash < 0) ? p.substring(start) : p.substring(start, slash);
            if (".".equals(seg) || "..".equals(seg)) return false;
            if (slash < 0) break;
            start = slash + 1;
        }
        return true;
    }

    private static void deleteRecursiveCompat(File f) {
        if (f == null) return;
        if (f.isDirectory()) {
            File[] children = f.listFiles();
            if (children != null) {
                for (int i = 0; i < children.length; i++) {
                    deleteRecursiveCompat(children[i]);
                }
            }
        }
        f.delete();
    }

    private static void pruneOpenCacheDir(File openDir) {
        if (openDir == null || !openDir.isDirectory()) return;
        File[] old = openDir.listFiles();
        if (old == null || old.length == 0) return;
        Arrays.sort(old, new Comparator<File>() {
            @Override
            public int compare(File a, File b) {
                return Long.compare(a.lastModified(), b.lastModified());
            }
        });
        long cutoff = System.currentTimeMillis() - 900000L;
        int keepTail = Math.max(0, old.length - 2);
        for (int i = 0; i < old.length; i++) {
            String name = old[i].getName();
            if (sActiveOpenDirs.contains(name)) continue;
            if (i < keepTail || old[i].lastModified() < cutoff) {
                deleteRecursiveCompat(old[i]);
            }
        }
    }

    private WebResourceResponse buildMediaResponse(String apiPath, String mimeType) {
        Map<String, String> hdrs = new HashMap<String, String>();
        hdrs.put("Access-Control-Allow-Origin", "*");
        boolean acquired = false;
        try {
            acquired = MEDIA_SEM.tryAcquire(8, TimeUnit.SECONDS);
        } catch (InterruptedException ie) {
            Thread.currentThread().interrupt();
        }
        if (!acquired) {
            return new WebResourceResponse("text/plain", "utf-8", 503, "Service Unavailable", hdrs,
                    new ByteArrayInputStream(new byte[0]));
        }
        byte[] bytes;
        try {
            bytes = FlowIpcClient.requestBytes(getApplicationContext(), apiPath);
        } finally {
            MEDIA_SEM.release();
        }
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

    private void handleBackNavigation(final boolean useFinishOnExit) {
        if (mWebView != null && mPageReady) {
            mWebView.evaluateJavascript("window.__flowHandleBack ? window.__flowHandleBack() : 'exit'",
                    new ValueCallback<String>() {
                        @Override
                        public void onReceiveValue(String value) {
                            if (value == null || value.indexOf("exit") >= 0) {
                                if (useFinishOnExit) finish();
                                else MainActivity.super.onBackPressed();
                            }
                        }
                    });
            return;
        }
        if (useFinishOnExit) finish();
        else super.onBackPressed();
    }

    @Override
    public void onBackPressed() {
        handleBackNavigation(false);
    }

    @Override
    protected void onPause() {
        if (mWebView != null) {
            mWebView.onPause();
            mWebView.pauseTimers();
        }
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (mWebView != null) {
            mWebView.onResume();
            mWebView.resumeTimers();
        }
    }

    @Override
    public void onTrimMemory(int level) {
        super.onTrimMemory(level);
        if (level >= TRIM_MEMORY_UI_HIDDEN && mWebView != null) {
            mWebView.clearCache(false);
        }
    }

    @Override
    protected void onDestroy() {
        if (mOnBackCallback != null && Build.VERSION.SDK_INT >= 33) {
            try {
                Object dispatcher = Activity.class.getMethod("getOnBackInvokedDispatcher").invoke(this);
                Class<?> cbCls = Class.forName("android.window.OnBackInvokedCallback");
                if (dispatcher != null) {
                    dispatcher.getClass().getMethod("unregisterOnBackInvokedCallback", cbCls)
                            .invoke(dispatcher, mOnBackCallback);
                }
            } catch (Throwable ignored) {
            }
            mOnBackCallback = null;
        }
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
                    if (!isSafeStoragePath(filePath)) {
                        resolveJsCallback(cbId, "{\"ok\":false,\"err\":\"invalid_path\"}");
                        return;
                    }
                    File openDir = new File(getCacheDir(), "open");
                    if (!openDir.exists()) openDir.mkdirs();

                    final String dirName = System.currentTimeMillis() + "_" + sOpenSeq.incrementAndGet();
                    sActiveOpenDirs.add(dirName);
                    File subDir = new File(openDir, dirName);
                    try {
                        pruneOpenCacheDir(openDir);

                        if (!subDir.exists()) subDir.mkdirs();
                        int slash = filePath.lastIndexOf('/');
                        String rawBase = (slash >= 0 && dotSafeIdx(slash, filePath)) ? filePath.substring(slash + 1) : "file";
                        String safeBase = rawBase.replaceAll("[^a-zA-Z0-9._-]", "_");
                        if (safeBase.length() == 0 || ".".equals(safeBase) || "..".equals(safeBase)) safeBase = "file";
                        if (safeBase.length() > 96) safeBase = safeBase.substring(safeBase.length() - 96);
                        File dest = new File(subDir, safeBase);
                        if (dest.exists()) dest.delete();

                        String enc;
                        try {
                            enc = URLEncoder.encode(filePath, "UTF-8");
                        } catch (Exception e) {
                            deleteRecursiveCompat(subDir);
                            resolveJsCallback(cbId, "{\"ok\":false,\"err\":\"encode_failed\"}");
                            return;
                        }
                        if (!FlowIpcClient.downloadToFile(getApplicationContext(), "/api/files/raw?path=" + enc, dest)) {
                            deleteRecursiveCompat(subDir);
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

                        final Uri uri = Uri.parse("content://" + FlowFileProvider.AUTHORITY + "/" + dirName + "/" + Uri.encode(safeBase));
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
                    } finally {
                        sActiveOpenDirs.remove(dirName);
                    }
                }

                private boolean dotSafeIdx(int slash, String p) {
                    return slash >= 0 && slash + 1 < p.length();
                }
            });
        }

        @JavascriptInterface
        public String getInitialTab() {
            String r = (mPendingRoute != null) ? mPendingRoute : "";
            mPendingRoute = "";
            return r;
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
                    cm.setPrimaryClip(ClipData.newPlainText("Flow", text));
                    return true;
                }
            } catch (Exception ignored) {
            }
            return false;
        }

        @JavascriptInterface
        public boolean pinHibernateShortcut() {
            if (Build.VERSION.SDK_INT < 26) return false;
            try {
                ShortcutManager sm = getSystemService(ShortcutManager.class);
                if (sm == null || !sm.isRequestPinShortcutSupported()) {
                    return false;
                }
                Intent scIntent = new Intent("com.flow.app.ACTION_HIBERNATE_NOW");
                scIntent.setClass(getApplicationContext(), HibernateShortcutActivity.class);
                ShortcutInfo info = new ShortcutInfo.Builder(getApplicationContext(), "hibernate_now")
                        .setShortLabel(getString(R.string.sc_hib_short))
                        .setLongLabel(getString(R.string.sc_hib_long))
                        .setIcon(Icon.createWithResource(getApplicationContext(), R.mipmap.ic_shortcut_hibernate))
                        .setIntent(scIntent)
                        .build();
                return sm.requestPinShortcut(info, null);
            } catch (Exception ignored) {
                return false;
            }
        }
    }
}
