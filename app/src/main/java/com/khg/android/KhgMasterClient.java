package com.khg.android;

import android.content.Context;

import java.io.BufferedReader;
import java.io.File;
import java.io.InputStreamReader;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.ArrayList;
import java.util.List;

/**
 * Optional HTTP master-list client.  Disabled unless [KHG.Master] Url is set in
 * Unreal.ini.  Runs on a daemon thread and fills only empty Favorites slots;
 * the stock Join -> Favorites menu then shows the servers.  The master itself
 * is the self-hosted tools/khg_master.py (UDP heartbeat + /servers text list).
 *
 * Not runtime-validated: no master/network was available in the build sandbox.
 */
final class KhgMasterClient {
    private static final int CONNECT_TIMEOUT_MS = 1200;
    private static final int READ_TIMEOUT_MS = 1500;

    private KhgMasterClient() {}

    static void refreshAsync(Context context, File root) {
        final String url = UnrealDataPaths.getMasterUrl(root);
        if (url == null || url.isEmpty()) return; // LAN-only default: no-op
        final File dataRoot = root;
        Thread thread = new Thread(() -> {
            HttpURLConnection connection = null;
            try {
                connection = (HttpURLConnection) new URL(url).openConnection();
                connection.setConnectTimeout(CONNECT_TIMEOUT_MS);
                connection.setReadTimeout(READ_TIMEOUT_MS);
                connection.setRequestProperty("Accept", "text/plain");
                if (connection.getResponseCode() != 200) return;
                List<String> servers = new ArrayList<>();
                try (BufferedReader reader = new BufferedReader(
                        new InputStreamReader(connection.getInputStream(), "UTF-8"))) {
                    String line;
                    while ((line = reader.readLine()) != null && servers.size() < 12) {
                        if (!line.trim().isEmpty() && !line.trim().startsWith("#"))
                            servers.add(line);
                    }
                }
                UnrealDataPaths.mergeMasterServers(dataRoot, servers);
            } catch (Throwable ignored) {
                // A master outage must never block or fail game startup.
            } finally {
                if (connection != null) connection.disconnect();
            }
        }, "khg-master-list");
        thread.setDaemon(true);
        thread.start();
    }
}
