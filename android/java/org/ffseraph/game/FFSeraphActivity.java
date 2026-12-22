package org.ffseraph.game;

import android.app.AlertDialog;
import android.app.Presentation;
import android.app.ProgressDialog;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.PixelFormat;
import android.hardware.display.DisplayManager;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.view.Display;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.WindowManager;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import org.libsdl.app.SDLActivity;

/**
 * SDL's activity, loading SDL2, SDL2_ttf and the game (libmain.so), plus the
 * game-data import: when the game finds no FFSeraph-data it calls
 * requestGameData(), the player picks the exported folder with the system
 * folder picker, and it is copied into the app's own storage.
 */
public class FFSeraphActivity extends SDLActivity {
    private static final int PICK_GAME_DATA = 0x4653;
    private static final String PACKAGE = "FFSeraph-data";
    private static final String MANIFEST = "ffseraph-data.txt";

    /** 0 idle, 1 running, 2 copied, 3 cancelled or failed. Read by the game. */
    public static volatile int importState = 0;
    /** Why an import stopped, for the game's message box. */
    public static volatile String importMessage = "";

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL2", "SDL2_ttf", "main"};
    }

    // ---- Second display (AYN Thor, Retroid Pocket Dual, Dual Screen add-on)
    // An Android Presentation with a SurfaceView on the first presentation
    // display. The game draws its status page, menus or (swapped) the game
    // into the surface and receives the touches; see android_second_screen.h.

    static native void nativeSecondSurface(Surface surface, int width, int height);
    static native void nativeSecondTouch(int action, float x, float y);

    private DisplayManager displays;
    private SecondScreen second;
    private final DisplayManager.DisplayListener displayListener = new DisplayManager.DisplayListener() {
        @Override public void onDisplayAdded(int id) { showSecondScreen(); }
        @Override public void onDisplayRemoved(int id) {
            if (second != null && second.getDisplay().getDisplayId() == id) hideSecondScreen();
        }
        @Override public void onDisplayChanged(int id) { }
    };

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        displays = (DisplayManager) getSystemService(Context.DISPLAY_SERVICE);
        if (displays != null) displays.registerDisplayListener(displayListener, null);
    }

    @Override
    protected void onStart() {
        super.onStart();
        showSecondScreen();
    }

    @Override
    protected void onStop() {
        hideSecondScreen();
        super.onStop();
    }

    @Override
    protected void onDestroy() {
        if (displays != null) displays.unregisterDisplayListener(displayListener);
        hideSecondScreen();
        super.onDestroy();
    }

    private void showSecondScreen() {
        if (displays == null || mBrokenLibraries || (second != null && second.isShowing())) return;
        final Display[] list = displays.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION);
        if (list.length == 0) return;
        second = new SecondScreen(this, list[0]);
        try {
            second.show();
        } catch (WindowManager.InvalidDisplayException | IllegalStateException error) {
            second = null;
        }
    }

    private void hideSecondScreen() {
        if (second == null) return;
        second.dismiss();
        second = null;
        try {
            nativeSecondSurface(null, 0, 0);
        } catch (UnsatisfiedLinkError ignored) {
        }
    }

    private static final class SecondScreen extends Presentation implements SurfaceHolder.Callback {
        SecondScreen(Context context, Display display) {
            super(context, display);
        }

        @Override
        protected void onCreate(Bundle state) {
            super.onCreate(state);
            final SurfaceView view = new SurfaceView(getContext());
            view.getHolder().setFormat(PixelFormat.RGBA_8888);
            view.getHolder().addCallback(this);
            view.setOnTouchListener((v, event) -> {
                final int action = event.getActionMasked();
                final int kind = action == MotionEvent.ACTION_DOWN ? 0
                    : action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_CANCEL ? 1
                    : action == MotionEvent.ACTION_MOVE ? 2 : -1;
                if (kind >= 0) nativeSecondTouch(kind, event.getX(), event.getY());
                return true;
            });
            setContentView(view);
        }

        @Override public void surfaceCreated(SurfaceHolder holder) { }

        @Override
        public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
            nativeSecondSurface(holder.getSurface(), width, height);
        }

        @Override
        public void surfaceDestroyed(SurfaceHolder holder) {
            nativeSecondSurface(null, 0, 0);
        }
    }

    public String updateCachePath(String unused) {
        return getCacheDir().getAbsolutePath();
    }

    public String fetchUpdateFile(String url, String path, int limit) {
        return UpdatePackageProvider.fetch(url, new File(path), limit);
    }

    public String hashUpdateFile(String path) {
        return UpdatePackageProvider.sha256(new File(path));
    }

    public String installUpdateFile(String path) {
        try {
            // The provider exposes only this private, verified file.
            File source = new File(path);
            File staged = File.createTempFile("update-", ".apk", getCacheDir());
            try {
                if (!source.renameTo(staged)) throw new IOException("Could not stage the verified APK.");
                Uri uri = Uri.parse("content://org.ffseraph.game.update/" + staged.getName());
                Intent install = new Intent(Intent.ACTION_VIEW);
                install.setDataAndType(uri, "application/vnd.android.package-archive");
                install.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                startActivity(install);
            } catch (Exception error) {
                staged.delete();
                throw error;
            }
            return "";
        } catch (Exception error) {
            return "Android's package installer could not open the update. " + error.getMessage();
        }
    }

    /** Called from the game thread. Shows the explanation, then the picker. */
    public static void requestGameData() {
        final FFSeraphActivity activity = (FFSeraphActivity) mSingleton;
        importMessage = "";
        importState = 1;
        if (activity == null) {
            fail("The app is not ready.");
            return;
        }
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                new AlertDialog.Builder(activity)
                    .setTitle("Game data needed")
                    .setMessage("Choose the FFSeraph-data folder made by the FFSeraph launcher's "
                        + "Export for device. It is copied into this app; the original stays where it is.")
                    .setCancelable(false)
                    .setPositiveButton("Choose folder", (dialog, which) -> {
                        Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
                        activity.startActivityForResult(pick, PICK_GAME_DATA);
                    })
                    .setNegativeButton("Cancel", (dialog, which) -> fail("No game data was chosen."))
                    .show();
            }
        });
    }

    private static void fail(String message) {
        importMessage = message;
        importState = 3;
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        if (request != PICK_GAME_DATA) {
            super.onActivityResult(request, result, data);
            return;
        }
        if (result != RESULT_OK || data == null || data.getData() == null) {
            fail("No game data was chosen.");
            return;
        }
        final Uri tree = data.getData();
        final ProgressDialog progress = new ProgressDialog(this);
        progress.setMessage("Copying game data...");
        progress.setCancelable(false);
        progress.show();
        new Thread(() -> {
            try {
                copyPackage(tree);
                importState = 2;
            } catch (Exception e) {
                fail(e.getMessage() != null ? e.getMessage() : e.toString());
            } finally {
                runOnUiThread(progress::dismiss);
            }
        }, "FFSeraph import").start();
    }

    /** One child of a picked folder. */
    private static final class Entry {
        final String id, name;
        final boolean folder;
        Entry(String id, String name, boolean folder) { this.id = id; this.name = name; this.folder = folder; }
    }

    private Entry[] children(Uri tree, String parent) {
        final Uri list = DocumentsContract.buildChildDocumentsUriUsingTree(tree, parent);
        final String[] columns = {DocumentsContract.Document.COLUMN_DOCUMENT_ID,
            DocumentsContract.Document.COLUMN_DISPLAY_NAME, DocumentsContract.Document.COLUMN_MIME_TYPE};
        try (Cursor cursor = getContentResolver().query(list, columns, null, null, null)) {
            if (cursor == null) return new Entry[0];
            final Entry[] entries = new Entry[cursor.getCount()];
            int i = 0;
            while (cursor.moveToNext()) {
                entries[i++] = new Entry(cursor.getString(0), cursor.getString(1),
                    DocumentsContract.Document.MIME_TYPE_DIR.equals(cursor.getString(2)));
            }
            return entries;
        }
    }

    private static Entry find(Entry[] entries, String name, boolean folder) {
        for (Entry e : entries) if (e.folder == folder && name.equals(e.name)) return e;
        return null;
    }

    /** Copies the picked FFSeraph-data (or a folder holding it) into app storage. */
    private void copyPackage(Uri tree) throws IOException {
        String root = DocumentsContract.getTreeDocumentId(tree);
        Entry[] top = children(tree, root);
        if (find(top, MANIFEST, false) == null) {
            final Entry inner = find(top, PACKAGE, true);
            if (inner == null || find(children(tree, inner.id), MANIFEST, false) == null)
                throw new IOException("That folder is not an FFSeraph-data package (no " + MANIFEST + ").");
            root = inner.id;
        }
        final File base = getExternalFilesDir(null);
        if (base == null) throw new IOException("App storage is unavailable.");
        final File partial = new File(base, PACKAGE + ".partial"), target = new File(base, PACKAGE);
        delete(partial);
        copyFolder(tree, root, partial);
        // The manifest is written last by the launcher; checking it here and
        // in the game catches an interrupted copy.
        if (!new File(partial, MANIFEST).isFile()) throw new IOException("The copy is incomplete.");
        delete(target);
        if (!partial.renameTo(target)) throw new IOException("Could not finish the copy.");
    }

    private void copyFolder(Uri tree, String folder, File destination) throws IOException {
        if (!destination.isDirectory() && !destination.mkdirs()) throw new IOException("Cannot create " + destination);
        final ContentResolver resolver = getContentResolver();
        final byte[] buffer = new byte[1 << 16];
        for (Entry e : children(tree, folder)) {
            if (e.name == null || e.name.contains("/") || e.name.equals("..")) continue;
            final File out = new File(destination, e.name);
            if (e.folder) {
                copyFolder(tree, e.id, out);
                continue;
            }
            try (InputStream in = resolver.openInputStream(DocumentsContract.buildDocumentUriUsingTree(tree, e.id));
                 OutputStream os = new FileOutputStream(out)) {
                if (in == null) throw new IOException("Cannot read " + e.name);
                int n;
                while ((n = in.read(buffer)) > 0) os.write(buffer, 0, n);
            }
        }
    }

    private static void delete(File file) {
        final File[] inside = file.listFiles();
        if (inside != null) for (File f : inside) delete(f);
        file.delete();
    }
}
