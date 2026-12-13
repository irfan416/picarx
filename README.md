# picarx

My own C control code for the SunFounder PiCar-X (Raspberry Pi 5), with a
FastAPI server and a React joystick.

## Workflow
```mermaid
flowchart TB
  subgraph W["Windows computer"]
    E["VS Code"] --> F["Local picarx files"]
  end
  W <-->|git push / pull| G["GitHub: irfan416/picarx"]
  G -->|git pull| P["Raspberry Pi 5: build, run, test hardware"]
```
GitHub is the source of truth. The Pi only reads from it.

## On the Pi
```bash
make all     # build
make test    # tests with fake hardware, nothing moves
```
`./picarx_ctl stop` moves the servos to center. `./picarx` drives the motors:
lift the wheels off the ground first.

The server needs `PICARX_API_TOKEN` to be set.

## Documentation
Start at [docs/](docs/README.md): architecture, roadmap, problems and decisions.
