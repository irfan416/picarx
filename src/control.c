#include <stdlib.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <gpiod.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#include "robot_hat.h"
#include "pwm_hat.h"
#include "servo_hat.h"
#include "control.h"

#define I2C_BUS  "/dev/i2c-1"
#define HAT_ADDR 0x14

// Direction pins (BCM)
#define LEFT_DIR_BCM   23   // D4
#define RIGHT_DIR_BCM  24   // D5

// Motor PWM channels (P13 = left, P12 = right)
#define LEFT_PWM_CH    13
#define RIGHT_PWM_CH   12

// Robot HAT microcontroller reset line, active low
#define MCU_RESET_BCM  5

// Servo channels
#define STEER_CH       0
#define CAM_TILT_CH    1
#define CAM_PAN_CH     2

// Timers (per python mapping timer_index=channel/4)
#define SERVO_TIMER_INDEX   0      // channels 0..3
#define MOTOR_TIMER_INDEX   3      // channels 12..15

// 72MHz clock on the HAT MCU (matches python pwm.py)
#define CLOCK_HZ 72000000

// ✅ Servos: 50Hz with 1us ticks => prescaler=72, arr=20000
#define SERVO_PSC   72
#define SERVO_ARR   20000

// ✅ Motors: ~1kHz with 1us ticks => prescaler=72, arr=1000
#define MOTOR_PSC   72
#define MOTOR_ARR   1000

// flip if needed
#define LEFT_FORWARD_DIR_VALUE   0
#define RIGHT_FORWARD_DIR_VALUE  1

static robot_hat_t g_hat;
static pwm_hat_t   g_pwm = { .fd = -1 };
static servo_hat_t g_servo;

// trims
// The front wheels sit about 10 degrees right at servo angle 0 (positive is right)
#define STEER_DEFAULT_TRIM (-10.0f)
static float g_steer_trim = STEER_DEFAULT_TRIM;
// This car's pan horn sits a quarter turn off: a servo angle of -90 faces forward.
// Only the left half of the pan range is usable until the horn is refitted.
#define CAM_PAN_DEFAULT_TRIM (-90.0f)
static float g_cam_pan_trim = CAM_PAN_DEFAULT_TRIM;
// The camera sits about 20 degrees low at servo angle 0 (positive is down)
#define CAM_TILT_DEFAULT_TRIM (-20.0f)
static float g_cam_tilt_trim = CAM_TILT_DEFAULT_TRIM;

// libgpiod v2
static struct gpiod_chip *g_chip = NULL;
static struct gpiod_line_request *g_req = NULL;

static float clampf(float x, float lo, float hi) {
    // NaN compares false against everything, so it would slip past the limits
    if (!isfinite(x)) return 0.0f;
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static int pulse_from_percent(float pct, int arr) {
    pct = clampf(pct, 0.0f, 100.0f);
    return (int)(pct * (arr / 100.0f) + 0.5f);
}

static int gpio_init(void) {
    g_chip = gpiod_chip_open("/dev/gpiochip0");
    if (!g_chip) { perror("gpiod_chip_open"); return -1; }

    unsigned int offsets[2] = { LEFT_DIR_BCM, RIGHT_DIR_BCM };

    struct gpiod_line_settings *settings = gpiod_line_settings_new();
    struct gpiod_line_config   *lcfg     = gpiod_line_config_new();
    struct gpiod_request_config *rcfg    = gpiod_request_config_new();

    if (!settings || !lcfg || !rcfg) {
        fprintf(stderr, "gpiod: allocation failed\n");
        return -1;
    }

    // 🔴 THIS WAS MISSING
    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_settings_set_output_value(settings, 0);   // default LOW
    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_PUSH_PULL);

    gpiod_line_config_add_line_settings(lcfg, offsets, 2, settings);
    gpiod_request_config_set_consumer(rcfg, "picarx-dir");

    g_req = gpiod_chip_request_lines(g_chip, rcfg, lcfg);

    gpiod_line_settings_free(settings);
    gpiod_line_config_free(lcfg);
    gpiod_request_config_free(rcfg);

    if (!g_req) {
        perror("gpiod_chip_request_lines");
        return -1;
    }

    return 0;
}


static void gpio_close(void) {
    if (g_req) { gpiod_line_request_release(g_req); g_req = NULL; }
    if (g_chip) { gpiod_chip_close(g_chip); g_chip = NULL; }
}

