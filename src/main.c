/* Motor test: forward, then backward, at 15%. Lift the wheels first. */
#include <stdio.h>
#include <string.h>

#include "control.h"
#include "safety.h"

static int run_step(float speed) {
    if (safety_interrupted()) return 0;
    if (control_drive(speed) != 0) return -1;
    safety_hold(2);
    if (control_stop() != 0) return -1;
    safety_hold(1);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2 || strcmp(argv[1], "--wheels-raised") != 0) {
        fprintf(stderr,
                "This test spins the motors.\n"
                "Lift the wheels off the ground, then run: %s --wheels-raised\n",
                argv[0]);
        return 1;
    }

    safety_install_handlers();

    if (control_init() != 0) {
        fprintf(stderr, "control_init failed\n");
        return 1;
    }

    printf("Forward, then backward: 15%% for 2 seconds each\n");
    int rc = run_step(15.0f);
    if (rc == 0) rc = run_step(-15.0f);

    control_close();

    if (safety_interrupted()) return 130;
    return rc ? 1 : 0;
}
