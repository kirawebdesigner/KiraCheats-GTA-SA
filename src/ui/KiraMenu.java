package com.kira.cheats;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

public class KiraMenu {

    private static final String TAG = "KiraMenu";
    private static KiraMenu instance;
    private Activity activity;
    private FrameLayout rootLayout;
    private Button kButton;
    private LinearLayout menuPanel;
    private boolean isMenuOpen = false;

    private float initialX, initialY;
    private float initialTouchX, initialTouchY;

    private SharedPreferences prefs;
    private static final String PREF_NAME = "KiraCheatsPrefs";
    private static final String PREF_K_X = "k_pos_x";
    private static final String PREF_K_Y = "k_pos_y";
    private static final String PREF_SAFE_MODE = "safe_mode";

    public static void init(final Activity act) {
        Log.i(TAG, "init() called, activity=" + (act != null ? act.getClass().getName() : "null") + ", instance=" + (instance != null));
        if (act == null) return;
        act.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    if (instance == null) {
                        Log.i(TAG, "Creating KiraMenu singleton instance...");
                        instance = new KiraMenu(act);
                        Log.i(TAG, "KiraMenu instance created and UI built!");
                    }
                } catch (Throwable t) {
                    Log.e(TAG, "FATAL: Error creating KiraMenu!", t);
                }
            }
        });
    }

    public KiraMenu(Activity act) {
        this.activity = act;
        this.prefs = activity.getSharedPreferences(PREF_NAME, Context.MODE_PRIVATE);
        Log.i(TAG, "Building UI on activity: " + act.getClass().getName());
        buildUI();
        Log.i(TAG, "buildUI() completed successfully.");
    }

    private void buildUI() {
        ViewGroup decor = (ViewGroup) activity.getWindow().getDecorView();
        rootLayout = new FrameLayout(activity);
        rootLayout.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));

        // Create Floating K Button
        kButton = new Button(activity);
        kButton.setText("K");
        kButton.setTextColor(Color.WHITE);
        int btnSize = 140;
        FrameLayout.LayoutParams kParams = new FrameLayout.LayoutParams(btnSize, btnSize);
        kParams.gravity = Gravity.TOP | Gravity.LEFT;
        kParams.leftMargin = prefs.getInt(PREF_K_X, 150);
        kParams.topMargin = prefs.getInt(PREF_K_Y, 300);
        kButton.setLayoutParams(kParams);
        kButton.setElevation(999f);

        // Show welcome toast so user knows KiraCheats initialized
        Toast.makeText(activity, "🔥 KiraCheats v1.3 ACTIVE! Red [K] button on screen", Toast.LENGTH_LONG).show();

        // Touch listener for dragging
        kButton.setOnTouchListener(new View.OnTouchListener() {
            private long touchStartTime;

            @Override
            public boolean onTouch(View v, MotionEvent event) {
                switch (event.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        touchStartTime = System.currentTimeMillis();
                        initialX = kParams.leftMargin;
                        initialY = kParams.topMargin;
                        initialTouchX = event.getRawX();
                        initialTouchY = event.getRawY();
                        return true;

                    case MotionEvent.ACTION_MOVE:
                        kParams.leftMargin = (int) (initialX + (event.getRawX() - initialTouchX));
                        kParams.topMargin = (int) (initialY + (event.getRawY() - initialTouchY));
                        kButton.setLayoutParams(kParams);
                        return true;

                    case MotionEvent.ACTION_UP:
                        long duration = System.currentTimeMillis() - touchStartTime;
                        if (duration < 200) {
                            toggleMenu();
                        } else {
                            // Save position
                            prefs.edit().putInt(PREF_K_X, kParams.leftMargin)
                                         .putInt(PREF_K_Y, kParams.topMargin)
                                         .apply();
                        }
                        return true;
                }
                return false;
            }
        });

        // Create Main Menu Panel
        menuPanel = new LinearLayout(activity);
        menuPanel.setOrientation(LinearLayout.VERTICAL);
        
        GradientDrawable panelBg = new GradientDrawable();
        panelBg.setColor(Color.parseColor("#EE111118"));
        panelBg.setCornerRadius(20);
        panelBg.setStroke(2, Color.parseColor("#44FFFFFF"));
        menuPanel.setBackground(panelBg);
        menuPanel.setPadding(25, 25, 25, 25);

        FrameLayout.LayoutParams panelParams = new FrameLayout.LayoutParams(750, 950);
        panelParams.gravity = Gravity.CENTER;
        menuPanel.setLayoutParams(panelParams);
        menuPanel.setVisibility(View.GONE);

        // Header Title
        TextView header = new TextView(activity);
        header.setText("KiraCheats v1.3 - GTA SA 2.11.311");
        header.setTextColor(Color.parseColor("#FFD700"));
        header.setTextSize(18);
        header.setTypeface(null, Typeface.BOLD);
        header.setGravity(Gravity.CENTER);
        menuPanel.addView(header);

        // Scroll Content
        ScrollView scroll = new ScrollView(activity);
        LinearLayout content = new LinearLayout(activity);
        content.setOrientation(LinearLayout.VERTICAL);

        // Safe Mode Checkbox
        boolean safeModeState = prefs.getBoolean(PREF_SAFE_MODE, true);
        CheckBox safeModeBox = new CheckBox(activity);
        safeModeBox.setText("Safe Mode (Recommended)");
        safeModeBox.setTextColor(Color.GREEN);
        safeModeBox.setChecked(safeModeState);
        safeModeBox.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                boolean checked = safeModeBox.isChecked();
                prefs.edit().putBoolean(PREF_SAFE_MODE, checked).apply();
                KiraBridge.nativeSetSafeMode(checked);
                Toast.makeText(activity, "Safe Mode: " + (checked ? "ENABLED" : "DISABLED"), Toast.LENGTH_SHORT).show();
            }
        });
        content.addView(safeModeBox);

        // Add Category Sections & Cheat Buttons
        addSectionHeader(content, "PLAYER & WEAPONS");
        addCheatButton(content, "Health, Armor & $250K", 1);
        addCheatButton(content, "Weapon Set 1", 10);
        addCheatButton(content, "Weapon Set 2", 11);
        addCheatButton(content, "Weapon Set 3", 12);
        addCheatButton(content, "Never Wanted", 20);
        addCheatButton(content, "Wanted Level Up", 21);
        addCheatButton(content, "Wanted Level Down", 22);
        addCheatButton(content, "Jetpack", 30);

        addSectionHeader(content, "TELEPORT SYSTEM");
        addTeleportButton(content, "Grove Street", 2495.0f, -1670.0f, 13.3f);
        addTeleportButton(content, "Los Santos Airport", 1680.0f, -2240.0f, 13.5f);
        addTeleportButton(content, "San Fierro Airport", -1420.0f, -280.0f, 14.0f);
        addTeleportButton(content, "Las Venturas Airport", 1610.0f, 1620.0f, 10.8f);
        addTeleportButton(content, "Mount Chiliad", -2300.0f, -1640.0f, 483.0f);
        addTeleportButton(content, "Area 69", 210.0f, 1900.0f, 17.6f);
        
        Button btnWaypoint = createStyledButton("Teleport to Waypoint [MARKER]");
        btnWaypoint.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                boolean ok = KiraBridge.nativeTeleportToWaypoint();
                showResultToast("Waypoint Teleport", ok);
            }
        });
        content.addView(btnWaypoint);

        Button btnReturn = createStyledButton("Return to Previous Location");
        btnReturn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                boolean ok = KiraBridge.nativeReturnToPreviousLocation();
                showResultToast("Return Teleport", ok);
            }
        });
        content.addView(btnReturn);

        addSectionHeader(content, "VEHICLES & WORLD");
        addCheatButton(content, "Spawn Apache", 41);
        addCheatButton(content, "Spawn Rhino Tank", 42);
        addCheatButton(content, "Spawn Hydra Jet", 43);
        addCheatButton(content, "Weather: Extra Sunny", 50);
        addCheatButton(content, "Weather: Sunny", 51);
        addCheatButton(content, "Weather: Cloudy", 52);
        addCheatButton(content, "Fast Time (Accelerate)", 90);
        addCheatButton(content, "Slow Time (Slow Motion)", 91);
        Button btnNormalTime = createStyledButton("Reset Game Speed (Normal 1.0x)");
        btnNormalTime.setBackgroundColor(Color.parseColor("#2E7D32")); // Distinct emerald green
        btnNormalTime.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                boolean ok = KiraBridge.nativeResetGameSpeed();
                showResultToast("Game Speed Reset to 1.0x", ok);
            }
        });
        content.addView(btnNormalTime);

        addSectionHeader(content, "MAP & DIAGNOSTICS");
        addCheatButton(content, "Reveal Full Map", 110);

        Button btnDebug = createStyledButton("Developer Diagnostics Dump");
        btnDebug.setBackgroundColor(Color.parseColor("#333344"));
        btnDebug.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                String dump = KiraBridge.nativeGetDebugDump();
                Toast.makeText(activity, dump, Toast.LENGTH_LONG).show();
            }
        });
        content.addView(btnDebug);

        scroll.addView(content);
        menuPanel.addView(scroll);

        rootLayout.addView(kButton);
        rootLayout.addView(menuPanel);
        decor.addView(rootLayout);
    }

    private void addSectionHeader(LinearLayout parent, String title) {
        TextView tv = new TextView(activity);
        tv.setText(title);
        tv.setTextColor(Color.parseColor("#00E5FF"));
        tv.setTextSize(14);
        tv.setTypeface(null, Typeface.BOLD);
        tv.setPadding(0, 20, 0, 10);
        parent.addView(tv);
    }

    private void addCheatButton(LinearLayout parent, final String name, final int cheatId) {
        final Button btn = createStyledButton(name + "  [READY]");
        btn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                btn.setText(name + "  [EXECUTING]");
                btn.setTextColor(Color.YELLOW);

                boolean ok = KiraBridge.nativeTriggerCheat(cheatId);
                
                if (ok) {
                    btn.setText(name + "  [READY]");
                    btn.setTextColor(Color.GREEN);
                } else {
                    btn.setText(name + "  [FAILED / DEBOUNCED]");
                    btn.setTextColor(Color.RED);
                }

                showResultToast(name, ok);
            }
        });
        parent.addView(btn);
    }

    private void addTeleportButton(LinearLayout parent, final String locationName, final float x, final float y, final float z) {
        Button btn = createStyledButton("Teleport: " + locationName);
        btn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                boolean ok = KiraBridge.nativeTeleportTo(x, y, z, locationName);
                showResultToast("Teleport " + locationName, ok);
            }
        });
        parent.addView(btn);
    }

    private Button createStyledButton(String text) {
        Button btn = new Button(activity);
        btn.setText(text);
        btn.setTextColor(Color.WHITE);
        btn.setTextSize(13);
        
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(Color.parseColor("#222230"));
        bg.setCornerRadius(10);
        bg.setStroke(1, Color.parseColor("#55FFFFFF"));
        btn.setBackground(bg);
        
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.setMargins(0, 5, 0, 5);
        btn.setLayoutParams(lp);
        return btn;
    }

    private void showResultToast(String name, boolean ok) {
        String msg = name + (ok ? ": Queued & Executed OK" : ": Action Rejected / Unavailable");
        Toast.makeText(activity, msg, Toast.LENGTH_SHORT).show();
    }

    private void toggleMenu() {
        isMenuOpen = !isMenuOpen;
        menuPanel.setVisibility(isMenuOpen ? View.VISIBLE : View.GONE);
    }
}
