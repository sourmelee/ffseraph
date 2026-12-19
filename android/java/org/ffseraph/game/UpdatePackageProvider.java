package org.ffseraph.game;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStream;
import java.net.URL;
import java.security.MessageDigest;
import javax.net.ssl.HttpsURLConnection;

/** One read-only APK URI, granted only to the Android package installer. */
public final class UpdatePackageProvider extends ContentProvider {
    @Override public boolean onCreate() { return true; }
    @Override public String getType(Uri uri) { return "application/vnd.android.package-archive"; }

    private File packageFile(Uri uri) throws FileNotFoundException {
        String name = uri.getLastPathSegment();
        if (uri.getPathSegments().size() != 1 || name == null || !name.matches("update-[0-9]+\\.apk"))
            throw new FileNotFoundException("Invalid update package.");
        return new File(getContext().getCacheDir(), name);
    }

    @Override public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (!"r".equals(mode)) throw new FileNotFoundException("Update packages are read-only.");
        return ParcelFileDescriptor.open(packageFile(uri), ParcelFileDescriptor.MODE_READ_ONLY);
    }

    @Override public Cursor query(Uri uri, String[] projection, String selection, String[] args, String order) {
        try {
            File file = packageFile(uri);
            String[] columns = projection != null ? projection : new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
            MatrixCursor cursor = new MatrixCursor(columns);
            Object[] row = new Object[columns.length];
            for (int i = 0; i < columns.length; ++i) {
                if (OpenableColumns.DISPLAY_NAME.equals(columns[i])) row[i] = "FFSeraph.apk";
                if (OpenableColumns.SIZE.equals(columns[i])) row[i] = file.length();
            }
            cursor.addRow(row);
            return cursor;
        } catch (FileNotFoundException error) {
            return null;
        }
    }

    @Override public Uri insert(Uri uri, ContentValues values) { throw new UnsupportedOperationException(); }
    @Override public int delete(Uri uri, String selection, String[] args) { throw new UnsupportedOperationException(); }
    @Override public int update(Uri uri, ContentValues values, String selection, String[] args) {
        throw new UnsupportedOperationException();
    }

    static String fetch(String address, File path, int limit) {
        final long deadline = android.os.SystemClock.elapsedRealtime() + (limit <= 2 * 1024 * 1024 ? 8000 : 120000);
        try {
            URL url = new URL(address);
            for (int hop = 0; hop <= 4; ++hop) {
                if (!"https".equals(url.getProtocol())) throw new IOException("An update requires HTTPS.");
                HttpsURLConnection connection = (HttpsURLConnection) url.openConnection();
                try {
                    connection.setConnectTimeout(4000);
                    connection.setReadTimeout(4000);
                    connection.setInstanceFollowRedirects(false);
                    connection.setRequestProperty("User-Agent", "FFSeraph");
                    int status = connection.getResponseCode();
                    if (status >= 300 && status < 400) {
                        String redirect = connection.getHeaderField("Location");
                        if (redirect == null) throw new IOException("The update redirect is missing.");
                        url = new URL(url, redirect);
                        continue;
                    }
                    if (status != 200 || connection.getContentLengthLong() > limit)
                        throw new IOException("The update server rejected the download.");
                    try (InputStream input = connection.getInputStream(); FileOutputStream output = new FileOutputStream(path)) {
                        byte[] buffer = new byte[32768];
                        int total = 0;
                        for (int count; (count = input.read(buffer)) != -1;) {
                            total += count;
                            if (total > limit || android.os.SystemClock.elapsedRealtime() > deadline)
                                throw new IOException("The update exceeded its size or time limit.");
                            output.write(buffer, 0, count);
                        }
                    }
                    return "";
                } finally {
                    connection.disconnect();
                }
            }
            return "Too many update redirects.";
        } catch (Exception error) {
            return "Could not download the update. " + error.getMessage();
        }
    }

    static String sha256(File path) {
        try (FileInputStream input = new FileInputStream(path)) {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] buffer = new byte[32768];
            for (int count; (count = input.read(buffer)) != -1;) digest.update(buffer, 0, count);
            StringBuilder hex = new StringBuilder(64);
            for (byte value : digest.digest()) {
                hex.append(Character.forDigit((value & 0xff) >> 4, 16));
                hex.append(Character.forDigit(value & 15, 16));
            }
            return hex.toString();
        } catch (Exception error) {
            return "";
        }
    }
}
