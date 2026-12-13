CC=gcc
CFLAGS=-Wall -Wextra -O2 -Iinclude -fPIC
LDFLAGS=-lm -lgpiod

SRC_COMMON=src/i2c.c src/robot_hat.c src/pwm_hat.c src/servo_hat.c src/control.c
OUT=picarx
CTL=picarx_ctl
SO=libpicarx.so

# Tests replace I2C and GPIO with fakes, so they never touch the hardware
SRC_FAKE=$(filter-out src/i2c.c,$(SRC_COMMON)) tests/fake_hw.c

all: $(OUT) $(CTL) $(SO)

$(OUT): src/main.c src/safety.c $(SRC_COMMON)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(CTL): src/picarx_ctl.c src/safety.c $(SRC_COMMON)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(SO): $(SRC_COMMON) src/sensors.c
	$(CC) $(CFLAGS) -shared -o $@ $^ $(LDFLAGS)

build/picarx_ctl_fake: src/picarx_ctl.c src/safety.c $(SRC_FAKE)
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $^ -lm

build/test_control: tests/test_control.c $(SRC_FAKE)
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $^ -lm

build/test_sensors: tests/test_sensors.c src/sensors.c
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $^ -lm

test: build/test_control build/picarx_ctl_fake build/test_sensors
	./build/test_control
	./build/test_sensors

clean:
	rm -f $(OUT) $(CTL) $(SO)
	rm -rf build

.PHONY: all test clean
