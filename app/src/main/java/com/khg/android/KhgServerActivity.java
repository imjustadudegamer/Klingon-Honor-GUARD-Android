package com.khg.android;

import android.os.Bundle;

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
        return new String[] {
                base[0], base[1],
                "DR01?Game=Klingons.DeathMatchGame?Listen",
                "-server",
                "-nosound"
        };
    }

    @Override
    public void onBackPressed() {
        // Dedicated server: Back must not tear the activity down.
    }
}
