import java.io.BufferedInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.List;
import java.util.regex.Pattern;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/**
 * Pure-reflection PackageManager helper compiled into flow_notify.dex.
 * Extracts real localized Android app labels and 96x96 adaptive-rounded PNG icons
 * via app_process64 without requiring QUERY_ALL_PACKAGES in the Companion APK.
 */
public class FlowAppMeta {
    private static final int ICON_PX = 96;
    private static final int FLAG_SYSTEM = 1;
    private static final int FLAG_UPDATED_SYSTEM_APP = 1 << 7;
    private static final int FLAG_IS_GAME = 1 << 25;
    private static final Pattern SAFE_PKG = Pattern.compile("^[A-Za-z0-9._]+$");

    private static Object sPm;
    private static Class<?> sAiCls;
    private static Class<?> sBmpCls;
    private static Class<?> sCfgCls;
    private static Object sArgb8888;
    private static Object sPngFmt;
    private static Object sJpegFmt;
    private static Class<?> sCvCls;
    private static Class<?> sPathCls;
    private static Class<?> sRectFCls;
    private static Object sDirCw;
    private static Class<?> sAdaptiveCls;
    private static Class<?> sDrawableCls;
    private static Method sLoadLabel;
    private static Method sGetAppLabel;
    private static Method sLoadIcon;
    private static Method sGetAppIcon;

    private static void initReflection() throws Exception {
        try {
            Class<?> looperCls = Class.forName("android.os.Looper");
            Object mainLooper = looperCls.getMethod("getMainLooper").invoke(null);
            if (mainLooper == null) {
                looperCls.getMethod("prepareMainLooper").invoke(null);
            }
        } catch (Throwable ignored) {
        }

        Class<?> atCls = Class.forName("android.app.ActivityThread");
        Object at = null;
        try {
            at = atCls.getMethod("systemMain").invoke(null);
        } catch (Throwable e) {
            at = atCls.getMethod("currentActivityThread").invoke(null);
        }
        if (at == null) {
            throw new IllegalStateException("ActivityThread unavailable");
        }
        Object ctx = atCls.getMethod("getSystemContext").invoke(at);
        if (ctx == null) {
            throw new IllegalStateException("SystemContext unavailable");
        }
        sPm = ctx.getClass().getMethod("getPackageManager").invoke(ctx);
        if (sPm == null) {
            throw new IllegalStateException("PackageManager unavailable");
        }

        Class<?> pmCls = sPm.getClass();
        sAiCls = Class.forName("android.content.pm.ApplicationInfo");
        sBmpCls = Class.forName("android.graphics.Bitmap");
        sCfgCls = Class.forName("android.graphics.Bitmap$Config");
        sArgb8888 = sCfgCls.getField("ARGB_8888").get(null);
        Class<?> fmtCls = Class.forName("android.graphics.Bitmap$CompressFormat");
        sPngFmt = fmtCls.getField("PNG").get(null);
        sJpegFmt = fmtCls.getField("JPEG").get(null);
        sCvCls = Class.forName("android.graphics.Canvas");
        sPathCls = Class.forName("android.graphics.Path");
        sRectFCls = Class.forName("android.graphics.RectF");
        Class<?> dirCls = Class.forName("android.graphics.Path$Direction");
        sDirCw = dirCls.getField("CW").get(null);
        sDrawableCls = Class.forName("android.graphics.drawable.Drawable");
        try {
            sAdaptiveCls = Class.forName("android.graphics.drawable.AdaptiveIconDrawable");
        } catch (Throwable ignored) {
            sAdaptiveCls = null;
        }

        Class<?> pmBaseCls = Class.forName("android.content.pm.PackageManager");
        sLoadLabel = sAiCls.getMethod("loadLabel", pmBaseCls);
        sGetAppLabel = pmCls.getMethod("getApplicationLabel", sAiCls);
        sLoadIcon = sAiCls.getMethod("loadIcon", pmBaseCls);
        sGetAppIcon = pmCls.getMethod("getApplicationIcon", sAiCls);
    }

