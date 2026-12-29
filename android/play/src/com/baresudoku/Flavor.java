package com.baresudoku;

import android.content.Intent;

final class Flavor {
    static BoardView view(MainActivity host) {
        Board.start(host);
        return new SupportView(host);
    }

    static void result(MainActivity host, int request, int result, Intent data) {
    }

    static boolean store() {
        return true;
    }

    static boolean supporter() {
        return Store.supporter();
    }

    static boolean linksToPlay() {
        return true;
    }

    static boolean board() {
        return Board.started;
    }

    static void openBoard(MainActivity host) {
        Board.open(host);
    }

    static void postScore(MainActivity host, int level, int seconds) {
        Board.post(host, level, seconds);
    }

    static void askReview(MainActivity host) {
        InAppReview.ask(host);
    }
}
