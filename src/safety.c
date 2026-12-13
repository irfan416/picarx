#include <signal.h>
#include <string.h>
#include <time.h>

#include "safety.h"

static volatile sig_atomic_t g_interrupted = 0;

static void on_signal(int sig) {
    (void)sig;
    g_interrupted = 1;   // the main flow does the actual stopping
}

void safety_install_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT,  &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGHUP,  &sa, NULL);
    sigaction(SIGQUIT, &sa, NULL);

    // Writing to a closed terminal must not kill us before we stop the motors
    signal(SIGPIPE, SIG_IGN);
}

int safety_interrupted(void) {
    return g_interrupted;
}

void safety_hold(int seconds) {
    const struct timespec tick = { 0, 100 * 1000 * 1000 };

    for (long i = 0; i < (long)seconds * 10 && !g_interrupted; i++) {
        nanosleep(&tick, NULL);
    }
}
