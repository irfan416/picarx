#pragma once

/* Signal handling for the command-line programs, so that Ctrl+C or a dropped
 * SSH session still ends with the motors stopped. */

void safety_install_handlers(void);
int  safety_interrupted(void);
void safety_hold(int seconds);   // returns early when interrupted
