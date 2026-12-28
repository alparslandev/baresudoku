package com.baresudoku;

import java.util.ArrayList;
import java.util.Calendar;
import java.util.Collections;

final class Daily {
    static final String ARCHIVE_FIRST = "2025-01-01";
    static String date = "";
    static String day = "";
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

    static ArrayList<String> log() {
        return log("dl");
    }

    static ArrayList<String> log(String key) {
        ArrayList<String> days = new ArrayList<String>();
        for (String day : MainActivity.prefs.getString(key, "").split(";")) if (day.length() == 10) days.add(day);
        return days;
    }

    static boolean solved(String day) {
        return log("dl").contains(day) || log("dx").contains(day);
    }

    static void record(String day, boolean archived) {
        String key = archived ? "dx" : "dl";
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
        ArrayList<String> days = log();
        Calendar c = Calendar.getInstance();
        if (!days.contains(dateKey(c))) c.add(Calendar.DAY_OF_MONTH, -1);
        int n = 0;
        while (days.contains(dateKey(c))) {
            n++;
            c.add(Calendar.DAY_OF_MONTH, -1);
        }
        return n;
    }
}
