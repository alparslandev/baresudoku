package com.baresudoku;

import android.os.SystemClock;

final class Saves {
    private static final char CAGES_END = '#';
    private static final String DAILY_PREFIX = "d2";
    private static final int DAILY_HALVES = 40;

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
        int kind;
        try {
            kind = Integer.parseInt(kindText);
        } catch (NumberFormatException e) {
            return false;
        }
        if (kind < 0 || kind >= Variant.KINDS || !MainActivity.variantOpen(kind)) return false;
        Variant v = new Variant(kind);
        if (kind == Variant.KIND_KILLER && !readCages(v.shape, MainActivity.prefs.getString("vc", ""))) return false;
        useVariant(v);
        return true;
    }

    private static String halfKey(int kind, String day, int level) {
        return kind >= 0 ? "v" + kind + level : day.isEmpty() ? "g" + level : "d" + day + "." + level;
    }

    private static String playingKey() {
        Game game = MainActivity.game;
        if (!game.active || game.over()) return "";
        return halfKey(MainActivity.variant == null ? -1 : MainActivity.variant.shape.kind, Daily.date, game.level);
    }

    private static int menuKind() {
        return MainActivity.variantOpen(MainActivity.menuKind) ? MainActivity.menuKind : -1;
    }

    private static String menuKey(int level) {
        return halfKey(menuKind(), Daily.menu ? Daily.day : "", level);
    }

    static boolean hasHalf(int level) {
        String key = menuKey(level);
        return key.equals(playingKey()) || MainActivity.prefs.contains(key);
    }

    static void loadHalves() {
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            String key = halfKey(-1, "", level);
            if (key.equals(playingKey()) || !Game.half(MainActivity.prefs.getString(key, null), level, null)) dropHalf(key);
        }
    }

    private static void dropHalf(String key) {
        if (MainActivity.prefs.contains(key)) MainActivity.prefs.edit().remove(key).apply();
    }

    static void dropHalf(int kind, String day, int level) {
        dropHalf(halfKey(kind, day, level));
    }

    static void stashHalf() {
        String key = playingKey();
        if (key.isEmpty()) return;
        Variant v = MainActivity.variant;
        String cages = v != null && v.shape.kind == Variant.KIND_KILLER ? cageText(v.shape) + CAGES_END : "";
        MainActivity.prefs.edit().putString(key, cages + MainActivity.game.encode(SystemClock.elapsedRealtime())).apply();
        if (key.startsWith(DAILY_PREFIX)) dropOldestDaily(key);
    }

    private static void dropOldestDaily(String kept) {
        int count = 0;
        String oldest = null;
        for (String key : MainActivity.prefs.getAll().keySet()) {
            if (!key.startsWith(DAILY_PREFIX)) continue;
            count++;
            if (!key.equals(kept) && (oldest == null || key.compareTo(oldest) < 0)) oldest = key;
        }
        if (count > DAILY_HALVES) dropHalf(oldest);
    }

    static boolean resumeHalf(int level) {
        Game game = MainActivity.game;
        String key = menuKey(level), day = Daily.menu ? Daily.day : "";
        int kind = menuKind();
        synchronized (game) {
            if (key.equals(playingKey())) return true;
            String s = MainActivity.prefs.getString(key, "");
            Variant v = kind < 0 ? null : new Variant(kind);
            Variant.Shape shape = v == null ? null : v.shape;
            int cut = s.indexOf(CAGES_END);
            boolean caged = kind != Variant.KIND_KILLER || cut > 0 && readCages(shape, s.substring(0, cut));
            s = s.substring(cut + 1);
            if (!caged || !Game.half(s, level, shape)) {
                dropHalf(key);
                return false;
            }
            stashHalf();
            useVariant(v);
            game.loadHalf(s, level, shape);
            dropHalf(key);
        }
        Daily.date = day;
        Daily.archive = !day.isEmpty() && !day.equals(Daily.today());
        MainActivity.ranked = false;
        MainActivity.recorded = false;
        save();
        if (kind < 0) MainActivity.rateSaved();
        return true;
    }
}
