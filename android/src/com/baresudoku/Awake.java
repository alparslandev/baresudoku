package com.baresudoku;

import android.view.Window;
import android.view.WindowManager;

final class Awake {
    static final long IDLE_PAUSE_MS = 3 * 60 * 1000;
    private final Window window;
    private long lastInput;
    private boolean held;

    Awake(Window window, long now) {
        this.window = window;
        lastInput = now;
    }

    void input(long now) {
        lastInput = now;
    }

    boolean expired(long now) {
        return now - lastInput >= IDLE_PAUSE_MS;
    }

    void hold() {
        if (held) return;
        held = true;
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    void release() {
        if (!held) return;
        held = false;
        window.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }
}
