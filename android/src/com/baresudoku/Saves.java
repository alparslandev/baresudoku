package com.baresudoku;

import android.os.SystemClock;

final class Saves {
    static final String[] halves = new String[Sudoku.LEVELS];

    static void save() {
        synchronized (MainActivity.game) {
            MainActivity.prefs.edit().putString("g", MainActivity.game.encode(SystemClock.elapsedRealtime())).putString("dd", Daily.date).putBoolean("gr", MainActivity.ranked).apply();
        }
    }

    static boolean playingHalf() {
        Game game = MainActivity.game;
        return game.active && !game.over() && Daily.date.isEmpty();
    }

    static boolean hasHalf(int level) {
        return halves[level] != null || (playingHalf() && MainActivity.game.level == level);
    }

    static void loadHalves() {
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            String s = MainActivity.prefs.getString("g" + level, null);
            halves[level] = Game.half(s, level) && !(playingHalf() && MainActivity.game.level == level) ? s : null;
        }
    }

    static void putHalf(int level, String s) {
        halves[level] = s;
        if (s == null) MainActivity.prefs.edit().remove("g" + level).apply();
        else MainActivity.prefs.edit().putString("g" + level, s).apply();
    }

    static void stashHalf() {
        if (playingHalf()) putHalf(MainActivity.game.level, MainActivity.game.encode(SystemClock.elapsedRealtime()));
    }

    static boolean resumeHalf(int level) {
        Game game = MainActivity.game;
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
        MainActivity.ranked = false;
        MainActivity.recorded = false;
        MainActivity.reviewOffered = false;
        save();
        MainActivity.rateSaved();
        return true;
    }
}
