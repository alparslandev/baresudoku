#include "app.h"

int64_t nowMs(void) {
    return g_get_monotonic_time() / 1000;
}

bool showTimer = true;
bool idle;
static guint clockSource;

static gboolean tick(void *data) {
    clockSource = 0;
    run();
    return G_SOURCE_REMOVE;
}

static void killClock(void) {
    if (clockSource) g_source_remove(clockSource);
    clockSource = 0;
}

void stopTimer(void) {
    killClock();
    awake_release();
}

void run(void) {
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
    clockSource = g_timeout_add(1000, tick, NULL);
}

void resumeIfAllowed(void) {
    if (!overlay() && !idle && pendingLevel < 0 && focused()) game_resume(&game, nowMs());
    run();
    invalidate();
}

void input(void) {
    awake_input(nowMs());
    if (idle) {
        idle = false;
        resumeIfAllowed();
    }
}

void shown(void) {
    awake_input(nowMs());
    resumeIfAllowed();
}

void hidden(void) {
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
