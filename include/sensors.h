#pragma once

/* Both return a negative value when there is no valid reading. */

double sensor_distance_cm(void);   // ultrasonic, 2..400 cm
double sensor_battery_v(void);     // Robot HAT battery voltage
double sensor_adc(int channel);    // raw 0..4095; A0..A2 are the line sensors
