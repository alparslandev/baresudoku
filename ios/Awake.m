#include <TargetConditionals.h>
#if TARGET_OS_MACCATALYST
#include <IOKit/pwr_mgt/IOPMLib.h>
#elif TARGET_OS_IOS
#import <UIKit/UIKit.h>
#endif
#include "Awake.h"

static int64_t lastInput;
static int held;
#if TARGET_OS_MACCATALYST
static IOPMAssertionID displayAssertion;
#endif

void awake_input(int64_t now) {
    lastInput = now;
}

int awake_expired(int64_t now) {
    return now - lastInput >= AWAKE_IDLE_PAUSE_MS;
}

static void keepDisplayOn(int on) {
#if TARGET_OS_MACCATALYST
    if (on) IOPMAssertionCreateWithName(kIOPMAssertionTypePreventUserIdleDisplaySleep, kIOPMAssertionLevelOn, CFSTR("Bare Sudoku"), &displayAssertion);
    else IOPMAssertionRelease(displayAssertion);
#elif TARGET_OS_IOS
    UIApplication.sharedApplication.idleTimerDisabled = on ? YES : NO;
#else
    (void)on;
#endif
}

void awake_hold(void) {
    if (held) return;
    held = 1;
    keepDisplayOn(1);
}

void awake_release(void) {
    if (!held) return;
    held = 0;
    keepDisplayOn(0);
}
