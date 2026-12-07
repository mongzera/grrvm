#include "program_restart.h"

static volatile int s_restart_requested = 0;
static volatile int s_restart_occurred = 0;

void program_restart_request(void) {
    s_restart_requested = 1;
}

int program_restart_pending(void) {
    return s_restart_requested;
}

int program_restart_poll(void) {
    if (s_restart_requested) {
        s_restart_requested = 0;
        s_restart_occurred = 1;
        return 1;
    }
    return 0;
}

int program_restart_occurred(void) {
    return s_restart_occurred;
}

int program_restart_take_occurred(void) {
    int v = s_restart_occurred;
    s_restart_occurred = 0;
    return v;
}

void program_restart_clear_occurred(void) {
    s_restart_occurred = 0;
}