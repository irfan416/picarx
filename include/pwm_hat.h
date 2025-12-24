#pragma once
#include <stdint.h>


typedef struct {
    int fd;         // /dev/i2c-1 file descriptor
    uint8_t addr;   // e.g., 0x14
} pwm_hat_t;

int  pwm_hat_open(pwm_hat_t *p, const char *bus_path, uint8_t addr);
void pwm_hat_close(pwm_hat_t *p);

/* Write a 16-bit value to a register using Robot HAT's byte order */
int pwm_hat_write16(pwm_hat_t *p, uint8_t reg, uint16_t value);

/* Convenience helpers */
int pwm_hat_set_pulse(pwm_hat_t *p, uint8_t channel, uint16_t pulse);
int pwm_hat_set_prescaler(pwm_hat_t *p, uint8_t timer_index, uint16_t prescaler_minus_1);
int pwm_hat_set_period(pwm_hat_t *p, uint8_t timer_index, uint16_t arr);
