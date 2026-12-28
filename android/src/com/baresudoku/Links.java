package com.baresudoku;

import android.content.Intent;
import android.net.Uri;

final class Links {
    static void open(MainActivity host, Intent intent) {
        if (intent == null || !Intent.ACTION_VIEW.equals(intent.getAction()) || (intent.getFlags() & Intent.FLAG_ACTIVITY_LAUNCHED_FROM_HISTORY) != 0) return;
        Uri link = intent.getData();
        if (link == null || !link.isHierarchical() || MainActivity.pendingLevel >= 0) return;
        if ("daily".equals(link.getLastPathSegment())) openDaily(host, link);
        else openPuzzle(host, link);
    }

    private static void openDaily(MainActivity host, Uri link) {
        String day = link.getQueryParameter("d");
        String today = Daily.today();
        boolean archived = day != null && Daily.inArchive(day, today);
        if (link.getQueryParameter("w") != null || archived && !Flavor.supporter()) {
            openInBrowser(host, link);
            return;
        }
        host.view.menu.showDaily(archived ? day : today);
    }

    private static void openPuzzle(final MainActivity host, final Uri link) {
        String text = puzzleText(link);
        if (text == null) return;
        final int[] given = SharedPuzzle.parse(text);
        if (given == null) {
            openInBrowser(host, link);
            return;
        }
        if (MainActivity.playing(given)) {
            host.view.menu.hide();
            return;
        }
        new Thread(new Runnable() {
            public void run() {
                final SharedPuzzle shared = SharedPuzzle.read(given);
                host.runOnUiThread(new Runnable() {
                    public void run() {
                        if (host.isDestroyed() || MainActivity.pendingLevel >= 0) return;
                        if (shared == null) openInBrowser(host, link);
                        else host.startShared(shared);
                    }
                });
            }
        }).start();
    }

    private static String puzzleText(Uri link) {
        String text = link.getQueryParameter("p");
        String fragment = link.getEncodedFragment();
        return text != null || fragment == null ? text : Uri.parse("?" + fragment).getQueryParameter("p");
    }

    private static void openInBrowser(MainActivity host, Uri link) {
        Intent browser = Intent.makeMainSelectorActivity(Intent.ACTION_MAIN, Intent.CATEGORY_APP_BROWSER);
        browser.setData(link);
        browser.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        try {
            host.startActivity(browser);
        } catch (RuntimeException e) {
            return;
        }
    }
}
