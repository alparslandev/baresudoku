package com.baresudoku;

import android.content.Intent;

final class Flavor {
    static BoardView view(MainActivity host) {
        return new SupportView(host);
    }

    static void result(MainActivity host, int request, int result, Intent data) {
        HmsStore.result(host, request, result, data);
    }
}
