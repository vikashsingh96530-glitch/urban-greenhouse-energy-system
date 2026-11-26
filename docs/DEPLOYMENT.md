# Deployment Guide

## 1. Publish to GitHub
```bash
cd urban-greenhouse-energy-system
git init
git add .
git commit -m "Initial commit: greenhouse energy harvesting system"
git branch -M main
```
Create an empty repository at https://github.com/new (name `urban-greenhouse-energy-system`, do not add a README), then:
```bash
git remote add origin https://github.com/<your-username>/urban-greenhouse-energy-system.git
git push -u origin main
```
If asked to log in, use a Personal Access Token (Settings > Developer settings > Personal access tokens) or run `gh auth login`.

Edit `LICENSE` (your name) and the demo URL in `README.md`, then commit and push.

## 2. Deploy the simulator (GitHub Pages)
1. Repo > **Settings > Pages > Build and deployment > Source: GitHub Actions**.
2. Push to `main`; the workflow `.github/workflows/pages.yml` runs.
3. The site goes live at `https://<your-username>.github.io/urban-greenhouse-energy-system/`. Check progress in the **Actions** tab.

Alternative: drag and drop `index.html` onto Netlify (no build step needed).

## 3. Deploy on hardware
**Arduino**
1. Install the Arduino IDE. In Library Manager install *OneWire* and *DallasTemperature*.
2. Open `firmware/mppt_controller/mppt_controller.ino`, set the divider ratios and sensor constants, choose board and port, then Upload.
3. Open Serial Monitor at 115200 baud; JSON lines should appear every second.

**Raspberry Pi**
```bash
sudo apt update && sudo apt install -y python3-pip mosquitto
git clone https://github.com/<your-username>/urban-greenhouse-energy-system.git
cd urban-greenhouse-energy-system
pip3 install -r raspberry_pi/requirements.txt
python3 raspberry_pi/supervisor.py --port /dev/ttyUSB0 --mqtt localhost
```
Run on boot with systemd, in `/etc/systemd/system/greenhouse.service`:
```ini
[Unit]
Description=Greenhouse energy supervisor
After=network.target

[Service]
WorkingDirectory=/home/pi/urban-greenhouse-energy-system/raspberry_pi
ExecStart=/usr/bin/python3 supervisor.py --port /dev/ttyUSB0 --mqtt localhost
Restart=always
User=pi

[Install]
WantedBy=multi-user.target
```
```bash
sudo systemctl enable --now greenhouse
```

## 4. Test plan
| Test | Pass criterion |
|---|---|
| Sensor calibration vs. multimeter | within 3 % |
| MPPT convergence under changing light | settles in under 5 s |
| Simulated grid loss (`echo 0 > /tmp/grid_ok`) | mode changes; lights shed according to SoC |
| Grid restore (`echo 1 > /tmp/grid_ok`) | all loads restored |
| 24 h run | CSV log complete, no crashes |

## 5. Troubleshooting
- No serial data: check the port (`ls /dev/ttyUSB* /dev/ttyACM*`), baud rate, and group membership (`sudo usermod -aG dialout $USER`).
- DS18B20 reads -127: check the 4.7 kOhm pull-up on the data line.
- Pages shows 404: confirm Source is set to GitHub Actions and the workflow succeeded.