    @SuppressWarnings("unchecked")
    private static List<Object> getInstalledApps() throws Exception {
        Class<?> pmCls = sPm.getClass();
        try {
            Class<?> flagsCls = Class.forName("android.content.pm.PackageManager$ApplicationInfoFlags");
            Object flagsObj = flagsCls.getMethod("of", long.class).invoke(null, Long.valueOf(0L));
            Method m = pmCls.getMethod("getInstalledApplications", flagsCls);
            return (List<Object>) m.invoke(sPm, flagsObj);
        } catch (Throwable ignored) {
        }
        Method m = pmCls.getMethod("getInstalledApplications", int.class);
        return (List<Object>) m.invoke(sPm, Integer.valueOf(0));
    }

    private static Object getAppInfo(String pkg) throws Exception {
        Class<?> pmCls = sPm.getClass();
        try {
            Class<?> flagsCls = Class.forName("android.content.pm.PackageManager$ApplicationInfoFlags");
            Object flagsObj = flagsCls.getMethod("of", long.class).invoke(null, Long.valueOf(0L));
            Method m = pmCls.getMethod("getApplicationInfo", String.class, flagsCls);
            return m.invoke(sPm, pkg, flagsObj);
        } catch (Throwable ignored) {
        }
        Method m = pmCls.getMethod("getApplicationInfo", String.class, int.class);
        return m.invoke(sPm, pkg, Integer.valueOf(0));
    }

    private static boolean isValidPkg(String pkg) {
        if (pkg == null || pkg.isEmpty() || pkg.length() > 160) return false;
        if (pkg.contains("..") || pkg.startsWith(".") || pkg.endsWith(".") || !pkg.contains(".")) return false;
        return SAFE_PKG.matcher(pkg).matches();
    }

    private static String getStrField(Object obj, String name) {
        try {
            Field f = obj.getClass().getField(name);
            Object v = f.get(obj);
            return (v != null) ? v.toString() : "";
        } catch (Throwable e) {
            return "";
        }
    }

    private static int getIntField(Object obj, String name) {
        return getIntFieldOr(obj, name, 0);
    }

    private static int getIntFieldOr(Object obj, String name, int defVal) {
        try {
            Field f = obj.getClass().getField(name);
            return f.getInt(obj);
        } catch (Throwable e) {
            return defVal;
        }
    }

    private static String resolveLabel(Object ai, String pkg) {
        try {
            Object cs = sGetAppLabel.invoke(sPm, ai);
            if (cs != null) {
                String s = cs.toString().trim();
                if (!s.isEmpty() && !s.equals(pkg)) return s;
            }
        } catch (Throwable ignored) {
        }
        try {
            Object cs = sLoadLabel.invoke(ai, sPm);
            if (cs != null) {
                String s = cs.toString().trim();
                if (!s.isEmpty() && !s.equals(pkg)) return s;
            }
        } catch (Throwable ignored) {
        }
        return "";
    }

