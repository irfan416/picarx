#pragma once
#include <stdint.h>

int i2c_open_bus(const char *bus_path);          // returns fd or -1
int i2c_set_addr(int fd, uint8_t addr);          // 0 on success, -1 on error
int i2c_write_bytes(int fd, const uint8_t *buf, int len); // bytes written or -1
int i2c_read_bytes(int fd, uint8_t *buf, int len);        // bytes read or -1
void i2c_close_bus(int fd);
