#pragma once
#include <stdint.h>

typedef struct {
    int fd;
    uint8_t addr;
    int servo_timer;   // <-- which PWM timer index the servos use
} servo_hat_t;

int  servo_hat_open(servo_hat_t *s, const char *i2c_bus, uint8_t addr);
void servo_hat_close(servo_hat_t *s);

/* angle_deg in degrees (your mapping inside servo_hat.c decides pulse widths) */
int  servo_hat_set_angle(servo_hat_t *s, int channel, float angle_deg);
