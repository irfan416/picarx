#pragma once

int  control_init(void);
void control_close(void);

void control_stop(void);
void control_drive(float speed_percent);     // -100..100
void control_steer(float angle_deg);         // e.g. -30..30
void control_cam_pan(float angle_deg);       // -90..90
void control_cam_tilt(float angle_deg);      // -35..65

void control_set_steer_trim(float deg);
void control_set_cam_pan_trim(float deg);
void control_set_cam_tilt_trim(float deg);
