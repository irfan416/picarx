/* Ultrasonic distance (trigger GPIO27 = D2, echo GPIO22 = D3) and battery
 * voltage (Robot HAT ADC channel A4, through a 1:3 divider). */
#include <gpiod.h>
#include <stdint.h>
#include <unistd.h>

#include "i2c.h"
#include "sensors.h"

#define TRIG_BCM 27
#define ECHO_BCM 22

#define ECHO_TIMEOUT_NS 80000000LL     // a missed echo stays high about 70 ms
#define SOUND_CM_PER_NS 34330e-9       // speed of sound at room temperature

#define I2C_BUS  "/dev/i2c-1"
#define HAT_ADDR 0x14

static struct gpiod_line_request *g_sonar = NULL;
static struct gpiod_edge_event_buffer *g_events = NULL;

static int sonar_open(void) {
    if (g_sonar) return 0;

    struct gpiod_chip *chip = gpiod_chip_open("/dev/gpiochip0");
    struct gpiod_line_settings *trig = gpiod_line_settings_new();
    struct gpiod_line_settings *echo = gpiod_line_settings_new();
    struct gpiod_line_config *cfg = gpiod_line_config_new();
    unsigned int trig_line = TRIG_BCM, echo_line = ECHO_BCM;

    if (chip && trig && echo && cfg) {
        gpiod_line_settings_set_direction(trig, GPIOD_LINE_DIRECTION_OUTPUT);
        gpiod_line_settings_set_direction(echo, GPIOD_LINE_DIRECTION_INPUT);
        gpiod_line_settings_set_bias(echo, GPIOD_LINE_BIAS_PULL_DOWN);
        gpiod_line_settings_set_edge_detection(echo, GPIOD_LINE_EDGE_BOTH);
        gpiod_line_config_add_line_settings(cfg, &trig_line, 1, trig);
        gpiod_line_config_add_line_settings(cfg, &echo_line, 1, echo);
        g_sonar = gpiod_chip_request_lines(chip, NULL, cfg);
    }
    if (g_sonar && !g_events) g_events = gpiod_edge_event_buffer_new(8);

    gpiod_line_settings_free(trig);
    gpiod_line_settings_free(echo);
    gpiod_line_config_free(cfg);
    if (chip) gpiod_chip_close(chip);   // the request stays valid
    return (g_sonar && g_events) ? 0 : -1;
}

double sensor_distance_cm(void) {
    if (sonar_open() != 0) return -1;

    // Throw away edges left over from an earlier ping
    while (gpiod_line_request_wait_edge_events(g_sonar, 0) > 0)
        if (gpiod_line_request_read_edge_events(g_sonar, g_events, 8) <= 0) break;

    gpiod_line_request_set_value(g_sonar, TRIG_BCM, GPIOD_LINE_VALUE_ACTIVE);
    usleep(10);
    gpiod_line_request_set_value(g_sonar, TRIG_BCM, GPIOD_LINE_VALUE_INACTIVE);

    uint64_t rise = 0;
    while (gpiod_line_request_wait_edge_events(g_sonar, ECHO_TIMEOUT_NS) > 0) {
        int n = gpiod_line_request_read_edge_events(g_sonar, g_events, 8);
        if (n <= 0) break;
        for (int i = 0; i < n; i++) {
            struct gpiod_edge_event *ev = gpiod_edge_event_buffer_get_event(g_events, i);
            if (gpiod_edge_event_get_event_type(ev) == GPIOD_EDGE_EVENT_RISING_EDGE) {
                rise = gpiod_edge_event_get_timestamp_ns(ev);
            } else if (rise) {
                double cm = (gpiod_edge_event_get_timestamp_ns(ev) - rise) * SOUND_CM_PER_NS / 2;
                return (cm >= 2 && cm <= 400) ? cm : -1;
            }
        }
    }
    return -1;
}

double sensor_adc(int channel) {
    if (channel < 0 || channel > 7) return -1;

    int fd = i2c_open_bus(I2C_BUS);
    if (fd < 0) return -1;

    const uint8_t select[3] = { (uint8_t)(0x10 | (7 - channel)), 0, 0 };
    uint8_t raw[2];
    double value = -1;

    if (i2c_set_addr(fd, HAT_ADDR) == 0 &&
        i2c_write_bytes(fd, select, 3) == 3 &&
        i2c_read_bytes(fd, raw, 2) == 2) {
        value = (raw[0] << 8) | raw[1];
    }
    i2c_close_bus(fd);
    return value;
}

double sensor_battery_v(void) {
    double raw = sensor_adc(4);
    return raw < 0 ? -1 : raw * 3.3 / 4095 * 3;
}
