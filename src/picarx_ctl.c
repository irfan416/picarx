#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "control.h"

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage:\n"
        "  %s drive <speed_percent> [seconds]\n"
        "  %s steer <angle_deg> [seconds]\n"
        "  %s cam <pan_deg> <tilt_deg> [seconds]\n"
        "  %s stop\n"
        "\n"
        "Examples:\n"
        "  %s drive 15 2\n"
        "  %s steer 20 2\n"
        "  %s cam 30 0 2\n",
        prog, prog, prog, prog, prog, prog, prog
    );
}

static float to_f(const char *s) { return (float)strtod(s, NULL); }
static int   to_i(const char *s) { return (int)strtol(s, NULL, 10); }

int main(int argc, char **argv) {
    if (argc < 2) {
        usage(argv[0]);
        return 1;
    }

    if (control_init() != 0) {
        fprintf(stderr, "control_init failed\n");
        return 1;
    }

    const char *cmd = argv[1];
    int hold_s = 0;

    if (strcmp(cmd, "stop") == 0) {
        control_stop();
        printf("STOP\n");
        control_close();
        return 0;
    }

    if (strcmp(cmd, "drive") == 0) {
        if (argc < 3) { usage(argv[0]); control_close(); return 1; }
        float sp = to_f(argv[2]);
        hold_s = (argc >= 4) ? to_i(argv[3]) : 0;

        printf("DRIVE speed=%.1f%% hold=%ds\n", sp, hold_s);
        control_drive(sp);

        if (hold_s > 0) sleep(hold_s);
        control_stop();
        control_close();
        return 0;
    }

    if (strcmp(cmd, "steer") == 0) {
        if (argc < 3) { usage(argv[0]); control_close(); return 1; }
        float deg = to_f(argv[2]);
        hold_s = (argc >= 4) ? to_i(argv[3]) : 1;   // default 1s hold

        printf("STEER deg=%.1f hold=%ds\n", deg, hold_s);
        control_steer(deg);

        sleep(hold_s);
        // don't stop motors (steering is separate), just close cleanly
        control_close();
        return 0;
    }

    if (strcmp(cmd, "cam") == 0) {
        if (argc < 4) { usage(argv[0]); control_close(); return 1; }
        float pan  = to_f(argv[2]);
        float tilt = to_f(argv[3]);
        hold_s = (argc >= 5) ? to_i(argv[4]) : 1;   // default 1s hold

        printf("CAM pan=%.1f tilt=%.1f hold=%ds\n", pan, tilt, hold_s);
        control_cam_pan(pan);
        control_cam_tilt(tilt);

        sleep(hold_s);
        control_close();
        return 0;
    }

    fprintf(stderr, "Unknown command: %s\n", cmd);
    usage(argv[0]);
    control_close();
    return 1;
}
