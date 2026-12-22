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
    static boolean reviewOffered;
    static boolean questBuild;
    static boolean ranked;
    static final String[] halves = new String[Sudoku.LEVELS];

    BoardView view;
    boolean resumed;

    protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (prefs == null) {
            prefs = getApplicationContext().getSharedPreferences("s", MODE_PRIVATE);
            game.decode(prefs.getString("g", null));
            Daily.date = game.active ? prefs.getString("dd", "") : "";
            Daily.menu = !Daily.date.isEmpty() && !game.solved;
            loadHalves();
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
        view.shown();
    }

    protected void onPause() {
        super.onPause();
        resumed = false;
        view.hidden();
        save();
    }

    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        view.focusChanged(hasFocus);
    }

    protected void onDestroy() {
        super.onDestroy();
        if (current == view) current = null;
    }

    static void save() {
        synchronized (game) {
            prefs.edit().putString("g", game.encode(SystemClock.elapsedRealtime())).putString("dd", Daily.date).putBoolean("gr", ranked).apply();
        }
    }

    static boolean playingHalf() {
        return game.active && !game.over() && Daily.date.isEmpty();
    }

    static boolean hasHalf(int level) {
        return halves[level] != null || (playingHalf() && game.level == level);
    }

    static void loadHalves() {
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            String s = prefs.getString("g" + level, null);
            halves[level] = Game.half(s, level) && !(playingHalf() && game.level == level) ? s : null;
        }
    }

    static void putHalf(int level, String s) {
        halves[level] = s;
        if (s == null) prefs.edit().remove("g" + level).apply();
        else prefs.edit().putString("g" + level, s).apply();
    }

    static void stashHalf() {
        if (playingHalf()) putHalf(game.level, game.encode(SystemClock.elapsedRealtime()));
    }

    static boolean resumeHalf(int level) {
        synchronized (game) {
            if (playingHalf() && game.level == level) return true;
            String s = halves[level];
            if (!Game.half(s, level)) {
                putHalf(level, null);
                return false;
            }
            stashHalf();
            game.loadHalf(s, level);
            putHalf(level, null);
        }
        Daily.date = "";
        ranked = false;
        recorded = false;
        reviewOffered = false;
        save();
        rateSaved();
        return true;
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

    static final int REVIEW_EVERY = 2;

    static boolean reviewDue() {
        if (questBuild) return false;
        int[] a = stats();
        int total = 0;
        for (int level = 0; level < Sudoku.LEVELS; level++) total += a[level * 4 + 1];
        int asked = prefs.getInt("rv", 0);
        if (asked == Integer.MAX_VALUE || total < REVIEW_EVERY || total - asked < REVIEW_EVERY) return false;
        prefs.edit().putInt("rv", total).apply();
        return true;
    }

    static void offerReviewIfDue() {
        reviewOffered = reviewDue();
    }

    void rateTapped() {
        prefs.edit().putInt("rv", Integer.MAX_VALUE).apply();
        reviewOffered = false;
        openStore();
    }

    static final String APPGALLERY = "com.huawei.appmarket";
    static final String APPGALLERY_PAGE = "appmarket://details?id=com.baresudoku";
    static final int RATE_REQUEST = 1;
    static final int GALLERY_RATED = 102;
    static final int GALLERY_COMMENTED = 103;
    static final int GALLERY_CANCELLED = 108;

    boolean installedFromAppGallery() {
        return APPGALLERY.equals(getPackageManager().getInstallerPackageName(getPackageName()));
    }

    void openStore() {
        if (installedFromAppGallery()) {
            try {
                startActivityForResult(new Intent(APPGALLERY + ".intent.action.guidecomment").setPackage(APPGALLERY), RATE_REQUEST);
            } catch (RuntimeException e) {
                open(APPGALLERY_PAGE);
            }
            return;
        }
        try {
            startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("market://details?id=com.baresudoku")));
        } catch (RuntimeException e) {
            open("https://play.google.com/store/apps/details?id=com.baresudoku");
        }
    }

    protected void onActivityResult(int request, int result, Intent data) {
        boolean galleryRefused = result > 100 && result != GALLERY_RATED && result != GALLERY_COMMENTED && result != GALLERY_CANCELLED;
        if (request == RATE_REQUEST && galleryRefused) open(APPGALLERY_PAGE);
        Flavor.result(this, request, result, data);
    }

    public void run() {
        Sudoku worker = new Sudoku();
        int level = pendingLevel;
        String day = pendingDaily;
        if (!day.isEmpty()) worker.seed(Daily.seed(day, level));
        int[] puzzle = worker.generate(level);
        synchronized (game) {
            stashHalf();
            if (day.isEmpty()) putHalf(level, null);
            game.start(puzzle, worker.solution, level);
            game.rating = worker.rating;
        }
        Daily.date = day;
        ranked = day.isEmpty();
        recorded = false;
        reviewOffered = false;
        recordStart(level);
        save();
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
