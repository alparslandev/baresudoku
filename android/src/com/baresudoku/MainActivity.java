package com.baresudoku;

import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.View;
import android.view.Window;
import android.view.WindowInsetsController;
import java.util.Arrays;

public class MainActivity extends Activity implements Runnable {
    static final Game game = new Game();
    static final Sudoku engine = new Sudoku();
    static SharedPreferences prefs;
    static BoardView current;
    static volatile int pendingLevel = -1;
    static volatile String pendingDaily = "";
    static boolean showTimer = true;
    static int theme;
    static boolean recorded;
    static boolean questBuild;
    static boolean ranked;

    BoardView view;
    boolean resumed;

    protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (prefs == null) {
            prefs = getApplicationContext().getSharedPreferences("s", MODE_PRIVATE);
            game.decode(prefs.getString("g", null));
            Daily.date = game.active ? prefs.getString("dd", "") : "";
            Daily.menu = !Daily.date.isEmpty() && !game.solved;
            Saves.loadHalves();
            showTimer = !"0".equals(prefs.getString("t", "1"));
            theme = Math.max(0, Math.min(Colors.THEMES - 1, prefs.getInt("th", 0)));
            recorded = game.solved;
            ranked = game.active && prefs.getBoolean("gr", false);
            questBuild = builtForQuest();
            if (game.active) rateSaved();
        }
        view = Flavor.view(this);
        current = view;
        setContentView(view);
    }

    @SuppressWarnings("deprecation")
    void applyBars(int color, boolean darkBars) {
        Window window = getWindow();
        window.setStatusBarColor(color);
        window.setNavigationBarColor(color);
        View decor = window.getDecorView();
        if (android.os.Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController bars = window.getInsetsController();
            int light = WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
            if (bars != null) bars.setSystemBarsAppearance(darkBars ? 0 : light, light);
        } else {
            int light = View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
            decor.setSystemUiVisibility((decor.getSystemUiVisibility() & ~light) | (darkBars ? 0 : light));
        }
        decor.setBackgroundColor(color);
    }

    boolean builtForQuest() {
        try {
            Bundle meta = getPackageManager().getApplicationInfo(getPackageName(), PackageManager.GET_META_DATA).metaData;
            return meta != null && meta.containsKey("com.oculus.supportedDevices");
        } catch (PackageManager.NameNotFoundException e) {
            return false;
        }
    }

    protected void onResume() {
        super.onResume();
        resumed = true;
        view.timer.shown();
    }

    protected void onPause() {
        super.onPause();
        resumed = false;
        view.timer.hidden();
        Saves.save();
    }

    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        view.timer.focusChanged(hasFocus);
    }

    protected void onDestroy() {
        super.onDestroy();
        if (current == view) current = null;
    }

    static int[] stats() {
        int[] a = new int[Sudoku.LEVELS * 4];
        String[] parts = prefs.getString("st", "").split(",");
        for (int i = 0; i < a.length && i < parts.length; i++) {
            try {
                a[i] = Math.max(0, Integer.parseInt(parts[i]));
            } catch (NumberFormatException e) {
                a[i] = 0;
            }
        }
        return a;
    }

    static void storeStats(int[] a) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < a.length; i++) {
            if (i > 0) sb.append(',');
            sb.append(a[i]);
        }
        prefs.edit().putString("st", sb.toString()).apply();
    }

    static void recordStart(int level) {
        int[] a = stats();
        a[level * 4]++;
        storeStats(a);
    }

    static void recordSolved(int level, int seconds, String day) {
        int[] a = stats();
        a[level * 4 + 1]++;
        a[level * 4 + 2] += seconds;
        if (a[level * 4 + 3] == 0 || seconds < a[level * 4 + 3]) a[level * 4 + 3] = seconds;
        storeStats(a);
        if (!day.isEmpty()) Daily.record(day);
    }

    void open(String url) {
        try {
            startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url)));
        } catch (RuntimeException e) {
            return;
        }
    }

    void share(String text) {
        Intent send = new Intent(Intent.ACTION_SEND);
        send.setType("text/plain");
        send.putExtra(Intent.EXTRA_TEXT, text);
        try {
            startActivity(Intent.createChooser(send, null));
        } catch (RuntimeException e) {
            return;
        }
    }

    protected void onActivityResult(int request, int result, Intent data) {
        Review.result(this, request, result);
        Flavor.result(this, request, result, data);
    }

    public void run() {
        Sudoku worker = new Sudoku();
        int level = pendingLevel;
        String day = pendingDaily;
        if (!day.isEmpty()) worker.seed(Daily.seed(day, level));
        int[] puzzle = worker.generate(level);
        synchronized (game) {
            Saves.stashHalf();
            if (day.isEmpty()) Saves.putHalf(level, null);
            game.start(puzzle, worker.solution, level);
            game.rating = worker.rating;
        }
        Daily.date = day;
        ranked = day.isEmpty();
        recorded = false;
        Review.offered = false;
        recordStart(level);
        Saves.save();
        pendingLevel = -1;
        BoardView v = current;
        if (v != null) v.postInvalidate();
    }

    static void rateSaved() {
        new Thread(new Runnable() {
            public void run() {
                int[] given;
                synchronized (game) {
                    given = game.given.clone();
                }
                int rating = new Sudoku().rate(given);
                synchronized (game) {
                    if (game.active && Arrays.equals(given, game.given)) game.rating = rating;
                }
                BoardView v = current;
                if (v != null) v.postInvalidate();
            }
        }).start();
    }

    void generate(int level, boolean daily) {
        if (pendingLevel >= 0) return;
        pendingDaily = daily ? Daily.today() : "";
        pendingLevel = level;
        new Thread(this).start();
    }

    public void onBackPressed() {
        if (!view.back()) super.onBackPressed();
    }
}
