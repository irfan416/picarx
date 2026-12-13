/* Sensor math with fake GPIO and I2C. Nothing reaches real hardware. */
#include <gpiod.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "i2c.h"
#include "sensors.h"

static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static uint64_t echo_ns;     // length of the fake echo pulse, 0 = no echo
static int pending;          // edges waiting to be read
static int edge_index;

int i2c_open_bus(const char *p) { (void)p; return 3; }
int i2c_set_addr(int fd, uint8_t a) { (void)fd; (void)a; return 0; }
int i2c_write_bytes(int fd, const uint8_t *b, int n) { (void)fd; (void)b; return n; }
int i2c_read_bytes(int fd, uint8_t *b, int n) { (void)fd; b[0] = 0x0C; b[1] = 0xE4; return n; }  // 3300
void i2c_close_bus(int fd) { (void)fd; }

static char dummy;
struct gpiod_chip *gpiod_chip_open(const char *p) { (void)p; return (void *)&dummy; }
void gpiod_chip_close(struct gpiod_chip *c) { (void)c; }
struct gpiod_line_settings *gpiod_line_settings_new(void) { return (void *)&dummy; }
void gpiod_line_settings_free(struct gpiod_line_settings *s) { (void)s; }
int gpiod_line_settings_set_direction(struct gpiod_line_settings *s, enum gpiod_line_direction d) { (void)s; (void)d; return 0; }
int gpiod_line_settings_set_bias(struct gpiod_line_settings *s, enum gpiod_line_bias b) { (void)s; (void)b; return 0; }
int gpiod_line_settings_set_edge_detection(struct gpiod_line_settings *s, enum gpiod_line_edge e) { (void)s; (void)e; return 0; }
struct gpiod_line_config *gpiod_line_config_new(void) { return (void *)&dummy; }
void gpiod_line_config_free(struct gpiod_line_config *c) { (void)c; }
int gpiod_line_config_add_line_settings(struct gpiod_line_config *c, const unsigned int *o, size_t n, struct gpiod_line_settings *s) { (void)c; (void)o; (void)n; (void)s; return 0; }
struct gpiod_line_request *gpiod_chip_request_lines(struct gpiod_chip *c, struct gpiod_request_config *r, struct gpiod_line_config *l) { (void)c; (void)r; (void)l; return (void *)&dummy; }
int gpiod_line_request_set_value(struct gpiod_line_request *r, unsigned int o, enum gpiod_line_value v) {
    (void)r; (void)o;
    if (v == GPIOD_LINE_VALUE_INACTIVE && echo_ns) { pending = 2; edge_index = 0; }
    return 0;
}
struct gpiod_edge_event_buffer *gpiod_edge_event_buffer_new(size_t n) { (void)n; return (void *)&dummy; }
int gpiod_line_request_wait_edge_events(struct gpiod_line_request *r, int64_t t) { (void)r; (void)t; return pending > 0; }
int gpiod_line_request_read_edge_events(struct gpiod_line_request *r, struct gpiod_edge_event_buffer *b, size_t max) {
    (void)r; (void)b; (void)max;
    int n = pending; pending = 0; return n;
}
struct gpiod_edge_event *gpiod_edge_event_buffer_get_event(struct gpiod_edge_event_buffer *b, unsigned long i) { (void)b; edge_index = (int)i; return (void *)&dummy; }
enum gpiod_edge_event_type gpiod_edge_event_get_event_type(struct gpiod_edge_event *e) { (void)e; return edge_index ? GPIOD_EDGE_EVENT_FALLING_EDGE : GPIOD_EDGE_EVENT_RISING_EDGE; }
uint64_t gpiod_edge_event_get_timestamp_ns(struct gpiod_edge_event *e) { (void)e; return 1000 + (edge_index ? echo_ns : 0); }

int main(void) {
    echo_ns = 2913000;                            // 50 cm there and back
    CHECK(fabs(sensor_distance_cm() - 50) < 0.1);
    echo_ns = 0;                                  // nothing answers
    CHECK(sensor_distance_cm() < 0);
    echo_ns = 30000000;                           // beyond the sensor's range
    CHECK(sensor_distance_cm() < 0);
    CHECK(fabs(sensor_battery_v() - 7.98) < 0.01);
    CHECK(sensor_adc(0) == 3300);
    CHECK(sensor_adc(8) < 0);

    printf(failures ? "%d sensor check(s) failed\n" : "all sensor checks passed\n", failures);
    return failures ? 1 : 0;
}
