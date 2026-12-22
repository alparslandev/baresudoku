#ifndef AWAKE_H
#define AWAKE_H

#include <stdint.h>

#define AWAKE_IDLE_PAUSE_MS (3 * 60 * 1000)

void awake_input(int64_t now);
int awake_expired(int64_t now);
void awake_hold(void);
void awake_release(void);

#endif