    private static String jsonEscape(String s) {
        StringBuilder sb = new StringBuilder(s.length() + 8);
        sb.append('"');
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '\\') sb.append("\\\\");
            else if (c == '"') sb.append("\\\"");
            else if (c == '\b') sb.append("\\b");
            else if (c == '\f') sb.append("\\f");
            else if (c == '\n') sb.append("\\n");
            else if (c == '\r') sb.append("\\r");
            else if (c == '\t') sb.append("\\t");
            else if (c < 0x20) sb.append(String.format("\\u%04x", (int) c));
            else sb.append(c);
        }
        sb.append('"');
        return sb.toString();
    }

    private static void atomicWriteBytes(File dst, byte[] data) throws Exception {
        File parent = dst.getParentFile();
        if (parent != null && !parent.exists()) parent.mkdirs();
        File tmp = new File(dst.getAbsolutePath() + ".tmp." + System.nanoTime());
        FileOutputStream fos = new FileOutputStream(tmp);
        try {
            fos.write(data);
            fos.flush();
        } finally {
            fos.close();
        }
        tmp.setReadable(true, false);
        if (!tmp.renameTo(dst)) {
            tmp.delete();
            throw new IllegalStateException("rename failed: " + dst);
        }
    }

    private static boolean renderIconToPng(Object ai, File outFile) {
        Object bmp = null;
        try {
            Object drawable = null;
            try {
                drawable = sGetAppIcon.invoke(sPm, ai);
            } catch (Throwable ignored) {
            }
            if (drawable == null) {
                drawable = sLoadIcon.invoke(ai, sPm);
            }
            if (drawable == null) return false;

            bmp = sBmpCls.getMethod("createBitmap", int.class, int.class, sCfgCls)
                    .invoke(null, Integer.valueOf(ICON_PX), Integer.valueOf(ICON_PX), sArgb8888);
            Object canvas = sCvCls.getConstructor(sBmpCls).newInstance(bmp);

            boolean isAdaptive = (sAdaptiveCls != null && sAdaptiveCls.isInstance(drawable));
            if (isAdaptive) {
                Object path = sPathCls.getConstructor().newInstance();
                Object rect = sRectFCls.getConstructor(float.class, float.class, float.class, float.class)
                        .newInstance(Float.valueOf(0f), Float.valueOf(0f),
                                Float.valueOf((float) ICON_PX), Float.valueOf((float) ICON_PX));
                sPathCls.getMethod("addRoundRect", sRectFCls, float.class, float.class,
                                Class.forName("android.graphics.Path$Direction"))
                        .invoke(path, rect, Float.valueOf(22f), Float.valueOf(22f), sDirCw);
                sCvCls.getMethod("clipPath", sPathCls).invoke(canvas, path);
            }

            int left = 0, top = 0, right = ICON_PX, bottom = ICON_PX;
            if (!isAdaptive) {
                int iw = ((Integer) sDrawableCls.getMethod("getIntrinsicWidth").invoke(drawable)).intValue();
                int ih = ((Integer) sDrawableCls.getMethod("getIntrinsicHeight").invoke(drawable)).intValue();
                if (iw > 0 && ih > 0 && iw != ih) {
                    if (iw > ih) {
                        int scaledH = Math.max(1, Math.round((float) ICON_PX * ih / iw));
                        top = (ICON_PX - scaledH) / 2;
                        bottom = top + scaledH;
                    } else {
                        int scaledW = Math.max(1, Math.round((float) ICON_PX * iw / ih));
                        left = (ICON_PX - scaledW) / 2;
                        right = left + scaledW;
                    }
                }
            }
            sDrawableCls.getMethod("setBounds", int.class, int.class, int.class, int.class)
                    .invoke(drawable, Integer.valueOf(left), Integer.valueOf(top),
                            Integer.valueOf(right), Integer.valueOf(bottom));
            sDrawableCls.getMethod("draw", sCvCls).invoke(drawable, canvas);

            ByteArrayOutputStream baos = new ByteArrayOutputStream(8192);
            Boolean ok = (Boolean) sBmpCls.getMethod("compress",
                            Class.forName("android.graphics.Bitmap$CompressFormat"),
                            int.class, OutputStream.class)
                    .invoke(bmp, sPngFmt, Integer.valueOf(90), baos);
            if (ok != null && ok.booleanValue() && baos.size() > 64) {
                atomicWriteBytes(outFile, baos.toByteArray());
                return true;
            }
        } catch (Throwable ignored) {
        } finally {
            if (bmp != null) {
                try {
                    sBmpCls.getMethod("recycle").invoke(bmp);
                } catch (Throwable ignored) {
                }
            }
        }
        return false;
    }

    private static void doSync(String labelsPath, String iconsDirPath) throws Exception {
        List<Object> apps = getInstalledApps();
        File iconsDir = (iconsDirPath != null && !iconsDirPath.isEmpty()) ? new File(iconsDirPath) : null;
        if (iconsDir != null && !iconsDir.exists()) iconsDir.mkdirs();

        StringBuilder json = new StringBuilder(16384);
        StringBuilder gamesBuf = new StringBuilder(1024);
        json.append('{');
        boolean first = true;
        int labelCnt = 0;
        int iconDone = 0;

        for (int i = 0; i < apps.size(); i++) {
            Object ai = apps.get(i);
            String pkg = getStrField(ai, "packageName");
            if (!isValidPkg(pkg)) continue;

            int flags = getIntField(ai, "flags");
            int cat = getIntFieldOr(ai, "category", -1);
            if (cat == 0 || (flags & FLAG_IS_GAME) != 0) {
                gamesBuf.append(pkg).append('\n');
            }

            String lbl = resolveLabel(ai, pkg);
            if (!lbl.isEmpty()) {
                if (!first) json.append(',');
                first = false;
                json.append(jsonEscape(pkg)).append(':').append(jsonEscape(lbl));
                labelCnt++;
            }

            if (iconsDir != null) {
                boolean isUserOrUpdated = ((flags & FLAG_SYSTEM) == 0) || ((flags & FLAG_UPDATED_SYSTEM_APP) != 0);
                if (isUserOrUpdated) {
                    File dst = new File(iconsDir, pkg + ".png");
                    String srcPath = getStrField(ai, "publicSourceDir");
                    if (srcPath.isEmpty()) srcPath = getStrField(ai, "sourceDir");
                    long apkMtime = (!srcPath.isEmpty()) ? new File(srcPath).lastModified() : 0L;
                    boolean needRender = !dst.isFile() || dst.length() < 100
                            || (apkMtime > 0 && dst.lastModified() < apkMtime);
                    if (needRender) {
                        if (renderIconToPng(ai, dst)) iconDone++;
                    }
                }
            }
        }
        json.append('}');

        File labelsFile = new File(labelsPath);
        File parentDir = labelsFile.getParentFile();
        File gamePkgsFile = (parentDir != null) ? new File(parentDir, "game_pkgs.txt") : new File("game_pkgs.txt");
        atomicWriteBytes(labelsFile, json.toString().getBytes("UTF-8"));
        atomicWriteBytes(gamePkgsFile, gamesBuf.toString().getBytes("UTF-8"));
        System.out.println("{\"ok\":true,\"labels\":" + labelCnt + ",\"icons_rendered\":" + iconDone + "}");
    }

    private static void doSingleIcon(String pkg, String outPath) throws Exception {
        if (!isValidPkg(pkg)) {
            System.err.println("invalid_pkg");
            System.exit(2);
        }
        Object ai = null;
        try {
            ai = getAppInfo(pkg);
        } catch (Throwable ignored) {
            System.err.println("icon_not_found");
            System.exit(1);
        }
        if (ai == null || !renderIconToPng(ai, new File(outPath))) {
            System.err.println("icon_failed");
            System.exit(1);
        }
        System.out.println("{\"ok\":true}");
    }

    private static Object getArchiveInfo(String apkPath) throws Exception {
        Class<?> pmCls = sPm.getClass();
        try {
            Class<?> flagsCls = Class.forName("android.content.pm.PackageManager$PackageInfoFlags");
            Object flagsObj = flagsCls.getMethod("of", long.class).invoke(null, Long.valueOf(0L));
            Method m = pmCls.getMethod("getPackageArchiveInfo", String.class, flagsCls);
            return m.invoke(sPm, apkPath, flagsObj);
        } catch (Throwable ignored) {
        }
        Method m = pmCls.getMethod("getPackageArchiveInfo", String.class, int.class);
        return m.invoke(sPm, apkPath, Integer.valueOf(0));
    }

    private static void doApkIcon(String apkPath, String outPath) throws Exception {
        File apkFile = new File(apkPath);
        if (!apkFile.isFile()) {
            System.err.println("apk_not_found");
            System.exit(1);
        }
        Object pi = getArchiveInfo(apkPath);
        if (pi == null) {
            System.err.println("bad_apk");
            System.exit(1);
        }
        Object ai = pi.getClass().getField("applicationInfo").get(pi);
        if (ai == null) {
            System.err.println("no_app_info");
            System.exit(1);
        }
        try {
            ai.getClass().getField("sourceDir").set(ai, apkPath);
            ai.getClass().getField("publicSourceDir").set(ai, apkPath);
        } catch (Throwable ignored) {
        }
        if (!renderIconToPng(ai, new File(outPath))) {
            System.err.println("apk_icon_failed");
            System.exit(1);
        }
        String pkg = getStrField(pi, "packageName");
        String ver = getStrField(pi, "versionName");
        String lbl = resolveLabel(ai, pkg);
        System.out.println("{\"ok\":true,\"pkg\":" + jsonEscape(pkg) + ",\"label\":" + jsonEscape(lbl) + ",\"ver\":" + jsonEscape(ver) + "}");
    }

    private static void doThumb(String srcPath, String outPath) throws Exception {
        File src = new File(srcPath);
        if (!src.isFile() || src.length() <= 0) {
            System.err.println("img_not_found");
            System.exit(1);
        }
        Class<?> bfCls = Class.forName("android.graphics.BitmapFactory");
        Class<?> optsCls = Class.forName("android.graphics.BitmapFactory$Options");
        Class<?> rectCls = Class.forName("android.graphics.Rect");
        Class<?> paintCls = Class.forName("android.graphics.Paint");

        Object opts = optsCls.getConstructor().newInstance();
        optsCls.getField("inJustDecodeBounds").setBoolean(opts, true);
        bfCls.getMethod("decodeFile", String.class, optsCls).invoke(null, srcPath, opts);
        int ow = optsCls.getField("outWidth").getInt(opts);
        int oh = optsCls.getField("outHeight").getInt(opts);
        if (ow <= 0 || oh <= 0) {
            System.err.println("bad_image");
            System.exit(1);
        }

        int sample = 1;
        int halfW = ow / 2;
        int halfH = oh / 2;
        while ((halfW / sample) >= ICON_PX && (halfH / sample) >= ICON_PX) {
            sample *= 2;
        }
        optsCls.getField("inJustDecodeBounds").setBoolean(opts, false);
        optsCls.getField("inSampleSize").setInt(opts, sample);

        Object decBmp = null;
        Object dstBmp = null;
        try {
            decBmp = bfCls.getMethod("decodeFile", String.class, optsCls).invoke(null, srcPath, opts);
            if (decBmp == null) {
                System.err.println("decode_failed");
                System.exit(1);
            }
            int bw = ((Integer) sBmpCls.getMethod("getWidth").invoke(decBmp)).intValue();
            int bh = ((Integer) sBmpCls.getMethod("getHeight").invoke(decBmp)).intValue();
            if (bw <= 0 || bh <= 0) {
                System.err.println("decode_empty");
                System.exit(1);
            }

            int orient = 1;
            try {
                Class<?> exifCls = Class.forName("android.media.ExifInterface");
                Object exif = exifCls.getConstructor(String.class).newInstance(srcPath);
                orient = ((Integer) exifCls.getMethod("getAttributeInt", String.class, int.class)
                        .invoke(exif, "Orientation", Integer.valueOf(1))).intValue();
            } catch (Throwable ignored) {
            }
            int rotDeg = (orient == 6) ? 90 : ((orient == 3) ? 180 : ((orient == 8) ? 270 : 0));
            if (rotDeg != 0) {
                Class<?> matCls = Class.forName("android.graphics.Matrix");
                Object mat = matCls.getConstructor().newInstance();
                matCls.getMethod("postRotate", float.class).invoke(mat, Float.valueOf((float) rotDeg));
                Object rotBmp = sBmpCls.getMethod("createBitmap", sBmpCls, int.class, int.class,
                                int.class, int.class, matCls, boolean.class)
                        .invoke(null, decBmp, Integer.valueOf(0), Integer.valueOf(0),
                                Integer.valueOf(bw), Integer.valueOf(bh), mat, Boolean.TRUE);
                if (rotBmp != null && rotBmp != decBmp) {
                    try {
                        sBmpCls.getMethod("recycle").invoke(decBmp);
                    } catch (Throwable ignored) {
                    }
                    decBmp = rotBmp;
                    bw = ((Integer) sBmpCls.getMethod("getWidth").invoke(decBmp)).intValue();
                    bh = ((Integer) sBmpCls.getMethod("getHeight").invoke(decBmp)).intValue();
                }
            }

            int side = Math.min(bw, bh);
            int sx = (bw - side) / 2;
            int sy = (bh - side) / 2;

            dstBmp = sBmpCls.getMethod("createBitmap", int.class, int.class, sCfgCls)
                    .invoke(null, Integer.valueOf(ICON_PX), Integer.valueOf(ICON_PX), sArgb8888);
            Object canvas = sCvCls.getConstructor(sBmpCls).newInstance(dstBmp);
            sCvCls.getMethod("drawColor", int.class).invoke(canvas, Integer.valueOf(0xFF181C24));

            Object srcRect = rectCls.getConstructor(int.class, int.class, int.class, int.class)
                    .newInstance(Integer.valueOf(sx), Integer.valueOf(sy), Integer.valueOf(sx + side), Integer.valueOf(sy + side));
            Object dstRect = sRectFCls.getConstructor(float.class, float.class, float.class, float.class)
                    .newInstance(Float.valueOf(0f), Float.valueOf(0f), Float.valueOf((float) ICON_PX), Float.valueOf((float) ICON_PX));
            Object paint = paintCls.getConstructor(int.class).newInstance(Integer.valueOf(2)); // FILTER_BITMAP_FLAG
            sCvCls.getMethod("drawBitmap", sBmpCls, rectCls, sRectFCls, paintCls)
                    .invoke(canvas, decBmp, srcRect, dstRect, paint);

            ByteArrayOutputStream baos = new ByteArrayOutputStream(4096);
            Boolean ok = (Boolean) sBmpCls.getMethod("compress",
                            Class.forName("android.graphics.Bitmap$CompressFormat"),
                            int.class, OutputStream.class)
                    .invoke(dstBmp, sJpegFmt, Integer.valueOf(78), baos);
            if (ok == null || !ok.booleanValue() || baos.size() < 64) {
                System.err.println("compress_failed");
                System.exit(1);
            }
            atomicWriteBytes(new File(outPath), baos.toByteArray());
            System.out.println("{\"ok\":true,\"w\":" + ow + ",\"h\":" + oh + "}");
        } finally {
            if (decBmp != null) {
                try { sBmpCls.getMethod("recycle").invoke(decBmp); } catch (Throwable ignored) {}
            }
            if (dstBmp != null) {
                try { sBmpCls.getMethod("recycle").invoke(dstBmp); } catch (Throwable ignored) {}
            }
        }
    }

    private static void doDownload(String urlStr, String outPath) throws Exception {
        if (urlStr == null || (!urlStr.startsWith("https://") && !urlStr.startsWith("http://"))) {
            System.err.println("invalid_url");
            System.exit(1);
        }
        File outFile = new File(outPath);
        File parent = outFile.getParentFile();
        if (parent != null && !parent.exists()) parent.mkdirs();
        File tmpFile = new File(parent, "." + outFile.getName() + ".tmp." + System.nanoTime());

        String curUrl = urlStr;
        HttpURLConnection conn = null;
        try {
            for (int hop = 0; hop < 5; hop++) {
                URL u = new URL(curUrl);
                conn = (HttpURLConnection) u.openConnection();
                conn.setInstanceFollowRedirects(false);
                conn.setConnectTimeout(15000);
                conn.setReadTimeout(45000);
                conn.setRequestProperty("User-Agent", "FlowEngine/2.5.2");
                int code = conn.getResponseCode();
                if (code == 301 || code == 302 || code == 303 || code == 307 || code == 308) {
                    String loc = conn.getHeaderField("Location");
                    conn.disconnect();
                    conn = null;
                    if (loc == null || loc.isEmpty()) {
                        System.err.println("empty_redirect");
                        System.exit(1);
                    }
                    curUrl = new URL(u, loc).toString();
                    if (!curUrl.startsWith("https://") && !curUrl.startsWith("http://")) {
                        System.err.println("invalid_redirect");
                        System.exit(1);
                    }
                    continue;
                }
                if (code != 200) {
                    System.err.println("http_" + code);
                    System.exit(1);
                }
                break;
            }
            if (conn == null) {
                System.err.println("too_many_redirects");
                System.exit(1);
            }
            long total = 0L;
            final long maxBytes = 25L * 1024L * 1024L;
            try (InputStream in = new BufferedInputStream(conn.getInputStream(), 16384);
                 FileOutputStream fos = new FileOutputStream(tmpFile)) {
                byte[] buf = new byte[16384];
                int n;
                while ((n = in.read(buf)) != -1) {
                    total += n;
                    if (total > maxBytes) {
                        throw new IllegalStateException("download_too_large");
                    }
                    fos.write(buf, 0, n);
                }
                fos.getFD().sync();
            }
            if (total <= 0L) {
                throw new IllegalStateException("empty_download");
            }
            if (!tmpFile.renameTo(outFile)) {
                throw new IllegalStateException("rename_failed");
            }
            System.out.println("{\"ok\":true,\"bytes\":" + total + "}");
        } catch (Throwable t) {
            if (tmpFile.exists()) tmpFile.delete();
            throw t;
        } finally {
            if (conn != null) conn.disconnect();
        }
    }

    private static void doZipSplits(String outPath, String[] args) throws Exception {
        File outFile = new File(outPath);
        File parent = outFile.getParentFile();
        if (parent != null && !parent.exists()) parent.mkdirs();
        File tmpFile = new File(parent, "." + outFile.getName() + ".tmp." + System.nanoTime());

        byte[] buf = new byte[65536];
        int count = 0;
        try {
            try (ZipOutputStream zos = new ZipOutputStream(new FileOutputStream(tmpFile))) {
                for (int i = 2; i < args.length; i++) {
                    File src = new File(args[i]);
                    if (!src.isFile() || !src.canRead()) continue;
                    String entryName = src.getName();
                    if (entryName.isEmpty()) entryName = "split_" + i + ".apk";
                    long sz = src.length();
                    CRC32 crc = new CRC32();
                    try (FileInputStream fis = new FileInputStream(src)) {
                        int r;
                        while ((r = fis.read(buf)) != -1) {
                            crc.update(buf, 0, r);
                        }
                    }
                    ZipEntry ze = new ZipEntry(entryName);
                    ze.setMethod(ZipEntry.STORED);
                    ze.setSize(sz);
                    ze.setCompressedSize(sz);
                    ze.setCrc(crc.getValue());
                    zos.putNextEntry(ze);
                    try (FileInputStream fis = new FileInputStream(src)) {
                        int r;
                        while ((r = fis.read(buf)) != -1) {
                            zos.write(buf, 0, r);
                        }
                    }
                    zos.closeEntry();
                    count++;
                }
            }
            if (count <= 0) {
                throw new IllegalStateException("no_splits_packed");
            }
            if (!tmpFile.renameTo(outFile)) {
                throw new IllegalStateException("rename_failed");
            }
            System.out.println("{\"ok\":true,\"entries\":" + count + "}");
        } catch (Throwable t) {
            if (tmpFile.exists()) tmpFile.delete();
            throw t;
        }
    }

    public static void main(String[] args) {
        try {
            if (args.length < 2) {
                System.err.println("Usage: FlowAppMeta <sync <labels_json> [icons_dir]|labels <labels_json>|icon <pkg> <out_png>|thumb <src_img> <out_jpg>|apk_icon <apk_path> <out_png>|download <url> <out_path>|zip_splits <out_apks> <apk1> ...>");
                System.exit(1);
            }
            if ("download".equals(args[0]) && args.length >= 3) {
                doDownload(args[1], args[2]);
                return;
            }
            if ("zip_splits".equals(args[0]) && args.length >= 3) {
                doZipSplits(args[1], args);
                return;
            }
            initReflection();
            if ("sync".equals(args[0])) {
                String iconsDir = (args.length >= 3) ? args[2] : "";
                doSync(args[1], iconsDir);
                return;
            }
            if ("labels".equals(args[0])) {
                doSync(args[1], "");
                return;
            }
            if ("icon".equals(args[0]) && args.length >= 3) {
                doSingleIcon(args[1], args[2]);
                return;
            }
            if ("thumb".equals(args[0]) && args.length >= 3) {
                doThumb(args[1], args[2]);
                return;
            }
            if ("apk_icon".equals(args[0]) && args.length >= 3) {
                doApkIcon(args[1], args[2]);
                return;
            }
            System.err.println("Unknown command");
            System.exit(1);
        } catch (Throwable t) {
            System.err.println("err:" + t.getClass().getSimpleName());
            System.exit(1);
        }
    }
}
