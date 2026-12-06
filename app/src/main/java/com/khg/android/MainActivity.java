package com.khg.android;

import android.Manifest;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.util.Locale;

public class MainActivity extends Activity {
    private static final int REQ_LEGACY_STORAGE = 2001;
    private static final int REQ_NEARBY_WIFI = 2002;
    private static final int REQ_SELECT_UNREAL_FOLDER = 3001;
    private static final int REQ_SELECT_UNREAL_ZIP = 3002;

    private File selectedRoot;
    private String lastImportMessage;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        hideSystemUi();

        // Optional dedicated/listen-server launch path (not the normal launcher):
        //   adb shell am start -n com.khg.android/.MainActivity --ez khg_server true
        // The server activity lives in the :server process and uses dummy SDL
        // video/audio; it still needs a foreground-service path for screen-off.
        if (getIntent() != null && getIntent().getBooleanExtra("khg_server", false)) {
            File root = UnrealDataPaths.findBestUnrealRoot(this);
            if (root != null && UnrealDataPaths.hasRequiredData(root, true)) {
                UnrealDataPaths.ensureWritableConfigFiles(this, root);
                Intent server = new Intent(this, KhgServerActivity.class);
                server.putExtra(UnrealDataPaths.EXTRA_UNREAL_ROOT, root.getAbsolutePath());
                startActivity(server);
                finish();
                return;
            }
            android.util.Log.w(UnrealDataPaths.TAG_STARTUP, "khg_server requested but no game data found");
        }

