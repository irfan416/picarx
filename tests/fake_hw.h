#pragma once

extern int fake_fds[64];
extern int fake_fd_count;
extern int fake_reset_pulses;   // times the HAT reset line was requested
extern int fake_dir_busy;       // another program holds the motor direction pins
