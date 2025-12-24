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

// Motor PWM channels
#define LEFT_PWM_CH    12
#define RIGHT_PWM_CH   13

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
static pwm_hat_t   g_pwm;
static servo_hat_t g_servo;

// trims
static float g_steer_trim = 0.0f;
static float g_cam_pan_trim = 0.0f;
static float g_cam_tilt_trim = 0.0f;

// libgpiod v2
static struct gpiod_chip *g_chip = NULL;
static struct gpiod_line_request *g_req = NULL;

static float clampf(float x, float lo, float hi) {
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

static void set_dir_forward(void) {
    int rc;

    rc = gpiod_line_request_set_value(g_req, LEFT_DIR_BCM, LEFT_FORWARD_DIR_VALUE);
    if (rc < 0) fprintf(stderr, "set LEFT_DIR failed: %s\n", strerror(errno));

    rc = gpiod_line_request_set_value(g_req, RIGHT_DIR_BCM, RIGHT_FORWARD_DIR_VALUE);
    if (rc < 0) fprintf(stderr, "set RIGHT_DIR failed: %s\n", strerror(errno));
}

static void set_dir_backward(void) {
    int rc;

    rc = gpiod_line_request_set_value(g_req, LEFT_DIR_BCM, 1 - LEFT_FORWARD_DIR_VALUE);
    if (rc < 0) fprintf(stderr, "set LEFT_DIR failed: %s\n", strerror(errno));

    rc = gpiod_line_request_set_value(g_req, RIGHT_DIR_BCM, 1 - RIGHT_FORWARD_DIR_VALUE);
    if (rc < 0) fprintf(stderr, "set RIGHT_DIR failed: %s\n", strerror(errno));
}


// -------- public API --------

int control_init(void) {
    int rc;

    rc = gpio_init();
    printf("gpio_init rc=%d\n", rc);
    if (rc != 0) return -1;

    rc = robot_hat_open(&g_hat, I2C_BUS, HAT_ADDR);
    printf("robot_hat_open rc=%d\n", rc);
    if (rc != 0) return -1;

    rc = pwm_hat_open(&g_pwm, I2C_BUS, HAT_ADDR);
    printf("pwm_hat_open rc=%d\n", rc);
    if (rc != 0) return -1;

    rc = servo_hat_open(&g_servo, I2C_BUS, HAT_ADDR);
    printf("servo_hat_open rc=%d\n", rc);
    if (rc != 0) return -1;

    printf("PWM setup:\n");
    printf("  Servo timer %d: psc=%d arr=%d (50Hz)\n", SERVO_TIMER_INDEX, SERVO_PSC, SERVO_ARR);
    printf("  Motor timer %d: psc=%d arr=%d (~1kHz)\n", MOTOR_TIMER_INDEX, MOTOR_PSC, MOTOR_ARR);

    // configure servo timer
    pwm_hat_set_prescaler(&g_pwm, SERVO_TIMER_INDEX, SERVO_PSC);
    pwm_hat_set_period(&g_pwm,    SERVO_TIMER_INDEX, SERVO_ARR);

    // configure motor timer
    pwm_hat_set_prescaler(&g_pwm, MOTOR_TIMER_INDEX, MOTOR_PSC);
    pwm_hat_set_period(&g_pwm,    MOTOR_TIMER_INDEX, MOTOR_ARR);

    control_stop();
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

void control_stop(void) {
    pwm_hat_set_pulse(&g_pwm, LEFT_PWM_CH, 0);
    pwm_hat_set_pulse(&g_pwm, RIGHT_PWM_CH, 0);
}

void control_drive(float speed_percent) {
    float sp = clampf(speed_percent, -100.0f, 100.0f);

    if (sp >= 0) set_dir_forward();
    else { set_dir_backward(); sp = -sp; }

    int pulse = pulse_from_percent(sp, MOTOR_ARR);
    pwm_hat_set_pulse(&g_pwm, LEFT_PWM_CH,  pulse);
    pwm_hat_set_pulse(&g_pwm, RIGHT_PWM_CH, pulse);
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
