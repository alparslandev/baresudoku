package com.baresudoku;

import android.content.Intent;

final class Flavor {
    static BoardView view(MainActivity host) {
        return new BoardView(host);
    }

    static void result(MainActivity host, int request, int result, Intent data) {
    }

    static boolean store() {
        return false;
    }

    static boolean supporter() {
        return true;
    }

    static boolean linksToPlay() {
        return true;
    }

    static boolean board() {
        return false;
    }

    static void openBoard(MainActivity host) {
    }

    static void postScore(MainActivity host, int level, int seconds) {
    }

    static void askReview(MainActivity host) {
    }
}
