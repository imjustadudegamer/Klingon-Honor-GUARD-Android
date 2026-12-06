package com.khg.android;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Intent;
import android.os.Build;
import android.os.IBinder;

/**
 * Keeps the experimental dedicated/listen server process alive while the
 * activity is not in front.  This is lifecycle plumbing only; the server itself
 * runs in KhgServerActivity in the :server process.
 *
 * Needs runtime validation: no launch/install was performed in the build
 * environment.
 */
public class KhgServerService extends Service {
    private static final String CHANNEL = "khg_server";
    private static final int NOTIFICATION_ID = 0x4b48;

    @Override
    public void onCreate() {
        super.onCreate();
        if (Build.VERSION.SDK_INT >= 26) {
            NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
            if (nm != null) {
                NotificationChannel channel = new NotificationChannel(
                        CHANNEL, "KHG dedicated server", NotificationManager.IMPORTANCE_LOW);
                channel.setDescription("Keeps the KHG listen/dedicated server running");
                nm.createNotificationChannel(channel);
            }
        }
        Notification.Builder builder = Build.VERSION.SDK_INT >= 26
                ? new Notification.Builder(this, CHANNEL)
                : new Notification.Builder(this);
        builder.setContentTitle("KHG server")
                .setContentText("Listen server is running")
                .setSmallIcon(R.mipmap.ic_launcher)
                .setOngoing(true);
        startForeground(NOTIFICATION_ID, builder.build());
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        return START_STICKY;
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
