# Urban-Farm Greenhouse: Real-time Energy Harvesting & Power Conditioning System

![License: MIT](https://img.shields.io/badge/license-MIT-green)
![SDG](https://img.shields.io/badge/SDG-7%20%7C%2011%20%7C%2012%20%7C%2013-blue)

A modular, fault-tolerant energy-management system for a **grid-connected urban-farm greenhouse**.
It harvests **waste heat (Thermoelectric Generator)** and **solar PV**, conditions the power with
**MPPT DC-DC converters**, stores it in a **battery ESS**, and uses a **real-time controller** to
keep critical greenhouse systems alive during grid outages.

**Live demo (simulator):** `https://vikashsingh96530-glitch.github.io/urban-greenhouse-energy-system/`

## Features
- Dual-source harvesting: TEG (waste heat) + solar PV
- Perturb & Observe MPPT for each source (Arduino firmware)
- Battery ESS with SoC limits (15 % reserve, 95 % ceiling) for load levelling and backup
- Priority-based load shedding in islanded mode (lights, then fans, then critical-only)
- Raspberry Pi supervisor: logging, MQTT telemetry, relay control
- Browser-based 24-hour simulator with fault injection (grid outage, TEG failure, PV shading)

## Repository layout
| Path | Purpose |
|---|---|
| `index.html` | Self-contained simulator / dashboard (no build step) |
| `firmware/mppt_controller/` | Arduino sketch: sensing, MPPT, JSON telemetry |
| `raspberry_pi/supervisor.py` | Supervisory controller, load shedding, MQTT, CSV log |
| `docs/ARCHITECTURE.md` | System design, equations, control logic, BOM |
| `docs/DEPLOYMENT.md` | GitHub, GitHub Pages and hardware deployment |
| `.github/workflows/pages.yml` | Auto-deploy simulator to GitHub Pages |

## Quick start
**Simulator:** open `index.html` in any browser. Use the controls to inject faults.

**Hardware:**
1. Flash `firmware/mppt_controller/mppt_controller.ino` to an Arduino (Uno/Nano).
2. On the Raspberry Pi: `pip install -r raspberry_pi/requirements.txt` then
   `python3 raspberry_pi/supervisor.py --port /dev/ttyUSB0`.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [docs/DEPLOYMENT.md](docs/DEPLOYMENT.md).

## Simulation assumptions
TEG power is modelled as `P = 0.1 * dT^2` W (illustrative; replace with your module datasheet).
Solar array 1.2 kW peak; battery default 5 kWh. Results are indicative, not measured data.

## License
MIT
