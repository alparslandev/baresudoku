package com.baresudoku;

import android.content.Intent;

final class Flavor {
    static BoardView view(MainActivity host) {
        return new SupportView(host);
    }

    static void result(MainActivity host, int request, int result, Intent data) {
        Store.result(host, request, result, data);
    }

    static boolean store() {
        return true;
    }

    static boolean supporter() {
        return Store.supporter();
    }

    static boolean linksToPlay() {
        return false;
    }

    static boolean board() {
        return false;
    }

    static void openBoard(MainActivity host) {
    }

    static void postScore(MainActivity host, int level, int seconds) {
    }

    static void askReview(MainActivity host) {
        if (Review.installedFromAppGallery(host)) Review.openStore(host);
    }
}
