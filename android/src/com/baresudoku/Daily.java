package com.baresudoku;

import java.util.ArrayList;
import java.util.Calendar;
import java.util.Collections;

final class Daily {
    static final String ARCHIVE_FIRST = "2025-01-01";
    static String date = "";
    static String day = "";
    static String month = "";
    static boolean menu;
    static boolean archive;

    static String today() {
        return dateKey(Calendar.getInstance());
    }

    static String dateKey(Calendar c) {
        int y = c.get(Calendar.YEAR), m = c.get(Calendar.MONTH) + 1, d = c.get(Calendar.DAY_OF_MONTH);
        return y + (m < 10 ? "-0" : "-") + m + (d < 10 ? "-0" : "-") + d;
    }

    static Calendar parseDate(String day) {
        Calendar c = Calendar.getInstance();
        c.clear();
        c.set(Integer.parseInt(day.substring(0, 4)), Integer.parseInt(day.substring(5, 7)) - 1, Integer.parseInt(day.substring(8, 10)));
        return c;
    }

    static int seed(String day, int level) {
        int ymd = Integer.parseInt(day.substring(0, 4)) * 10000 + Integer.parseInt(day.substring(5, 7)) * 100 + Integer.parseInt(day.substring(8, 10));
        return ymd * 8 + level + 1;
    }

    static String shift(String from, int days) {
        Calendar c = parseDate(from);
        c.add(Calendar.DAY_OF_MONTH, days);
        return dateKey(c);
    }

    static boolean inArchive(String day, String today) {
        if (!day.matches("\\d{4}-\\d{2}-\\d{2}") || !dateKey(parseDate(day)).equals(day)) return false;
        return day.compareTo(ARCHIVE_FIRST) >= 0 && day.compareTo(today) < 0;
    }

    private static ArrayList<String> log(String key) {
        ArrayList<String> days = new ArrayList<String>();
        for (String day : MainActivity.prefs.getString(key, "").split(";")) if (day.length() == 10) days.add(day);
        return days;
    }

    private static boolean logged(String key, String day) {
        return !day.isEmpty() && MainActivity.prefs.getString(key, "").contains(day);
    }

    static boolean solved(String day) {
        return logged("dl", day) || logged("dx", day);
    }

    static String mark(String day) {
        return logged("ds", day) ? "\u2605" : solved(day) ? "\u2713" : "";
    }

    static void select(String chosen) {
        day = chosen;
        month = chosen.substring(0, 8) + "01";
    }

    static void turn(int way) {
        month = shift(month, way < 0 ? -1 : 31).substring(0, 8) + "01";
    }

    static boolean canTurn(int way) {
        return way < 0 ? month.compareTo(ARCHIVE_FIRST) > 0 : shift(month, 31).substring(0, 8).compareTo(today()) <= 0;
    }

    static int monthLength() {
        return parseDate(month).getActualMaximum(Calendar.DAY_OF_MONTH);
    }

    static String dayAt(int number) {
        return shift(month, number - 1);
    }

    static int monthSolved() {
        int n = 0;
        for (int d = 1, last = monthLength(); d <= last; d++) if (solved(dayAt(d))) n++;
        return n;
    }

    static boolean locked() {
        return !Flavor.supporter() && !day.equals(today());
    }

    static void record(String day, boolean archived, boolean clean) {
        record(day, archived ? "dx" : "dl");
        if (clean) record(day, "ds");
    }

    private static void record(String day, String key) {
        ArrayList<String> days = log(key);
        if (days.contains(day)) return;
        days.add(day);
        Collections.sort(days);
        while (days.size() > 800) days.remove(0);
        StringBuilder sb = new StringBuilder();
        for (String d : days) {
            if (sb.length() > 0) sb.append(';');
            sb.append(d);
        }
        MainActivity.prefs.edit().putString(key, sb.toString()).apply();
    }

    static int streak() {
        Calendar c = Calendar.getInstance();
        if (!solved(dateKey(c))) c.add(Calendar.DAY_OF_MONTH, -1);
        int n = 0;
        while (solved(dateKey(c))) {
            n++;
            c.add(Calendar.DAY_OF_MONTH, -1);
        }
        return n;
    }
}
