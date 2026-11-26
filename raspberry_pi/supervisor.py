#!/usr/bin/env python3
"""Supervisory controller: reads Arduino telemetry, runs load-shedding/ESS logic,
logs to CSV and publishes to MQTT.

Usage: python3 supervisor.py --port /dev/ttyUSB0 [--mqtt localhost]
"""
import argparse, csv, json, os, time
import serial

try:
    import paho.mqtt.client as mqtt
except ImportError:
    mqtt = None

# 12 V battery approximate resting-voltage -> SoC table; calibrate for your battery chemistry
SOC_TABLE = [(11.8, 0), (12.0, 10), (12.2, 25), (12.4, 50), (12.6, 75), (12.8, 100)]
RESERVE = 15
RELAY = {"lights": 0, "fans": 1, "spare": 2, "grid": 3}


def soc_from_v(v):
    if v <= SOC_TABLE[0][0]:
        return 0.0
    for (v0, s0), (v1, s1) in zip(SOC_TABLE, SOC_TABLE[1:]):
        if v <= v1:
            return s0 + (s1 - s0) * (v - v0) / (v1 - v0)
    return 100.0


def decide(grid_ok, soc):
    """Return desired relay states and mode string."""
    if grid_ok:
        return {"lights": 1, "fans": 1}, "GRID_TIED"
    if soc < RESERVE:
        return {"lights": 0, "fans": 0}, "CRITICAL_ONLY"
    if soc < 20:
        return {"lights": 0, "fans": 0}, "ISLANDED_CRITICAL"
    if soc < 40:
        return {"lights": 0, "fans": 1}, "ISLANDED_SHEDDING"
    return {"lights": 1, "fans": 1}, "ISLANDED"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="/dev/ttyUSB0")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--mqtt", default=None, help="MQTT broker host")
    ap.add_argument("--topic", default="greenhouse/energy")
    ap.add_argument("--grid-ok-file", default="/tmp/grid_ok",
                    help="file containing 1/0; replace with a real mains-sense GPIO input")
    a = ap.parse_args()

    ser = serial.Serial(a.port, a.baud, timeout=2)
    client = None
    if a.mqtt and mqtt:
        client = mqtt.Client()
        client.connect(a.mqtt, 1883, 60)
        client.loop_start()

    is_new = not os.path.exists("energy_log.csv")
    f = open("energy_log.csv", "a", newline="")
    writer = None
    last_state = {}

    while True:
        line = ser.readline().decode(errors="ignore").strip()
        if not line.startswith("{"):
            continue
        try:
            d = json.loads(line)
        except json.JSONDecodeError:
            continue

        d["pv_w"] = round(d["pv_v"] * d["pv_i"], 2)
        d["teg_w"] = round(d["teg_v"] * d["teg_i"], 2)
        d["soc"] = round(soc_from_v(d["bat_v"]), 1)
        d["dT"] = round(d["t_hot"] - d["t_cold"], 1)
        try:
            grid_ok = open(a.grid_ok_file).read().strip() != "0"
        except FileNotFoundError:
            grid_ok = True
        want, d["mode"] = decide(grid_ok, d["soc"])
        d["grid_ok"] = int(grid_ok)
        d["ts"] = int(time.time())

        for name, st in want.items():  # send relay commands only on change
            if last_state.get(name) != st:
                ser.write(f"R,{RELAY[name]},{st}\n".encode())
                last_state[name] = st

        if writer is None:
            writer = csv.DictWriter(f, fieldnames=list(d.keys()))
            if is_new:
                writer.writeheader()
        writer.writerow(d)
        f.flush()
        if client:
            client.publish(a.topic, json.dumps(d))
        print(d["mode"], f"PV={d['pv_w']:.0f}W TEG={d['teg_w']:.1f}W SoC={d['soc']}%")


if __name__ == "__main__":
    main()
