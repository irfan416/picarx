/* Run with `make test`. Uses fake hardware; no motor or servo moves. */
#include <fcntl.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "control.h"
#include "fake_hw.h"

#define LOG "build/fake_i2c.log"
#define REG_LEFT  (0x20 + 13)
#define REG_RIGHT (0x20 + 12)

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } \
} while (0)

/* Last value written to a register, or -1 if it was never written */
static int last_value(int reg) {
    unsigned char b[3];
    int value = -1;
    FILE *f = fopen(LOG, "rb");
    if (!f) return -1;
    while (fread(b, 1, 3, f) == 3) {
        if (b[0] == reg) value = (b[1] << 8) | b[2];
    }
    fclose(f);
    return value;
}

/* Start a long drive in the real CLI, interrupt it, and check it stopped */
static void check_signal_stops_motors(int sig) {
    unlink(LOG);
    pid_t pid = fork();
    if (pid == 0) {
        execl("./build/picarx_ctl_fake", "picarx_ctl", "drive", "50", "30", (char *)NULL);
        _exit(127);
    }
    for (int i = 0; i < 50 && last_value(REG_LEFT) != 500; i++) usleep(100000);
    CHECK(last_value(REG_LEFT) == 500);

    kill(pid, sig);
    int status = 0;
    waitpid(pid, &status, 0);

    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 130);
    CHECK(last_value(REG_LEFT) == 0);
    CHECK(last_value(REG_RIGHT) == 0);
}

int main(void) {
    setenv("PICARX_FAKE_LOG", LOG, 1);
    unlink(LOG);

    CHECK(control_drive(50) == -1);          // refused before init
    setenv("PICARX_ESTOP_FILE", "build/test.estop", 1);
    CHECK(control_estop_clear() == 0);

    /* Another program is driving: init fails, emergency stop must still reset */
    fake_dir_busy = 1;
    CHECK(control_init() == -1);
    CHECK(control_estop() == 0);
    CHECK(fake_reset_pulses == 1);
    control_close();
    fake_dir_busy = 0;
    CHECK(control_estop_active());
    CHECK(control_estop_clear() == 0);
    fake_reset_pulses = 0;

    CHECK(control_init() == 0);
    CHECK(last_value(0x21) == 1278);          // tilt 0 is servo -20 degrees
    CHECK(last_value(0x20) == 1389);          // steering 0 is servo -10 degrees
    CHECK(last_value(0x22) == 500);           // pan 0 faces forward (trim -90)
    control_cam_pan(90);
    CHECK(last_value(0x22) == 1500);          // 90 degrees left of forward
    control_cam_pan(-30);
    CHECK(last_value(0x22) == 500);           // no travel to the right

    CHECK(control_drive(40) == 0);
    CHECK(last_value(REG_LEFT) == 400 && last_value(REG_RIGHT) == 400);
    CHECK(control_drive(-250) == 0);         // clamped to 100%
    CHECK(last_value(REG_LEFT) == 1000);

    CHECK(control_drive(NAN) == 0);
    CHECK(last_value(REG_LEFT) == 0 && last_value(REG_RIGHT) == 0);
    CHECK(control_drive(INFINITY) == 0);
    CHECK(last_value(REG_LEFT) == 0);

    CHECK(control_drive(30) == 0);
    CHECK(control_stop() == 0);
    CHECK(last_value(REG_LEFT) == 0 && last_value(REG_RIGHT) == 0);
    CHECK(fake_reset_pulses == 0);

    /* Emergency stop stays on until it is cleared */
    CHECK(control_estop() == 0);
    CHECK(control_drive(30) == -1);
    CHECK(last_value(REG_LEFT) == 0 && last_value(REG_RIGHT) == 0);
    CHECK(control_drive(0) == 0);
    CHECK(control_estop_clear() == 0);
    CHECK(control_drive(30) == 0);
    CHECK(control_stop() == 0);

    /* Make every write fail: stop must report it and reset the HAT */
    int full = open("/dev/full", O_WRONLY);
    for (int i = 0; i < fake_fd_count; i++) dup2(full, fake_fds[i]);
    CHECK(control_drive(30) == -1);
    fake_reset_pulses = 0;
    CHECK(control_stop() == -1);
    CHECK(!control_estop_active());          // a write fault does not latch
    CHECK(fake_reset_pulses == 1);
    control_close();

    check_signal_stops_motors(SIGINT);       // Ctrl+C
    check_signal_stops_motors(SIGHUP);       // dropped SSH session
    check_signal_stops_motors(SIGTERM);

    printf(failures ? "%d check(s) failed\n" : "all C checks passed\n", failures);
    return failures ? 1 : 0;
}
