#include <signal.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <gpiod.h>

#include "robot_hat.h"
#include "pwm_hat.h"
#include "servo_hat.h"

#define I2C_BUS  "/dev/i2c-1"
#define HAT_ADDR 0x14

static robot_hat_t g_hat;
static pwm_hat_t   g_pwm;
static servo_hat_t g_servo;

/* From robot_hat/robot_hat/pin.py dict:
   D4 -> BCM23
   D5 -> BCM24
*/
#define LEFT_DIR_BCM   23
#define RIGHT_DIR_BCM  24

/* PWM channels for motor speed (you confirmed these earlier) */
#define LEFT_PWM_CH    13
#define RIGHT_PWM_CH   12

/* Servo channels */
#define STEER_CH     0   // P1
#define CAM_TILT_CH  1   // P2
#define CAM_PAN_CH   2   // P3

/* PWM timer settings */
#define PWM_TIMER_INDEX  0
#define PWM_PRESCALER    10
#define PWM_PERIOD       4095

/* If a wheel spins the wrong way, flip ONE of these */
#define LEFT_FORWARD_DIR_VALUE   0
#define RIGHT_FORWARD_DIR_VALUE  1

/* libgpiod v2 request */
static struct gpiod_chip *g_chip = NULL;
static struct gpiod_line_request *g_req = NULL;

/* ---- calibration trims (start here; later load from file) ---- */
static float g_steer_trim_deg    = 0.0f;
static float g_cam_pan_trim_deg  = 0.0f;
static float g_cam_tilt_trim_deg = 0.0f;

/* ----------------- helpers ----------------- */
static float clampf(float x, float lo, float hi) {
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static int pulse_from_percent(float pct) {
    pct = clampf(pct, 0.0f, 100.0f);
    return (int)(pct * (PWM_PERIOD / 100.0f) + 0.5f);
}

static void stop_motors(void) {
    pwm_hat_set_pulse(&g_pwm, LEFT_PWM_CH, 0);
    pwm_hat_set_pulse(&g_pwm, RIGHT_PWM_CH, 0);
}

static void gpio_close(void) {
    if (g_req) {
        gpiod_line_request_release(g_req);
        g_req = NULL;
    }
    if (g_chip) {
        gpiod_chip_close(g_chip);
        g_chip = NULL;
    }
}

/* Request BOTH direction pins as outputs using libgpiod v2 */
static int gpio_init(void) {
    g_chip = gpiod_chip_open("/dev/gpiochip0");
    if (!g_chip) {
        perror("gpiod_chip_open(/dev/gpiochip0)");
        return -1;
    }

    unsigned int offsets[2] = { LEFT_DIR_BCM, RIGHT_DIR_BCM };

    struct gpiod_line_settings *settings = gpiod_line_settings_new();
    struct gpiod_line_config   *lcfg     = gpiod_line_config_new();
    struct gpiod_request_config *rcfg    = gpiod_request_config_new();

    if (!settings || !lcfg || !rcfg) {
        fprintf(stderr, "gpiod: allocation failed\n");
        gpiod_line_settings_free(settings);
        gpiod_line_config_free(lcfg);
        gpiod_request_config_free(rcfg);
        gpio_close();
        return -1;
    }

    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_config_add_line_settings(lcfg, offsets, 2, settings);
    gpiod_request_config_set_consumer(rcfg, "picarx-dir");

    g_req = gpiod_chip_request_lines(g_chip, rcfg, lcfg);

    gpiod_line_settings_free(settings);
    gpiod_line_config_free(lcfg);
    gpiod_request_config_free(rcfg);

    if (!g_req) {
        perror("gpiod_chip_request_lines");
        gpio_close();
        return -1;
    }

    return 0;
}

static void set_dir_forward(void) {
    gpiod_line_request_set_value(g_req, LEFT_DIR_BCM,  LEFT_FORWARD_DIR_VALUE);
    gpiod_line_request_set_value(g_req, RIGHT_DIR_BCM, RIGHT_FORWARD_DIR_VALUE);
}

static void set_dir_backward(void) {
    gpiod_line_request_set_value(g_req, LEFT_DIR_BCM,  !LEFT_FORWARD_DIR_VALUE);
    gpiod_line_request_set_value(g_req, RIGHT_DIR_BCM, !RIGHT_FORWARD_DIR_VALUE);
}

/* ---- “API” functions you’ll reuse later (web app calls these) ---- */
void steer(float angle_deg) {
    angle_deg = clampf(angle_deg, -30.0f, 30.0f);
    servo_hat_set_angle(&g_servo, STEER_CH, angle_deg + g_steer_trim_deg);
}

void camera_pan(float angle_deg) {
    angle_deg = clampf(angle_deg, -90.0f, 90.0f);
    servo_hat_set_angle(&g_servo, CAM_PAN_CH, angle_deg + g_cam_pan_trim_deg);
}

void camera_tilt(float angle_deg) {
    angle_deg = clampf(angle_deg, -35.0f, 65.0f);
    servo_hat_set_angle(&g_servo, CAM_TILT_CH, angle_deg + g_cam_tilt_trim_deg);
}

void drive(float speed_percent) {
    // speed_percent: -100..100
    float sp = clampf(speed_percent, -100.0f, 100.0f);

    if (sp >= 0) set_dir_forward();
    else {
        set_dir_backward();
        sp = -sp;
    }

    int pulse = pulse_from_percent(sp);
    pwm_hat_set_pulse(&g_pwm, LEFT_PWM_CH, pulse);
    pwm_hat_set_pulse(&g_pwm, RIGHT_PWM_CH, pulse);
}

/* ----------------- signal handler ----------------- */
static void on_signal(int sig) {
    (void)sig;
    fprintf(stderr, "\nCaught signal, stopping robot...\n");

    stop_motors();
    robot_hat_estop(&g_hat);

    pwm_hat_close(&g_pwm);
    servo_hat_close(&g_servo);
    robot_hat_close(&g_hat);
    gpio_close();
    exit(0);
}

/* ----------------- main ----------------- */
int main(void) {
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    if (gpio_init() != 0) return 1;

    if (robot_hat_open(&g_hat, I2C_BUS, HAT_ADDR) != 0) return 1;
    if (pwm_hat_open(&g_pwm, I2C_BUS, HAT_ADDR) != 0) return 1;
    if (servo_hat_open(&g_servo, I2C_BUS, HAT_ADDR) != 0) return 1;

    pwm_hat_set_prescaler(&g_pwm, PWM_TIMER_INDEX, PWM_PRESCALER);
    pwm_hat_set_period(&g_pwm, PWM_TIMER_INDEX, PWM_PERIOD);

    stop_motors();
    steer(0.0f);
    camera_pan(0.0f);
    camera_tilt(0.0f);

    printf("Forward test: 15%% duty, 2 seconds\n");
    drive(+15.0f);
    sleep(2);
    drive(0.0f);
    sleep(1);

    printf("Backward test: 15%% duty, 2 seconds\n");
    drive(-15.0f);
    sleep(2);
    drive(0.0f);

    printf("Done. Ctrl+C to exit.\n");
    while (1) pause();

    return 0;
}
