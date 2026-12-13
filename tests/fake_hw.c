/* Stand-ins for I2C and libgpiod. Every PWM write is appended to the file
 * named by PICARX_FAKE_LOG, and nothing reaches real hardware. */
#include <fcntl.h>
#include <gpiod.h>
#include <stdlib.h>
#include <unistd.h>

#include "i2c.h"
#include "fake_hw.h"

int fake_fds[64];
int fake_fd_count = 0;
int fake_reset_pulses = 0;
int fake_dir_busy = 0;

int i2c_open_bus(const char *bus_path) {
    (void)bus_path;
    const char *log = getenv("PICARX_FAKE_LOG");
    int fd = open(log ? log : "/dev/null", O_WRONLY | O_APPEND | O_CREAT, 0600);
    if (fd >= 0 && fake_fd_count < 64) fake_fds[fake_fd_count++] = fd;
    return fd;
}
int i2c_set_addr(int fd, uint8_t addr) { (void)fd; (void)addr; return 0; }
int i2c_write_bytes(int fd, const uint8_t *buf, int len) { return (int)write(fd, buf, len); }
int i2c_read_bytes(int fd, uint8_t *buf, int len) { return (int)read(fd, buf, len); }
void i2c_close_bus(int fd) { if (fd >= 0) close(fd); }

/* The pointers are opaque to the code under test, so any non-NULL value works */
static char dummy;
static unsigned int pending_offset;

struct gpiod_chip *gpiod_chip_open(const char *path) { (void)path; return (void *)&dummy; }
void gpiod_chip_close(struct gpiod_chip *c) { (void)c; }
struct gpiod_line_settings *gpiod_line_settings_new(void) { return (void *)&dummy; }
void gpiod_line_settings_free(struct gpiod_line_settings *s) { (void)s; }
int gpiod_line_settings_set_direction(struct gpiod_line_settings *s, enum gpiod_line_direction d) { (void)s; (void)d; return 0; }
int gpiod_line_settings_set_output_value(struct gpiod_line_settings *s, enum gpiod_line_value v) { (void)s; (void)v; return 0; }
int gpiod_line_settings_set_drive(struct gpiod_line_settings *s, enum gpiod_line_drive d) { (void)s; (void)d; return 0; }
struct gpiod_line_config *gpiod_line_config_new(void) { return (void *)&dummy; }
void gpiod_line_config_free(struct gpiod_line_config *c) { (void)c; }
int gpiod_line_config_add_line_settings(struct gpiod_line_config *c, const unsigned int *offsets,
                                        size_t n, struct gpiod_line_settings *s) {
    (void)c; (void)n; (void)s;
    pending_offset = offsets[0];
    return 0;
}
struct gpiod_request_config *gpiod_request_config_new(void) { return (void *)&dummy; }
void gpiod_request_config_free(struct gpiod_request_config *c) { (void)c; }
void gpiod_request_config_set_consumer(struct gpiod_request_config *c, const char *name) { (void)c; (void)name; }
struct gpiod_line_request *gpiod_chip_request_lines(struct gpiod_chip *chip,
                                                    struct gpiod_request_config *r,
                                                    struct gpiod_line_config *l) {
    (void)chip; (void)r; (void)l;
    if (fake_dir_busy && pending_offset != 5) return NULL;   /* motor pins in use */
    if (pending_offset == 5) fake_reset_pulses++;
    return (void *)&dummy;
}
int gpiod_line_request_set_value(struct gpiod_line_request *r, unsigned int offset, enum gpiod_line_value v) {
    (void)r; (void)offset; (void)v;
    return 0;
}
void gpiod_line_request_release(struct gpiod_line_request *r) { (void)r; }
