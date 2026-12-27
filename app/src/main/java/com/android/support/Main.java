package com.android.support;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.provider.Settings;
import android.widget.Toast;

public class Main {

    //Load lib
    static {
        // When you change the lib name, change also on Android.mk file
        // Both must have same name
        System.loadLibrary("HexaMods");
    }

    private static native void CheckOverlayPermission(Context context);

    private static void checkOverlayPermissionSafely(Context context) {
        try {
            CheckOverlayPermission(context);
        } catch (Exception error) {
            // Native permission/start-service calls can throw Java exceptions.
            // Catch them here so CrashHandler does not terminate the game.
            android.util.Log.e("Mod_Menu", "Overlay permission flow failed", error);
            try {
                Toast.makeText(context, "Could not open the mod menu settings.",
                        Toast.LENGTH_LONG).show();
            } catch (Exception ignored) {
                // The game must remain usable even if a Toast cannot be shown.
            }
        }
    }

    public static void StartWithoutPermission(Context context) {
        CrashHandler.init(context, true);
        if (context instanceof Activity) {
            //Check if context is an Activity.
            Menu menu = new Menu(context);
            menu.SetWindowManagerActivity();
            menu.ShowMenu();
        } else {
            //Anything else, ask for permission
            checkOverlayPermissionSafely(context);
        }
    }

    public static void Start(Context context) {
        CrashHandler.init(context, false);

        checkOverlayPermissionSafely(context);
    }
}
