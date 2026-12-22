#include "app.h"

int64_t nowMs() {
    return (int64_t)GetTickCount64();
}

bool showTimer = true;

bool idle;

bool timerOn;

static bool focused() {
    return window && GetForegroundWindow() == window && !IsIconic(window);
}

static void killClock() {
    if (timerOn && window) KillTimer(window, TIMER_CLOCK);
    timerOn = false;
}

void stopTimer() {
    killClock();
    awake_release();
}

void run() {
    killClock();
    if (!game.running) {
        awake_release();
        return;
    }
    int64_t now = nowMs();
    if (awake_expired(now)) {
        idle = true;
        game_pause(&game, now);
        awake_release();
        saveGame();
        invalidate();
        return;
    }
    awake_hold();
    invalidate();
    if (window) timerOn = SetTimer(window, TIMER_CLOCK, 1000, NULL) != 0;
}

void resumeIfAllowed() {
    if (!overlay() && !idle && pendingLevel < 0 && focused()) game_resume(&game, nowMs());
    run();
    invalidate();
}

void input() {
    awake_input(nowMs());
    if (idle) {
        idle = false;
        resumeIfAllowed();
    }
}

void shown() {
    awake_input(nowMs());
    resumeIfAllowed();
}

void hidden() {
    game_pause(&game, nowMs());
    stopTimer();
    saveGame();
    invalidate();
}

void focusChanged(bool isFocused) {
    if (isFocused) {
        resumeIfAllowed();
        return;
    }
    game_pause(&game, nowMs());
    stopTimer();
    saveGame();
    invalidate();
}
