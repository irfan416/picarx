# Sample: one real drive

Recorded on the car on 2026-12-13 and viewed on an iPhone. Nothing here is
simulated.

## Driving
The distance on the video turns yellow under 50 cm and red under 25 cm, where
forward driving is blocked.

| Clear | Near | Blocked |
|---|---|---|
| <img src="drive-clear.png" width="250" alt="Camera view of floor and wall, 65.9 cm ahead, green"> | <img src="drive-near.png" width="250" alt="Camera view closer to the wall, 49.8 cm, yellow"> | <img src="drive-blocked.png" width="250" alt="Camera view at the wall, 16.6 cm, red banner: forward is blocked"> |

## Data
| Readings and live values | Distance ahead |
|---|---|
| <img src="data-tab.png" width="320" alt="Data tab: distance, battery, temperature, motor, line sensors, Wi-Fi and photo count"> | <img src="sonar.png" width="320" alt="Distance cone and 60 second distance history"> |

## This run
| | |
|---|---|
| Length | 4.5 minutes, 1,341 samples |
| Driving | about 59 seconds |
| Photos taken while driving | 132 (1.5 MB in total) |
| Something came closer than 25 cm | 21 times |
| Samples with no ultrasound echo | 121 (9%) |
| Battery | 7.67 to 7.82 V |
| Highest Pi temperature | 55.6 °C |
| Highest CPU load | 0.16 (of 4 cores) |

All samples: [run.csv](run.csv). The photos saved during the run are not
published.

## How it is recorded
```mermaid
flowchart LR
  S["Sensors: ultrasound, line, battery"] --> M["Monitor thread (server/telemetry.py)"]
  Y["Pi: temperature, power, Wi-Fi"] --> M
  C["Motor and steering commands"] --> M
  V["Camera"] -->|while driving| M
  M --> DB[("SQLite on the Pi")]
  M --> F["JPEG photos"]
  DB --> A["History tab and CSV export"]
```

| Column | Meaning | Source |
|---|---|---|
| `seconds` | Time since the run started | |
| `distance_cm` | Distance ahead; empty means no echo | Ultrasonic sensor (C driver) |
| `line_left`, `line_middle`, `line_right` | Raw 0 to 4095 | Line sensors through the Robot HAT |
| `battery_v` | Battery voltage | Robot HAT |
| `drive`, `steer` | Motor %, steering degrees as commanded | Server |
| `blocked` | 1 while something is closer than 25 cm, so forward drive is refused | Server |
| `cpu_temp_c`, `cpu_load`, `mem_free_mb`, `disk_free_gb` | Pi health | Linux |
| `supply_v`, `throttled` | Pi 5 V input and power flags | `vcgencmd` |
| `wifi_dbm` | Wi-Fi signal | Linux |
| `fan_rpm` | Empty: no fan reading on this car | Linux |

A row is written five times a second. Distance is read about ten times a second;
battery and Pi values are refreshed every two seconds, so they repeat between
rows.

To export a run on the Pi:
```bash
python3 tools/export_sample.py > run.csv
```
