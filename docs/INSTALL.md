# Installation and local simulator run

## Current software requirements

- Python 3.12 or later with the standard library.
- Node.js 22 or later only if checking JavaScript syntax.
- No network access, Python package installation, cloud account, or hardware is needed for the simulator.

## Run checks

```sh
python3 -m compileall -q simulator tests
python3 -m unittest discover -s tests -v
node --check web/app.js
```

## Run the local simulator UI

```sh
python3 -m simulator.smartbenchpsu.server --port 8765
```

Open `http://127.0.0.1:8765` on the same computer. The service is loopback-only. Do not publish it through a reverse proxy or bind it to another address. The UI's cached PWA shell does not include or cache telemetry; readings and control are unavailable while the simulator process is stopped.

This installation guide is for software simulation. It is not an ESP32 flashing or hardware setup guide.
