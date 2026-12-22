package com.baresudoku;

import android.os.SystemClock;

final class Timer implements Runnable {
    final BoardView view;
    final Game game;
    final Awake awake;
    boolean idle;

    Timer(BoardView view) {
        this.view = view;
        game = view.game;
        awake = new Awake(view.host.getWindow(), SystemClock.elapsedRealtime());
    }

    void shown() {
        awake.input(SystemClock.elapsedRealtime());
        resume();
    }

    void hidden() {
        game.pause(SystemClock.elapsedRealtime());
        stop();
    }

    void focusChanged(boolean hasFocus) {
        if (hasFocus) {
            resume();
            return;
        }
        game.pause(SystemClock.elapsedRealtime());
        stop();
        Saves.save();
        view.invalidate();
    }

    void input() {
        awake.input(SystemClock.elapsedRealtime());
        if (idle) {
            idle = false;
            resume();
        }
    }

    void resume() {
        if (!view.overlay() && !idle && view.host.resumed && view.hasWindowFocus() && MainActivity.pendingLevel < 0) {
            game.resume(SystemClock.elapsedRealtime());
        }
        run();
        view.invalidate();
    }

    void stop() {
        view.removeCallbacks(this);
        awake.release();
    }

    public void run() {
        view.removeCallbacks(this);
        if (!game.running) {
            awake.release();
            return;
        }
        long now = SystemClock.elapsedRealtime();
        if (awake.expired(now)) {
            idle = true;
            game.pause(now);
            awake.release();
            Saves.save();
            view.invalidate();
            return;
        }
        awake.hold();
        view.invalidate();
        view.postDelayed(this, 1000);
    }
}