static int set_direction(int left_value, int right_value) {
    int rc_left  = gpiod_line_request_set_value(g_req, LEFT_DIR_BCM, left_value);
    int rc_right = gpiod_line_request_set_value(g_req, RIGHT_DIR_BCM, right_value);

    if (rc_left < 0 || rc_right < 0) {
        fprintf(stderr, "set motor direction failed: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

// Try both motors even if the first write fails.
static int set_motor_pulses(int pulse) {
    int rc_left  = pwm_hat_set_pulse(&g_pwm, LEFT_PWM_CH,  pulse);
    int rc_right = pwm_hat_set_pulse(&g_pwm, RIGHT_PWM_CH, pulse);
    return (rc_left == 0 && rc_right == 0) ? 0 : -1;
}

static int configure_timers(void) {
    int rc = 0;

    rc |= pwm_hat_set_prescaler(&g_pwm, SERVO_TIMER_INDEX, SERVO_PSC);
    rc |= pwm_hat_set_period(&g_pwm,    SERVO_TIMER_INDEX, SERVO_ARR);
    rc |= pwm_hat_set_prescaler(&g_pwm, MOTOR_TIMER_INDEX, MOTOR_PSC);
    rc |= pwm_hat_set_period(&g_pwm,    MOTOR_TIMER_INDEX, MOTOR_ARR);

    return rc ? -1 : 0;
}

// Pulse the reset line low, the same sequence SunFounder's reset_mcu() uses.
static int reset_mcu(void) {
    if (!g_chip) return -1;

    unsigned int offset = MCU_RESET_BCM;
    struct gpiod_line_request *req = NULL;
    struct gpiod_line_settings *settings = gpiod_line_settings_new();
    struct gpiod_line_config   *lcfg     = gpiod_line_config_new();
    struct gpiod_request_config *rcfg    = gpiod_request_config_new();

    if (settings && lcfg && rcfg) {
        gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
        gpiod_line_settings_set_output_value(settings, 0);   // start in reset
        gpiod_line_config_add_line_settings(lcfg, &offset, 1, settings);
        gpiod_request_config_set_consumer(rcfg, "picarx-reset");
        req = gpiod_chip_request_lines(g_chip, rcfg, lcfg);
    }

    gpiod_line_settings_free(settings);
    gpiod_line_config_free(lcfg);
    gpiod_request_config_free(rcfg);

    if (!req) {
        perror("MCU reset: gpiod_chip_request_lines");
        return -1;
    }

    usleep(10000);
    int rc = gpiod_line_request_set_value(req, MCU_RESET_BCM, 1);
    gpiod_line_request_release(req);
    usleep(200000);   // let the microcontroller boot
    return rc < 0 ? -1 : 0;
}


// -------- public API --------

int control_init(void) {
    if (gpio_init() != 0) return -1;

    if (robot_hat_open(&g_hat, I2C_BUS, HAT_ADDR) != 0) return -1;
    if (pwm_hat_open(&g_pwm, I2C_BUS, HAT_ADDR) != 0) return -1;
    if (servo_hat_open(&g_servo, I2C_BUS, HAT_ADDR) != 0) return -1;

    if (configure_timers() != 0 || control_stop() != 0) return -1;

    control_steer(0.0f);
    control_cam_pan(0.0f);
    control_cam_tilt(0.0f);

    return 0;
}

void control_close(void) {
    control_stop();
    pwm_hat_close(&g_pwm);
    servo_hat_close(&g_servo);
    robot_hat_close(&g_hat);
    gpio_close();
}

void control_set_steer_trim(float deg)     { g_steer_trim = deg; }
void control_set_cam_pan_trim(float deg)  { g_cam_pan_trim = deg; }
void control_set_cam_tilt_trim(float deg) { g_cam_tilt_trim = deg; }

// The latch is a file, so an emergency stop from one program also holds in others
static const char *estop_file(void) {
    const char *path = getenv("PICARX_ESTOP_FILE");
    return path ? path : "/tmp/picarx.estop";
}

int control_estop_active(void) { return access(estop_file(), F_OK) == 0; }

int control_estop_clear(void) {
    return (unlink(estop_file()) == 0 || errno == ENOENT) ? 0 : -1;
}

static int hat_reset(void) {
    // Only the reset pin is needed, so this also works when control_init() failed
    // because another program is driving and holds the motor pins.
    if (!g_chip) g_chip = gpiod_chip_open("/dev/gpiochip0");

    int rc = reset_mcu();

    // The reset loses the timer settings, so restore them before any later drive
    if (g_pwm.fd >= 0 && (configure_timers() != 0 || set_motor_pulses(0) != 0)) rc = -1;
    return rc;
}

int control_estop(void) {
    // Latch first, so another program cannot restart the motors after the reset
    int fd = open(estop_file(), O_CREAT | O_WRONLY, 0644);
    if (fd >= 0) close(fd);

    int rc = hat_reset();
    return (fd >= 0 && rc == 0) ? 0 : -1;
}

int control_stop(void) {
    if (g_pwm.fd < 0) return -1;
    if (set_motor_pulses(0) == 0) return 0;

    fprintf(stderr, "stop write failed, resetting the HAT\n");
    hat_reset();   // a write fault resets the HAT but does not latch
    return -1;
}

int control_drive(float speed_percent) {
    if (!g_req || g_pwm.fd < 0) return -1;

    float sp = clampf(speed_percent, -100.0f, 100.0f);
    if (sp != 0.0f && control_estop_active()) {
        fprintf(stderr, "emergency stop is active: run picarx_ctl clear\n");
        return -1;
    }
    int rc;

    if (sp >= 0) {
        rc = set_direction(LEFT_FORWARD_DIR_VALUE, RIGHT_FORWARD_DIR_VALUE);
    } else {
        rc = set_direction(1 - LEFT_FORWARD_DIR_VALUE, 1 - RIGHT_FORWARD_DIR_VALUE);
        sp = -sp;
    }

    if (rc != 0 || set_motor_pulses(pulse_from_percent(sp, MOTOR_ARR)) != 0) {
        control_stop();
        return -1;
    }
    return 0;
}

void control_steer(float angle_deg) {
    float a = clampf(angle_deg, -30.0f, 30.0f);
    servo_hat_set_angle(&g_servo, STEER_CH, a + g_steer_trim);
}

void control_cam_pan(float angle_deg) {
    float a = clampf(angle_deg, -90.0f, 90.0f);
    servo_hat_set_angle(&g_servo, CAM_PAN_CH, a + g_cam_pan_trim);
}

void control_cam_tilt(float angle_deg) {
    float a = clampf(angle_deg, -35.0f, 65.0f);
    servo_hat_set_angle(&g_servo, CAM_TILT_CH, a + g_cam_tilt_trim);
}
