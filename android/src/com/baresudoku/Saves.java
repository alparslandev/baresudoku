package com.baresudoku;

import android.os.SystemClock;

final class Saves {
    static final String[] halves = new String[Sudoku.LEVELS];

    static void save() {
        synchronized (MainActivity.game) {
            Variant v = MainActivity.variant;
            MainActivity.prefs.edit().putString("g", MainActivity.game.encode(SystemClock.elapsedRealtime())).putString("dd", Daily.date).putBoolean("gr", MainActivity.ranked)
                .putString("vk", v == null ? "" : Integer.toString(v.shape.kind))
                .putString("vc", v == null || v.shape.kind != Variant.KIND_KILLER ? "" : cageText(v.shape))
                .putBoolean("da", Daily.archive).apply();
        }
    }

    static void useVariant(Variant v) {
        MainActivity.variant = v;
        MainActivity.game.setShape(v == null ? null : v.shape);
    }

    static String cageText(Variant.Shape shape) {
        StringBuilder sb = new StringBuilder(400);
        for (int c = 0; c < shape.size; c++) {
            if (c > 0) sb.append(',');
            sb.append(shape.cageOf[c]);
        }
        sb.append(';');
        for (int k = 0; k < shape.cageCount; k++) {
            if (k > 0) sb.append(',');
            sb.append(shape.cageSum[k]);
        }
        return sb.toString();
    }

    static boolean readCages(Variant.Shape shape, String text) {
        try {
            String[] parts = text.split(";", -1);
            if (parts.length != 2) return false;
            String[] cells = parts[0].split(",");
            String[] sums = parts[1].split(",");
            if (cells.length != shape.size || sums.length < 1 || sums.length > Variant.MAX_CAGES) return false;
            int[] cageOf = new int[shape.size];
            int[] cageSum = new int[sums.length];
            int[] members = new int[sums.length];
            for (int k = 0; k < sums.length; k++) {
                cageSum[k] = Integer.parseInt(sums[k]);
                if (cageSum[k] < 1 || cageSum[k] > 45) return false;
            }
            for (int c = 0; c < shape.size; c++) {
                cageOf[c] = Integer.parseInt(cells[c]);
                if (cageOf[c] < -1 || cageOf[c] >= sums.length) return false;
                if (cageOf[c] >= 0 && ++members[cageOf[c]] > 9) return false;
            }
            for (int m : members) if (m == 0) return false;
            shape.setCages(cageOf, cageSum, sums.length);
            return true;
        } catch (NumberFormatException e) {
            return false;
        }
    }

    static boolean restoreVariant() {
        useVariant(null);
        String kindText = MainActivity.prefs.getString("vk", "");
        if (kindText.isEmpty()) return true;
        if (!Flavor.store()) return false;
        int kind;
        try {
            kind = Integer.parseInt(kindText);
        } catch (NumberFormatException e) {
            return false;
        }
        if (kind < 0 || kind > Variant.KIND_MINI) return false;
        Variant v = new Variant(kind);
        if (kind == Variant.KIND_KILLER && !readCages(v.shape, MainActivity.prefs.getString("vc", ""))) return false;
        useVariant(v);
        return true;
    }

    static boolean playingHalf() {
        Game game = MainActivity.game;
        return game.active && !game.over() && MainActivity.variant == null && Daily.date.isEmpty();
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
            useVariant(null);
            game.loadHalf(s, level);
            putHalf(level, null);
        }
        Daily.date = "";
        Daily.archive = false;
        MainActivity.ranked = false;
        MainActivity.recorded = false;
        Review.offered = false;
        save();
        MainActivity.rateSaved();
        return true;
    }
}