        if (needsLegacyStoragePermission()) {
            requestPermissions(new String[] { Manifest.permission.READ_EXTERNAL_STORAGE }, REQ_LEGACY_STORAGE);
            return;
        }
        if (requestNearbyWifiIfNeeded()) return;
        continueStartup();
    }

    @Override
    protected void onResume() {
        super.onResume();
        hideSystemUi();
    }

    private boolean requestNearbyWifiIfNeeded() {
        // Android 13+ gates Wi-Fi level APIs (including the multicast lock used
        // for LAN discovery) behind NEARBY_WIFI_DEVICES. Request it once at
        // startup; denial must not block the game, direct-IP still works.
        if (Build.VERSION.SDK_INT < 33) return false;
        if (checkSelfPermission(Manifest.permission.NEARBY_WIFI_DEVICES) == PackageManager.PERMISSION_GRANTED)
            return false;
        requestPermissions(new String[] { Manifest.permission.NEARBY_WIFI_DEVICES }, REQ_NEARBY_WIFI);
        return true;
    }

    private boolean needsLegacyStoragePermission() {
        // UNREAL_ANDROID_OBB_ROOT_V151: all data now lives under the app-private OBB dir and imports
        // come in through the Storage Access Framework (granted per-URI). Neither path reads shared
        // storage, so READ_EXTERNAL_STORAGE is never required — don't prompt for it (it was only ever
        // needed by the old /sdcard scan, which is gone).
        return false;
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == REQ_LEGACY_STORAGE || requestCode == REQ_NEARBY_WIFI) continueStartup();
    }

    private void continueStartup() {
        selectedRoot = UnrealDataPaths.findBestUnrealRoot(this);
        UnrealDataPaths.ensureDirectoryLayout(selectedRoot);
        UnrealDataPaths.installDefaultConfigsIfNeeded(this, selectedRoot);
        UnrealDataPaths.normalizeConfigForDetectedData(selectedRoot);

        if (UnrealDataPaths.hasRequiredData(selectedRoot, true)) {
            android.util.Log.i(UnrealDataPaths.TAG_STARTUP, "data check OK root=" + selectedRoot.getAbsolutePath());
            KhgMasterClient.refreshAsync(this, selectedRoot); // no-op unless [KHG.Master] Url is set
            launchGame(selectedRoot);
            return;
        }
        android.util.Log.w(UnrealDataPaths.TAG_STARTUP, "data check failed root=" + selectedRoot.getAbsolutePath());
        showMissingDataScreen();
    }

    private void launchGame(File root) {
        Intent intent = new Intent(this, UnrealSDLActivity.class);
        intent.putExtra(UnrealDataPaths.EXTRA_UNREAL_ROOT, root.getAbsolutePath());
        startActivity(intent);
        finish();
    }

    private void hideSystemUi() {
        Window w = getWindow();
        View decor = w.getDecorView();
        if (android.os.Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController controller = decor.getWindowInsetsController();
            if (controller != null) {
                controller.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                controller.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            decor.setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_FULLSCREEN |
                    View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
                    View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY |
                    View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN |
                    View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
                    View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            );
        }
    }

    private void showMissingDataScreen() {
        LinearLayout body = new LinearLayout(this);
        body.setOrientation(LinearLayout.VERTICAL);
        body.setGravity(Gravity.CENTER);
        body.setPadding(48, 36, 48, 36);

        TextView title = new TextView(this);
        title.setText("Klingon Honor Guard data not found");
        title.setTextSize(24);
        title.setGravity(Gravity.CENTER);
        body.addView(title);

        TextView msg = new TextView(this);
        String extra = "";
        if (lastImportMessage != null && lastImportMessage.length() > 0) {
            extra = "\n\nLast message:\n" + lastImportMessage;
        }
        msg.setText("No fully readable Unreal data folder was found.\n\n" +
                "Select the 'Unreal' folder or import a ZIP file containing the Unreal data.\n\n" +
                "The selected folder or ZIP file must contain at least:\n" +
                "System/Core.u\nSystem/Engine.u\nSystem/Klingons.u\nMaps/*.unr\n\n" +
                "Your existing save games from a previous install are imported automatically." + extra);
        msg.setTextSize(16);
        msg.setGravity(Gravity.CENTER);
        msg.setPadding(0, 24, 0, 24);
        body.addView(msg);

        Button chooseFolder = new Button(this);
        chooseFolder.setText("Select game folder");
        chooseFolder.setOnClickListener(v -> openUnrealFolderPicker());
        body.addView(chooseFolder);

        Button chooseZip = new Button(this);
        chooseZip.setText("Select game ZIP");
        chooseZip.setOnClickListener(v -> openUnrealZipPicker());
        body.addView(chooseZip);

        Button retry = new Button(this);
        retry.setText("Check again");
        retry.setOnClickListener(v -> {
            selectedRoot = UnrealDataPaths.findBestUnrealRoot(this);
            UnrealDataPaths.ensureDirectoryLayout(selectedRoot);
            UnrealDataPaths.installDefaultConfigsIfNeeded(this, selectedRoot);
            UnrealDataPaths.normalizeConfigForDetectedData(selectedRoot);
            if (UnrealDataPaths.hasRequiredData(selectedRoot, true)) {
                launchGame(selectedRoot);
            } else {
                lastImportMessage = "Still no valid Unreal data folder found.";
                showMissingDataScreen();
            }
        });
        body.addView(retry);

        ScrollView scroll = new ScrollView(this);
        scroll.addView(body);
        setContentView(scroll);
    }

    private void showBusyScreen(String titleText, String messageText) {
        LinearLayout body = new LinearLayout(this);
        body.setOrientation(LinearLayout.VERTICAL);
        body.setGravity(Gravity.CENTER);
        body.setPadding(48, 36, 48, 36);

        TextView title = new TextView(this);
        title.setText(titleText);
        title.setTextSize(24);
        title.setGravity(Gravity.CENTER);
        body.addView(title);

        ProgressBar progress = new ProgressBar(this);
        progress.setIndeterminate(true);
        body.addView(progress);

        TextView msg = new TextView(this);
        msg.setText(messageText);
        msg.setTextSize(16);
        msg.setGravity(Gravity.CENTER);
        msg.setPadding(0, 24, 0, 24);
        body.addView(msg);

        setContentView(body);
        hideSystemUi();
    }

    private void openUnrealFolderPicker() {
        try {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
            intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION |
                    Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION |
                    Intent.FLAG_GRANT_PREFIX_URI_PERMISSION);
            startActivityForResult(intent, REQ_SELECT_UNREAL_FOLDER);
        } catch (ActivityNotFoundException ex) {
            lastImportMessage = "No compatible folder picker was found on this device: " + ex.getMessage();
            showMissingDataScreen();
        }
    }

    private void openUnrealZipPicker() {
        try {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("*/*");
            intent.putExtra(Intent.EXTRA_LOCAL_ONLY, true);
            intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
            Intent chooser = Intent.createChooser(intent, "Select Unreal ZIP file");
            startActivityForResult(chooser, REQ_SELECT_UNREAL_ZIP);
        } catch (ActivityNotFoundException ex) {
            lastImportMessage = "No compatible file picker was found on this device: " + ex.getMessage();
            showMissingDataScreen();
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQ_SELECT_UNREAL_FOLDER && requestCode != REQ_SELECT_UNREAL_ZIP) return;

        if (resultCode != RESULT_OK || data == null || data.getData() == null) {
            lastImportMessage = "Selection cancelled.";
            showMissingDataScreen();
            return;
        }

        Uri uri = data.getData();
        takePersistableReadPermission(uri);

        if (requestCode == REQ_SELECT_UNREAL_FOLDER) {
            importFolderInBackground(uri);
        } else {
            importZipInBackground(uri);
        }
    }

    private void takePersistableReadPermission(Uri uri) {
        try {
            getContentResolver().takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
        } catch (Throwable t) {
            android.util.Log.w(UnrealDataPaths.TAG_IMPORT, "Could not persist read permission for " + uri + ": " + t);
        }
    }

    private void importFolderInBackground(Uri uri) {
        showBusyScreen(
                "Importing game data",
                "The selected folder is being checked and copied into the safe app folder.\nThis may take a few minutes depending on the SD card.");
        new Thread(() -> {
            UnrealDataPaths.ImportResult result = UnrealDataPaths.importUnrealFolderFromSaf(this, uri);
            runOnUiThread(() -> handleImportResult(result));
        }, "UE1FolderImport").start();
    }

    private void importZipInBackground(Uri uri) {
        showBusyScreen(
                "Importing Unreal ZIP",
                "The ZIP file is being checked and extracted into the safe app folder.\nThis may take a few minutes depending on the device.");
        new Thread(() -> {
            UnrealDataPaths.ImportResult result = UnrealDataPaths.importUnrealZip(this, uri);
            runOnUiThread(() -> handleImportResult(result));
        }, "UE1ZipImport").start();
    }

    private void handleImportResult(UnrealDataPaths.ImportResult result) {
        if (result == null) {
            lastImportMessage = "Import failed: unknown error.";
            showMissingDataScreen();
            return;
        }
        lastImportMessage = result.message;
        if (result.ok && result.root != null) {
            selectedRoot = result.root;
            UnrealDataPaths.ensureDirectoryLayout(selectedRoot);
            UnrealDataPaths.installDefaultConfigsIfNeeded(this, selectedRoot);
            UnrealDataPaths.normalizeConfigForDetectedData(selectedRoot);
            if (UnrealDataPaths.hasRequiredData(selectedRoot, true)) {
                android.util.Log.i(UnrealDataPaths.TAG_IMPORT, "import OK root=" + selectedRoot.getAbsolutePath());
                launchGame(selectedRoot);
                return;
            }
            lastImportMessage = "Import finished, but the required files were still not found afterwards.";
        }
        showMissingDataScreen();
    }
}
