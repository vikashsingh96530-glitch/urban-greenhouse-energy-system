# System Architecture

## Block diagram
```
 Greenhouse waste heat --> [TEG array] --\
                                          >--> [MPPT DC-DC] --> DC bus (12/24 V) --+--> [Battery ESS + BMS]
 Sunlight ------------> [PV array] ------/                                         +--> [DC loads: sensors, pumps, controller]
                                                                                   +--> [Inverter] --> AC loads (fans, lights)
 Utility grid <---- [Grid-tie contactor / charger] <------------------------------/
                         ^
 [Arduino: MPPT + sensing] <--serial--> [Raspberry Pi: supervisor, logging, MQTT] --> dashboard
```

## Subsystems
1. **TEG array**: Bi2Te3 modules between a hot greenhouse-air/duct heat exchanger and a cold-side heat sink. Output scales roughly with dT squared. Use generator-rated modules and a boost converter, since TEG voltage is low (about 1-6 V).
2. **Solar PV**: 100-300 W panels feeding a buck MPPT charge stage.
3. **DC-DC conversion**: synchronous buck (PV) and boost / buck-boost (TEG), driven by PWM from the Arduino using Perturb & Observe.
4. **ESS**: 12 V LiFePO4 (or lead-acid) with BMS. Operating window 15-95 % SoC.
5. **Control**: Arduino (50 ms MPPT loop, 1 Hz telemetry) plus Raspberry Pi (supervision, load shedding, logging, MQTT).

## Control logic
| Condition | Mode | Action |
|---|---|---|
| Grid OK, surplus | CHARGING / EXPORTING | Charge ESS to 95 %, export the rest if net-metered |
| Grid OK, deficit | DISCHARGING | Use ESS down to 15 %, then import |
| Grid out, SoC >= 40 % | ISLANDED | All loads on |
| Grid out, 20-40 % | ISLANDED_SHEDDING | Shed grow lights |
| Grid out, < 20 % | ISLANDED_CRITICAL | Shed lights and extra fans |
| Grid out, < 15 % | CRITICAL_ONLY | Sensors, pumps, controller only, raise alarm |

## Key equations
- TEG power: `P_teg = (S * dT)^2 / (4 * R_int)`; the simulator uses the simplified `0.1 * dT^2` W.
- Converter efficiency: `eta = P_out / P_in` (modelled 0.90-0.98 versus loading).
- Battery SoC: `SoC[k+1] = SoC[k] + (eta_c * P_chg - P_dis / eta_d) * dt / E_cap`.
- Energy autonomy: `(E_load - E_grid_import) / E_load`.

## Fault tolerance
- Independent MPPT per source, so one failing source does not stop the other.
- Grid loss triggers automatic islanding and load shedding.
- Critical loads sit on a dedicated DC branch with priority.
- BMS over/under-voltage protection and a fuse on every source and the battery.

## Indicative bill of materials
| Item | Qty | Notes |
|---|---|---|
| TEG modules (generator-rated) | 10-40 | Match the hot-side temperature rating |
| Heat exchanger + finned heat sink | 1 set | |
| PV panel 100-300 W | 1-4 | |
| Synchronous buck module + MOSFET driver | 1 | PV stage |
| Boost / buck-boost converter | 1 | TEG stage |
| LiFePO4 12.8 V battery + BMS | 1 | |
| Inverter 12 V to 230 V, about 1 kW | 1 | |
| Arduino Uno/Nano | 1 | |
| Raspberry Pi 4 | 1 | |
| ACS712 current sensors, voltage dividers | 6 | |
| DS18B20 temperature sensors | 4 | |
| 4-channel relay board | 1 | |
| Fuses, breakers, DC isolators, enclosure | - | Safety-critical |

## Safety
Involve a qualified electrician for anything on mains or high-current DC. Fuse every source and the battery, and use correctly rated cabling and isolators.
