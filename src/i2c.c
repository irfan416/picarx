#include "i2c.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <linux/i2c-dev.h>

int i2c_open_bus(const char *bus_path) {
    int fd = open(bus_path, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "i2c_open_bus: open(%s) failed: %s\n",
                bus_path, strerror(errno));
    }
    return fd;
}

int i2c_set_addr(int fd, uint8_t addr) {
    if (ioctl(fd, I2C_SLAVE, addr) < 0) {
        fprintf(stderr, "i2c_set_addr: ioctl(I2C_SLAVE, 0x%02X) failed: %s\n",
                addr, strerror(errno));
        return -1;
    }
    return 0;
}

int i2c_write_bytes(int fd, const uint8_t *buf, int len) {
    int n = (int)write(fd, buf, (size_t)len);
    if (n < 0) {
        fprintf(stderr, "i2c_write_bytes: write failed: %s\n", strerror(errno));
    }
    return n;
}

int i2c_read_bytes(int fd, uint8_t *buf, int len) {
    int n = (int)read(fd, buf, (size_t)len);
    if (n < 0) {
        fprintf(stderr, "i2c_read_bytes: read failed: %s\n", strerror(errno));
    }
    return n;
}

void i2c_close_bus(int fd) {
    if (fd >= 0) close(fd);
}
