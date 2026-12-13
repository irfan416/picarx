# Problem records

Status values: **Open**, **Fixed** (say what is still unverified), **Verified**.
Copy [TEMPLATE.md](TEMPLATE.md), take the next number and add a row here.

| ID | Problem | Area | Status |
|---|---|---|---|
| [0001](0001-ssh-timeouts.md) | SSH connection timeouts | Network | Verified |
| [0002](0002-pi-github-access.md) | Pi had no GitHub access of its own | Delivery | Verified |
| [0003](0003-http-drive-never-stops.md) | HTTP drive command never stopped | Safety | Fixed, not verified on the car |
| [0004](0004-interrupt-leaves-motors-running.md) | Interrupting the command line left motors running | Safety | Verified |
| [0005](0005-nan-bypasses-limits.md) | Invalid numbers passed the speed limits | Safety | Verified in tests |
| [0006](0006-no-emergency-stop.md) | No working emergency stop | Safety | Verified |
| [0007](0007-no-api-authentication.md) | Anyone on the network could drive the car | Security | Verified in tests |
| [0008](0008-motor-channels-swapped.md) | Left and right motor channels swapped | Hardware | Fixed, not verified on the car |
| [0009](0009-web-connection-bugs.md) | Web page lockout and old address | Web | Verified for connecting and driving |
| [0010](0010-under-voltage.md) | Under-voltage and battery reading 0 V | Power | Verified |
| [0011](0011-servos-off-centre.md) | Servos do not point straight at zero | Hardware, calibration | Verified (pan left only) |
| [0012](0012-steering-pan-channels.md) | Steering and camera pan channels may be swapped | Hardware | Verified |
| [0013](0013-servo-prescaler-off-by-one.md) | Timer prescaler off by one | Hardware | Open |
| [0014](0014-server-crash-motors-keep-running.md) | Motors can keep running if the server dies | Safety | Open |
| [0015](0015-repository-hygiene.md) | Compiled programs and ignore typos in the repository | Repository | Verified |
| [0016](0016-pi-unreachable.md) | Pi unreachable while its light is green | Network | Verified for a clean reboot |
| [0017](0017-estop-fails-while-driving.md) | Emergency stop failed while another program was driving | Safety | Verified |
| [0018](0018-estop-not-latched-under-server.md) | Emergency stop does not hold while the web server keeps driving | Safety | Fixed, not verified on the car |
| [0019](0019-server-log-flood.md) | Server logs every joystick message | Observability | Fixed, not verified on the car |
| [0020](0020-ultrasound-intermittent-no-echo.md) | Ultrasound sometimes returns no echo | Hardware | Open |
| [0021](0021-history-cannot-load.md) | History tab cannot load | Web | Open |
| [0022](0022-personal-details-in-history.md) | Personal details before going public | Repository | Fixed |
