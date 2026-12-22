package com.baresudoku;

import android.content.Intent;
import android.net.Uri;

final class Review {
    static final int REVIEW_EVERY = 2;
    static final String APPGALLERY = "com.huawei.appmarket";
    static final String APPGALLERY_PAGE = "appmarket://details?id=com.baresudoku";
    static final int RATE_REQUEST = 1;
    static final int GALLERY_RATED = 102;
    static final int GALLERY_COMMENTED = 103;
    static final int GALLERY_CANCELLED = 108;
    static final long ASK_DELAY_MS = 1500;

    static boolean rateShown() {
        return !MainActivity.questBuild;
    }

    static boolean due() {
        if (MainActivity.questBuild) return false;
        int[] a = Stats.read();
        int total = 0;
        for (int level = 0; level < Sudoku.LEVELS; level++) total += a[level * 4 + 1];
        int asked = MainActivity.prefs.getInt("rv", 0);
        if (asked == Integer.MAX_VALUE) asked = 0;
        if (total < REVIEW_EVERY || total - asked < REVIEW_EVERY) return false;
        MainActivity.prefs.edit().putInt("rv", total).apply();
        return true;
    }

    static void askIfDue(MainActivity host, android.view.View view) {
        if (!due()) return;
        view.postDelayed(new Runnable() {
            public void run() {
                Flavor.askReview(host);
            }
        }, ASK_DELAY_MS);
    }

    static void tapped(MainActivity host) {
        openStore(host);
    }

    static boolean installedFromAppGallery(MainActivity host) {
        return APPGALLERY.equals(host.getPackageManager().getInstallerPackageName(host.getPackageName()));
    }

    static void openStore(MainActivity host) {
        if (installedFromAppGallery(host)) {
            try {
                host.startActivityForResult(new Intent(APPGALLERY + ".intent.action.guidecomment").setPackage(APPGALLERY), RATE_REQUEST);
            } catch (RuntimeException e) {
                host.open(APPGALLERY_PAGE);
            }
            return;
        }
        try {
            host.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("market://details?id=com.baresudoku")));
        } catch (RuntimeException e) {
            host.open("https://play.google.com/store/apps/details?id=com.baresudoku");
        }
    }

    static void result(MainActivity host, int request, int result) {
        boolean galleryRefused = result > 100 && result != GALLERY_RATED && result != GALLERY_COMMENTED && result != GALLERY_CANCELLED;
        if (request == RATE_REQUEST && galleryRefused) host.open(APPGALLERY_PAGE);
    }
}
