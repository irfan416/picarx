# Roadmap

Goal: a PiCar-X that does one autonomous thing (stop before hitting an obstacle),
with observability that shows how reliably it does it.

## 1. Make it reliable
- [x] Sync Windows, GitHub and the Pi
- [x] Safety fixes, tested with fake hardware
- [x] Power: battery charged and reading 7 V or more, `throttled=0x0`
- [x] Servos calibrated on the car
- [x] Motor and safety tests on the car, wheels off the ground
- [x] Commit and push the code
- [x] Deploy to the Pi (built, fake-hardware tests passed)

## 2. Measure it
- [ ] Record battery voltage, under-voltage flags and CPU temperature
- [ ] Record motor commands, watchdog stops and command delay
- [ ] Keep recording small: one structured log file, limited in size

Done when: a power drop or an automatic stop can be explained from the data.

## 3. See it

Design: [OBSERVABILITY.md](OBSERVABILITY.md)
- [ ] Collect the data off the Pi
- [ ] Graph it (Prometheus and Grafana are one option)
- [ ] Alert on low battery and under-voltage

Done when: one dashboard answers "is the car healthy?"

## 4. Set a target
- [ ] Example: after losing Wi-Fi, the car stops within 1 second, every time
- [ ] Write a repeatable test for it and record the results

## 5. Add the behavior
- [ ] Ultrasonic sensor driver, with fake-hardware tests
- [ ] Stop before an obstacle
- [ ] Tune it using the recorded data

## 6. See what the car sees
- [x] Live camera view on the web page (built, not yet run live)
- [x] Show the distance ahead next to the video (built, not yet run live)

## 7. Recognise things
- [ ] Run a ready-made object detection model on the Pi and draw boxes on the video
- [ ] Measure frames per second, temperature and power while it runs

## 8. Train our own network
- [ ] Save labelled pictures from the car
- [ ] Train on a PC or in the cloud, run the result on the Pi
- [ ] Compare it with the ready-made model on pictures it has not seen

## Order
1. Distance sensor and automatic stop (step 5), since it protects everything after it
2. Camera view (6)
3. Dashboard (2 and 3)
4. Detection (7), then training (8)

Limits: the distance sensor is assumed to be fixed, facing forward. It cannot see
to the sides or sweep like a radar, and can miss soft or angled surfaces.

## Later
CI on GitHub, encrypted connection, service that stops the motors if the server
dies, line following, camera.
