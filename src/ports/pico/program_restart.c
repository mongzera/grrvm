#include "program_restart.h"

static volatile int s_restart_requested = 0;

void program_restart_request(void) {
    s_restart_requested = 1;
}

int program_restart_pending(void) {
    return s_restart_requested;
}

int program_restart_poll(void) {
    if (s_restart_requested) {
        s_restart_requested = 0;
        return 1;
    }
    return 0;
}