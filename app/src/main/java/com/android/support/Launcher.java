package com.android.support;

import android.app.ActivityManager;
import android.app.Service;
import android.content.Intent;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.view.View;

public class Launcher extends Service {

    Menu menu;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private boolean destroyed;
    private final Runnable updater = new Runnable() {
        @Override
        public void run() {
            if (destroyed) return;
            updateVisibility();
            handler.postDelayed(this, 1000);
        }
    };

    //When this Class is called the code in this function will be executed
    @Override
    public void onCreate() {
        super.onCreate();
        destroyed = false;

        menu = new Menu(this);
        menu.SetWindowManagerWindowService();
        menu.ShowMenu();

        handler.removeCallbacks(updater);
        handler.post(updater);
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    //Check if we are still in the game. If now our menu and menu button will dissapear
    private boolean isNotInGame() {
        ActivityManager.RunningAppProcessInfo runningAppProcessInfo = new ActivityManager.RunningAppProcessInfo();
        ActivityManager.getMyMemoryState(runningAppProcessInfo);
        return runningAppProcessInfo.importance != 100;
    }

    private void updateVisibility() {
        if (destroyed || menu == null) return;
        if (isNotInGame()) {
            menu.setVisibility(View.INVISIBLE);
        } else {
            menu.setVisibility(View.VISIBLE);
        }
    }

    //Destroy our View
    @Override
    public void onDestroy() {
        destroyed = true;
        handler.removeCallbacks(updater);
        if (menu != null) menu.onDestroy();
        super.onDestroy();
    }

    //Same as above so it wont crash in the background and therefore use alot of Battery life
    public void onTaskRemoved(Intent intent) {
        super.onTaskRemoved(intent);
        stopSelf();
    }

    //Override our Start Command so the Service doesnt try to recreate itself when the App is closed
    public int onStartCommand(Intent intent, int i, int i2) {
        return Service.START_NOT_STICKY;
    }
}
