package com.kira.cheats;

import android.app.Activity;
import android.app.Application;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;

public class KiraBridge {
    private static final String TAG = "KiraBridge";
    private static boolean registered = false;

    // NO static block — no System.loadLibrary here.
    // The native library is already loaded by GameNative.smali.
    // Calling loadLibrary inside JNI_OnLoad's FindClass chain causes a deadlock.

    public static void initAutoShow() {
        Log.i(TAG, "initAutoShow() called, registered=" + registered);
        if (registered) return;

        final Handler handler = new Handler(Looper.getMainLooper());
        // 1-second initial delay to let Application finish constructing
        handler.postDelayed(new Runnable() {
            int attempts = 0;
            @Override
            public void run() {
                if (registered) return;
                attempts++;
                Log.d(TAG, "initAutoShow polling attempt #" + attempts);
                try {
                    Class<?> atClass = Class.forName("android.app.ActivityThread");
                    Object at = atClass.getMethod("currentActivityThread").invoke(null);
                    if (at != null) {
                        Object app = atClass.getMethod("getApplication").invoke(at);
                        if (app instanceof Application) {
                            Log.i(TAG, "Application found on attempt #" + attempts + ". Registering lifecycle callbacks...");
                            ((Application) app).registerActivityLifecycleCallbacks(new Application.ActivityLifecycleCallbacks() {
                                @Override
                                public void onActivityCreated(Activity activity, Bundle savedInstanceState) {
                                    Log.i(TAG, "onActivityCreated -> " + activity.getClass().getName());
                                    KiraMenu.init(activity);
                                }
                                @Override
                                public void onActivityResumed(Activity activity) {
                                    Log.i(TAG, "onActivityResumed -> " + activity.getClass().getName());
                                    KiraMenu.init(activity);
                                }
                                @Override public void onActivityStarted(Activity activity) {}
                                @Override public void onActivityPaused(Activity activity) {}
                                @Override public void onActivityStopped(Activity activity) {}
                                @Override public void onActivitySaveInstanceState(Activity activity, Bundle outState) {}
                                @Override public void onActivityDestroyed(Activity activity) {}
                            });
                            registered = true;
                            Log.i(TAG, "ActivityLifecycleCallbacks registered OK!");
                            return;
                        } else {
                            Log.w(TAG, "getApplication() returned: " + app + " (not Application instance yet)");
                        }
                    } else {
                        Log.w(TAG, "currentActivityThread() returned null");
                    }
                } catch (Throwable t) {
                    Log.e(TAG, "initAutoShow attempt #" + attempts + " exception: " + t.getMessage());
                }
                if (attempts < 150) {
                    handler.postDelayed(this, 200);
                } else {
                    Log.e(TAG, "initAutoShow GAVE UP after 150 attempts (30 seconds)!");
                }
            }
        }, 1000);
    }

    public static void showUI(Activity activity) {
        Log.i(TAG, "showUI() called with " + (activity != null ? activity.getClass().getName() : "null"));
        KiraMenu.init(activity);
    }

    // Native method declarations — JNI symbols live in libKiraCheats.so
    public static native boolean nativeTriggerCheat(int cheatId);
    public static native boolean nativeResetGameSpeed();
    public static native boolean nativeTeleportTo(float x, float y, float z, String locationName);
    public static native boolean nativeReturnToPreviousLocation();
    public static native boolean nativeTeleportToWaypoint();
    public static native void nativeSetSafeMode(boolean enabled);
    public static native String nativeGetDebugDump();
}
