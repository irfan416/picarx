#include "servo_hat.h"
#include "pwm_hat.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define SERVO_TIMER_INDEX  0   // ✅ channels 0..3 use timer 0

#define SERVO_MIN_US  500
#define SERVO_MAX_US  2500

static float clampf(float x, float lo, float hi) {
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static int angle_to_us(float angle_deg) {
    angle_deg = clampf(angle_deg, -90.0f, 90.0f);
    float t = (angle_deg + 90.0f) / 180.0f;      // 0..1
    float us = SERVO_MIN_US + t * (SERVO_MAX_US - SERVO_MIN_US);
    return (int)lroundf(us);
}

int servo_hat_open(servo_hat_t *s, const char *i2c_bus, uint8_t addr) {
    (void)i2c_bus;
    if (!s) return -1;
    memset(s, 0, sizeof(*s));
    s->addr = addr;
    s->servo_timer = SERVO_TIMER_INDEX;
    return 0; // ✅ timer is configured in control_init(), not here
}

void servo_hat_close(servo_hat_t *s) {
    (void)s;
}

int servo_hat_set_angle(servo_hat_t *s, int channel, float angle_deg) {
    if (!s) return -1;

    int us = angle_to_us(angle_deg);

    pwm_hat_t pwm;
    if (pwm_hat_open(&pwm, "/dev/i2c-1", s->addr) != 0) return -1;

    // ✅ because timer0 ARR will be 20000, pulse counts == microseconds
    int rc = pwm_hat_set_pulse(&pwm, channel, us);

    pwm_hat_close(&pwm);
    return rc;
}
