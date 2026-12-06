package com.khg.android;

import android.content.Context;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.NetworkRequest;
import android.net.wifi.WifiManager;
import android.os.Build;

/**
 * Multiplayer network plumbing for the Android lifecycle:
 *  - notifies native code when the active network changes
 *  - holds a WifiLock/MulticastLock while the game is in the foreground so
 *    LAN beacons are not dropped by power saving
 *
 * All methods are safe to call on the UI thread; no network I/O happens here.
 */
final class KhgNetworkMonitor {
    private final Context context;
    private ConnectivityManager connectivityManager;
    private ConnectivityManager.NetworkCallback callback;
    private WifiManager.WifiLock wifiLock;
    private WifiManager.MulticastLock multicastLock;

    KhgNetworkMonitor(Context context) {
        this.context = context.getApplicationContext();
    }

    void start() {
        stop();
        try {
            connectivityManager = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
            if (connectivityManager != null) {
                NetworkRequest request = new NetworkRequest.Builder()
                        .addCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
                        .build();
                callback = new ConnectivityManager.NetworkCallback() {
                    @Override public void onAvailable(Network network) { notifyNative(1); }
                    @Override public void onLost(Network network) { notifyNative(0); }
                    @Override public void onCapabilitiesChanged(Network network, NetworkCapabilities caps) {
                        notifyNative(caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_VALIDATED) ? 2 : 1);
                    }
                };
                connectivityManager.registerNetworkCallback(request, callback);
            }
        } catch (Throwable ignored) {
            // A missing permission or vendor ROM must not break game startup.
        }

        try {
            WifiManager wifi = (WifiManager) context.getSystemService(Context.WIFI_SERVICE);
            if (wifi != null) {
                wifiLock = wifi.createWifiLock(WifiManager.WIFI_MODE_FULL_HIGH_PERF, "khg:multiplayer");
                wifiLock.setReferenceCounted(false);
                wifiLock.acquire();
                if (Build.VERSION.SDK_INT >= 12) {
                    multicastLock = wifi.createMulticastLock("khg:lan-beacon");
                    multicastLock.setReferenceCounted(false);
                    multicastLock.acquire();
                }
            }
        } catch (Throwable ignored) {
            // Wi-Fi may be off; socket code reports a readable error later.
        }
    }

    void stop() {
        if (connectivityManager != null && callback != null) {
            try { connectivityManager.unregisterNetworkCallback(callback); } catch (Throwable ignored) {}
        }
        callback = null;
        connectivityManager = null;
        if (multicastLock != null) {
            try { if (multicastLock.isHeld()) multicastLock.release(); } catch (Throwable ignored) {}
            multicastLock = null;
        }
        if (wifiLock != null) {
            try { if (wifiLock.isHeld()) wifiLock.release(); } catch (Throwable ignored) {}
            wifiLock = null;
        }
    }

    private static void notifyNative(int state) {
        try {
            UnrealSDLActivity.nativeAndroidNetworkChanged(state);
        } catch (Throwable ignored) {
            // Native library may not be loaded yet.
        }
    }
}
