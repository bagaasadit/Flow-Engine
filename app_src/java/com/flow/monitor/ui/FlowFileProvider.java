package com.flow.monitor.ui;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.webkit.MimeTypeMap;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.util.Locale;

/**
 * Minimal read-only ContentProvider serving cached files opened from Storage Explorer
 * strictly within getCacheDir()/open so Companion APK requires zero storage permissions.
 */
public final class FlowFileProvider extends ContentProvider {
    public static final String AUTHORITY = "com.flow.monitor.ui.fileprovider";

    @Override
    public boolean onCreate() {
        return true;
    }

    private File resolveOpenFile(Uri uri) throws FileNotFoundException {
        Context ctx = getContext();
        if (ctx == null || uri == null) {
            throw new FileNotFoundException("Invalid URI");
        }
        String leaf = uri.getLastPathSegment();
        if (leaf == null || leaf.length() == 0 || leaf.contains("..") || leaf.indexOf('/') >= 0) {
            throw new FileNotFoundException("Forbidden file name");
        }
        File openDir = new File(ctx.getCacheDir(), "open");
        File target = new File(openDir, leaf);
        try {
            String baseCanon = openDir.getCanonicalPath();
            String tgtCanon = target.getCanonicalPath();
            if (!tgtCanon.startsWith(baseCanon + File.separator)) {
                throw new FileNotFoundException("Path escapes open dir");
            }
        } catch (IOException e) {
            throw new FileNotFoundException("Canonical path failed");
        }
        if (!target.isFile() || !target.canRead()) {
            throw new FileNotFoundException("File not found");
        }
        return target;
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (mode != null && !"r".equals(mode)) {
            throw new SecurityException("Read-only provider");
        }
        File target = resolveOpenFile(uri);
        return ParcelFileDescriptor.open(target, ParcelFileDescriptor.MODE_READ_ONLY);
    }

    @Override
    public Cursor query(Uri uri, String[] projection, String selection, String[] selectionArgs, String sortOrder) {
        File target;
        try {
            target = resolveOpenFile(uri);
        } catch (FileNotFoundException e) {
            return null;
        }
        String[] cols = (projection != null && projection.length > 0)
                ? projection
                : new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        String[] outCols = new String[cols.length];
        Object[] row = new Object[cols.length];
        int n = 0;
        for (int i = 0; i < cols.length; i++) {
            String c = cols[i];
            if (OpenableColumns.DISPLAY_NAME.equals(c)) {
                outCols[n] = OpenableColumns.DISPLAY_NAME;
                row[n++] = target.getName();
            } else if (OpenableColumns.SIZE.equals(c)) {
                outCols[n] = OpenableColumns.SIZE;
                row[n++] = Long.valueOf(target.length());
            }
        }
        String[] finalCols = new String[n];
        Object[] finalRow = new Object[n];
        System.arraycopy(outCols, 0, finalCols, 0, n);
        System.arraycopy(row, 0, finalRow, 0, n);
        MatrixCursor mc = new MatrixCursor(finalCols, 1);
        mc.addRow(finalRow);
        return mc;
    }

    @Override
    public String getType(Uri uri) {
        String leaf = (uri != null) ? uri.getLastPathSegment() : null;
        if (leaf != null) {
            int dot = leaf.lastIndexOf('.');
            if (dot >= 0 && dot + 1 < leaf.length()) {
                String ext = leaf.substring(dot + 1).toLowerCase(Locale.US);
                String mime = MimeTypeMap.getSingleton().getMimeTypeFromExtension(ext);
                if (mime != null && mime.length() > 0) {
                    return mime;
                }
            }
        }
        return "application/octet-stream";
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) {
        return null;
    }

    @Override
    public int delete(Uri uri, String selection, String[] selectionArgs) {
        return 0;
    }

    @Override
    public int update(Uri uri, ContentValues values, String selection, String[] selectionArgs) {
        return 0;
    }
}
