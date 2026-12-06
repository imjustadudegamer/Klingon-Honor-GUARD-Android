package com.khg.android;

import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import android.view.WindowManager;

/**
 * Experimental headless/listen server entry point.
 *
 * Not exported and not reachable from the normal launcher yet; it exists so a
 * future foreground-service/launcher path can start a dedicated DeathMatch
 * server without a second app.  SDL uses the dummy video/audio drivers, and
 * UE1 runs with GIsClient=false (the -server flag) on DR01.
 *
 * Needs runtime validation: this class is compiled but was not launched in the
 * development environment (no install/launch policy).
 */
public class KhgServerActivity extends UnrealSDLActivity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        try {
            if (Build.VERSION.SDK_INT >= 33
                    && checkSelfPermission(android.Manifest.permission.POST_NOTIFICATIONS)
                    != android.content.pm.PackageManager.PERMISSION_GRANTED) {
                requestPermissions(new String[] { android.Manifest.permission.POST_NOTIFICATIONS }, 9001);
            }
        } catch (Throwable ignored) {}

        try {
            if (Build.VERSION.SDK_INT >= 26)
                startForegroundService(new Intent(this, KhgServerService.class));
            else
                startService(new Intent(this, KhgServerService.class));
        } catch (Throwable ignored) {
            // A foreground-service failure must not prevent the server attempt.
        }
        try {
            android.system.Os.setenv("SDL_VIDEODRIVER", "dummy", true);
            android.system.Os.setenv("SDL_AUDIODRIVER", "dummy", true);
        } catch (Throwable ignored) {
            // Older/locked-down ROMs may reject setenv; SDL falls back.
        }
        super.onCreate(savedInstanceState);
    }

    @Override
    protected String[] getArguments() {
        String[] base = super.getArguments();
        // Map first (UE1 reads the first non-option token as AutoURL), then
        // -server makes GIsClient false.  ?Listen selects the listen-server
        // net mode; the engine has no viewport in this mode.
        // Default is DR01 DeathMatch; callers may override for a coop attempt:
        //   --es khg_server_map M02 --es khg_server_game Klingons.CoopGame
        String map = getIntent() != null ? getIntent().getStringExtra("khg_server_map") : null;
        String game = getIntent() != null ? getIntent().getStringExtra("khg_server_game") : null;
        if (map == null || map.trim().isEmpty()) map = "DR01";
        if (game == null || game.trim().isEmpty()) game = "Klingons.DeathMatchGame";
        return new String[] {
                base[0], base[1],
                map + "?Game=" + game + "?Listen",
                "-server",
                "-nosound"
        };
    }

    @Override
    protected void onDestroy() {
        try { stopService(new Intent(this, KhgServerService.class)); } catch (Throwable ignored) {}
        super.onDestroy();
    }

    @Override
    public void onBackPressed() {
        // Dedicated server: Back must not tear the activity down.
    }
}
