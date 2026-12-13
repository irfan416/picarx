#pragma once

/* Functions returning int give 0 on success and -1 on failure.
 * Non-finite inputs (NaN, infinity) are treated as 0. */

int  control_init(void);
void control_close(void);

int  control_stop(void);                     // falls back to control_estop()
int  control_estop(void);                    // resets the HAT and blocks driving
int  control_estop_active(void);             // 1 while driving is blocked
int  control_estop_clear(void);              // allow driving again
int  control_drive(float speed_percent);     // -100..100
void control_steer(float angle_deg);         // e.g. -30..30
void control_cam_pan(float angle_deg);       // -90..90
void control_cam_tilt(float angle_deg);      // -35..65

void control_set_steer_trim(float deg);
void control_set_cam_pan_trim(float deg);
void control_set_cam_tilt_trim(float deg);
