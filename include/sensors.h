#pragma once

/* Both return a negative value when there is no valid reading. */

double sensor_distance_cm(void);   // ultrasonic, 2..400 cm
double sensor_battery_v(void);     // Robot HAT battery voltage
