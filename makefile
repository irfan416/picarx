CC=gcc
CFLAGS=-Wall -Wextra -O2 -Iinclude -fPIC
LDFLAGS=-lm -lgpiod

SRC_COMMON=src/i2c.c src/robot_hat.c src/pwm_hat.c src/servo_hat.c src/control.c
OUT=picarx
CTL=picarx_ctl
SO=libpicarx.so

all: $(OUT) $(CTL) $(SO)

$(OUT): src/main.c $(SRC_COMMON)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(CTL): src/picarx_ctl.c $(SRC_COMMON)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(SO): $(SRC_COMMON)
	$(CC) $(CFLAGS) -shared -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(OUT) $(CTL) $(SO)
