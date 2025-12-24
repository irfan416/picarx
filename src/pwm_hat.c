#include "pwm_hat.h"
#include "i2c.h"

#include <stdint.h>
#include <unistd.h>
#include <stdio.h>

// Registers from robot_hat/pwm.py
#define REG_CHN  0x20
#define REG_PSC  0x40
#define REG_ARR  0x44
#define REG_PSC2 0x50
#define REG_ARR2 0x54

int pwm_hat_open(pwm_hat_t *p, const char *bus_path, uint8_t addr)
{
    if (!p || !bus_path) return -1;

    p->fd = i2c_open_bus(bus_path);
    p->addr = addr;

    if (p->fd < 0) return -1;
    if (i2c_set_addr(p->fd, addr) != 0) {
        i2c_close_bus(p->fd);
        p->fd = -1;
        return -1;
    }
    return 0;
}

void pwm_hat_close(pwm_hat_t *p)
{
    if (p && p->fd >= 0) {
        i2c_close_bus(p->fd);
        p->fd = -1;
    }
}

/*
Robot HAT protocol (from your pasted Python):
pwm.py _i2c_write(reg, value):
  value_h = value >> 8
  value_l = value & 0xff
  self.write([reg, value_h, value_l])

i2c.py for len==3:
  data = (data_all[2] << 8) + data_all[1]
  write_word_data(reg, data)

So word = (value_l<<8) + value_h.
To avoid kernel/SMBus endianness ambiguity, we directly send the same 3 bytes:
  [reg, value_h, value_l]
*/
int pwm_hat_write16(pwm_hat_t *p, uint8_t reg, uint16_t value)
{
    if (!p || p->fd < 0) return -1;

    uint8_t value_h = (uint8_t)(value >> 8);
    uint8_t value_l = (uint8_t)(value & 0xFF);

    uint8_t buf[3] = { reg, value_h, value_l };

    ssize_t n = write(p->fd, buf, sizeof(buf));
    if (n != (ssize_t)sizeof(buf)) {
        perror("pwm_hat_write16 write()");
        return -1;
    }
    return 0;
}

int pwm_hat_set_pulse(pwm_hat_t *p, uint8_t channel, uint16_t pulse)
{
    if (channel > 19) return -1;
    return pwm_hat_write16(p, (uint8_t)(REG_CHN + channel), pulse);
}

static uint8_t presc_reg(uint8_t timer_index)
{
    return (timer_index < 4) ? (uint8_t)(REG_PSC + timer_index)
                             : (uint8_t)(REG_PSC2 + (timer_index - 4));
}

static uint8_t arr_reg(uint8_t timer_index)
{
    return (timer_index < 4) ? (uint8_t)(REG_ARR + timer_index)
                             : (uint8_t)(REG_ARR2 + (timer_index - 4));
}

int pwm_hat_set_prescaler(pwm_hat_t *p, uint8_t timer_index, uint16_t prescaler_minus_1)
{
    if (timer_index > 6) return -1;
    return pwm_hat_write16(p, presc_reg(timer_index), prescaler_minus_1);
}

int pwm_hat_set_period(pwm_hat_t *p, uint8_t timer_index, uint16_t arr)
{
    if (timer_index > 6) return -1;
    return pwm_hat_write16(p, arr_reg(timer_index), arr);
}
