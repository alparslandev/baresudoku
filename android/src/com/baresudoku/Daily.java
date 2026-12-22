package com.baresudoku;

import java.util.ArrayList;
import java.util.Calendar;
import java.util.Collections;

final class Daily {
    static String date = "";
    static boolean menu;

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

    static ArrayList<String> log() {
        ArrayList<String> days = new ArrayList<String>();
        for (String day : MainActivity.prefs.getString("dl", "").split(";")) if (day.length() == 10) days.add(day);
        return days;
    }

    static void record(String day) {
        ArrayList<String> days = log();
        if (days.contains(day)) return;
        days.add(day);
        Collections.sort(days);
        while (days.size() > 400) days.remove(0);
        StringBuilder sb = new StringBuilder();
        for (String d : days) {
            if (sb.length() > 0) sb.append(';');
            sb.append(d);
        }
        MainActivity.prefs.edit().putString("dl", sb.toString()).apply();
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
