#include <windows.h>
#include "Awake.h"

static int64_t lastInput;
static int held;

void awake_input(int64_t now) {
    lastInput = now;
}

int awake_expired(int64_t now) {
    return now - lastInput >= AWAKE_IDLE_PAUSE_MS;
}

void awake_hold(void) {
    if (held) return;
    held = 1;
    SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED);
}

void awake_release(void) {
    if (!held) return;
    held = 0;
    SetThreadExecutionState(ES_CONTINUOUS);
}
