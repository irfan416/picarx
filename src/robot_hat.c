#include "robot_hat.h"
#include "i2c.h"
#include <stdio.h>

int robot_hat_open(robot_hat_t *hat, const char *bus_path, uint8_t addr) {
    hat->fd = i2c_open_bus(bus_path);
    hat->addr = addr;
    if (hat->fd < 0) return -1;
    if (i2c_set_addr(hat->fd, addr) != 0) {
        i2c_close_bus(hat->fd);
        hat->fd = -1;
        return -1;
    }
    return 0;
}

void robot_hat_close(robot_hat_t *hat) {
    if (hat && hat->fd >= 0) {
        i2c_close_bus(hat->fd);
        hat->fd = -1;
    }
}

/*
 * IMPORTANT:
 * We don't yet know SunFounder's exact command bytes for "stop".
 * So for now, estop is a placeholder that we’ll implement once we confirm the protocol.
 */
int robot_hat_estop(robot_hat_t *hat) {
    (void)hat;
    printf("E-STOP placeholder (protocol not wired yet)\n");
    return 0;
}
