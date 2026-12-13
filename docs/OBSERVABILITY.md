# Observability (design, not built yet)

## Data flow
```
Pi                                      Windows PC
server  /metrics  (app values)  <----  Prometheus (collects every 5 s) -> Grafana
node_exporter     (system values) <--/
```

## Metrics
| Group | Metric | Source | Answers |
|---|---|---|---|
| Power | Battery volts | HAT ADC channel 4 | Is the battery running low? |
| Power | Pi input volts, throttle flags | `vcgencmd` | Did the supply dip? |
| System | CPU temperature and load, memory, disk, uptime | `node_exporter` | Is the Pi healthy? |
| Network | Wi-Fi signal, packet errors | `node_exporter` | Why did control drop? |
| Control | Speed and angle commanded | server | What was the car told to do? |
| Control | Time to apply a command | server | Is control slow? |
| Safety | Watchdog stops, HAT resets, failed writes | server, C library | How often did a safety net act? |
| Sessions | Controller connected, rejected logins | server | Who is using it? |
| Sensors (later) | Obstacle distance, line sensors | drivers to write | What did the car see? |

## Dashboard rows
1. Health: battery, throttle flags, temperature
2. Control: commands and delay
3. Safety: stops, resets, errors

## Build order
1. `/metrics` on the server, with fake-hardware tests
2. Battery reading in C
3. Prometheus and Grafana on the PC
4. Alerts: low battery, under-voltage

## Limits
- Commanded values are not measurements: nothing reports actual wheel speed.
- `/metrics` should be reachable only from the local network.
