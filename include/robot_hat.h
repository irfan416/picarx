#pragma once
#include <stdint.h>

typedef struct {
    int fd;
    uint8_t addr;
} robot_hat_t;

int robot_hat_open(robot_hat_t *hat, const char *bus_path, uint8_t addr);
void robot_hat_close(robot_hat_t *hat);

/* Safety: stop everything (motors off, neutral) */
int robot_hat_estop(robot_hat_t *hat);
