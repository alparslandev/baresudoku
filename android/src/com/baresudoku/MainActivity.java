package com.baresudoku;

import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Bundle;
import android.view.KeyEvent;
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
    static volatile int pendingKind = -1;
    static volatile Variant variant;
    static int menuKind = -1;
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
            if (Saves.restoreVariant()) game.decode(prefs.getString("g", null));
            if (!game.active) Saves.useVariant(null);
            Daily.date = game.active ? prefs.getString("dd", "") : "";
            Daily.menu = !Daily.date.isEmpty() && !game.solved;
            Daily.archive = game.active && prefs.getBoolean("da", false);
            boolean supporter = Flavor.supporter();
            menuKind = variant != null && variantOpen(variant.shape.kind) ? variant.shape.kind : -1;
            Daily.select(supporter && Daily.menu ? Daily.date : Daily.today());
            Saves.loadHalves();
            showTimer = !"0".equals(prefs.getString("t", "1"));
            theme = Math.max(0, Math.min(Colors.THEMES - 1, prefs.getInt("th", 0)));
            recorded = game.solved;
            ranked = game.active && prefs.getBoolean("gr", false);
            questBuild = builtForQuest();
            if (game.active && variant == null) rateSaved();
        }
        view = Flavor.view(this);
        current = view;
        setContentView(view);
        if (state == null) Links.open(this, getIntent());
    }

    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        Links.open(this, intent);
    }

    static boolean playing(int[] given) {
        return game.active && !game.over() && variant == null && Arrays.equals(given, game.given);
    }

    void startShared(SharedPuzzle shared) {
        synchronized (game) {
            Saves.stashHalf();
            Saves.putHalf(shared.level, null);
            Saves.useVariant(null);
            game.start(shared.given, shared.solution, shared.level);
            game.rating = shared.rating;
        }
        Daily.date = "";
        Daily.menu = false;
        Daily.archive = false;
        menuKind = -1;
        ranked = false;
        recorded = false;
        Stats.recordStart(shared.level);
        Saves.save();
        view.menu.hide();
        view.invalidate();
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
        int level = pendingLevel;
        int kind = pendingKind;
        String day = pendingDaily;
        Variant shaped = null;
        int[] puzzle;
        int[] solution;
        int rating = 0;
        if (variantOpen(kind)) {
            shaped = new Variant(kind);
            puzzle = shaped.generate(level);
            solution = shaped.solution;
        } else {
            Sudoku worker = new Sudoku();
            if (!day.isEmpty()) worker.seed(Daily.seed(day, level));
            puzzle = worker.generate(level);
            solution = worker.solution;
            rating = worker.rating;
        }
        synchronized (game) {
            Saves.stashHalf();
            if (shaped == null && day.isEmpty()) Saves.putHalf(level, null);
            Saves.useVariant(shaped);
            game.start(puzzle, solution, level);
            game.rating = rating;
        }
        Daily.date = day;
        Daily.archive = !day.isEmpty() && !day.equals(Daily.today());
        ranked = shaped == null && day.isEmpty();
        recorded = false;
        if (shaped == null) Stats.recordStart(level);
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

    static boolean variantOpen(int kind) {
        return kind >= 0 && (Flavor.supporter() || Variant.freeKind(kind));
    }

    static boolean themeOpen(int k) {
        return Flavor.supporter() || k == 0 || k == Colors.PAPER;
    }

    static int activeTheme() {
        return themeOpen(theme) ? theme : 0;
    }

    void generate(int level) {
        if (pendingLevel >= 0) return;
        boolean supporter = Flavor.supporter();
        int kind = variantOpen(menuKind) ? menuKind : -1;
        pendingDaily = Daily.menu && kind < 0 ? (supporter ? Daily.day : Daily.today()) : "";
        pendingKind = kind;
        pendingLevel = level;
        new Thread(this).start();
    }

    public boolean onKeyDown(int code, KeyEvent event) {
        return view != null && view.key(code, event) || super.onKeyDown(code, event);
    }

    public void onBackPressed() {
        if (!view.back()) super.onBackPressed();
    }
}
