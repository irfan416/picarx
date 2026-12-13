#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "control.h"
#include "safety.h"

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage:\n"
        "  %s drive <speed_percent> [seconds]\n"
        "  %s steer <angle_deg> [seconds]\n"
        "  %s cam <pan_deg> <tilt_deg> [seconds]\n"
        "  %s stop\n"
        "  %s estop\n"
        "  %s clear              (allow driving after estop)\n"
        "\n"
        "Examples:\n"
        "  %s drive 15 2\n"
        "  %s steer 20 2\n"
        "  %s cam 30 0 2\n",
        prog, prog, prog, prog, prog, prog, prog, prog, prog
    );
}

static float to_f(const char *s) { return (float)strtod(s, NULL); }
static int   to_i(const char *s) { return (int)strtol(s, NULL, 10); }

static int run(int argc, char **argv) {
    const char *cmd = argv[1];

    if (strcmp(cmd, "stop") == 0) {
        printf("STOP\n");
        return control_stop();
    }

    if (strcmp(cmd, "estop") == 0) {
        printf("E-STOP\n");
        return control_estop();
    }

    if (strcmp(cmd, "drive") == 0 && argc >= 3) {
        float sp = to_f(argv[2]);
        int hold_s = (argc >= 4) ? to_i(argv[3]) : 0;
        int rc = 0;

        printf("DRIVE speed=%.1f%% hold=%ds\n", sp, hold_s);
        if (!safety_interrupted()) rc = control_drive(sp);
        if (rc == 0) safety_hold(hold_s);
        if (control_stop() != 0) rc = -1;
        return rc;
    }

    if (strcmp(cmd, "steer") == 0 && argc >= 3) {
        float deg = to_f(argv[2]);
        int hold_s = (argc >= 4) ? to_i(argv[3]) : 1;   // default 1s hold

        printf("STEER deg=%.1f hold=%ds\n", deg, hold_s);
        control_steer(deg);
        safety_hold(hold_s);
        return 0;
    }

    if (strcmp(cmd, "cam") == 0 && argc >= 4) {
        float pan  = to_f(argv[2]);
        float tilt = to_f(argv[3]);
        int hold_s = (argc >= 5) ? to_i(argv[4]) : 1;   // default 1s hold

        printf("CAM pan=%.1f tilt=%.1f hold=%ds\n", pan, tilt, hold_s);
        control_cam_pan(pan);
        control_cam_tilt(tilt);
        safety_hold(hold_s);
        return 0;
    }

    usage(argv[0]);
    return -1;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        usage(argv[0]);
        return 1;
    }

    // Needs no hardware, and must work while another program holds the pins
    if (strcmp(argv[1], "clear") == 0) {
        if (control_estop_clear() != 0) { perror("clear"); return 1; }
        printf("E-STOP cleared\n");
        return 0;
    }

    safety_install_handlers();

    if (control_init() != 0) {
        fprintf(stderr, "control_init failed\n");
        // An unresponsive HAT fails init, which is exactly when a reset is needed
        if (strcmp(argv[1], "stop") == 0 || strcmp(argv[1], "estop") == 0) {
            fprintf(stderr, "resetting the HAT anyway\n");
            if (control_estop() != 0) fprintf(stderr, "HAT still not responding: cut the power\n");
        }
        return 1;
    }

    int rc = run(argc, argv);
    control_close();

    if (safety_interrupted()) return 130;
    return rc ? 1 : 0;
}
