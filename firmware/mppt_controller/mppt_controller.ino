/*
 * MPPT controller for TEG + Solar PV (Arduino Uno/Nano)
 * - Reads voltage/current of each source and the battery
 * - Perturb & Observe MPPT adjusting buck-converter PWM duty
 * - Streams JSON telemetry over serial at 1 Hz
 * - Receives relay commands from Raspberry Pi: "R,<ch>,<0|1>\n"
 *
 * WIRING (adjust divider ratios to your hardware):
 *  A0 PV voltage (divider)     A1 PV current (ACS712-20A)
 *  A2 TEG voltage (divider)    A3 TEG current (ACS712-5A)
 *  A4 Battery voltage          A5 Battery current (ACS712)
 *  D9  PWM -> PV converter gate driver   D10 PWM -> TEG converter gate driver
 *  D2  ONE_WIRE bus (DS18B20 x4: TEG hot, TEG cold, greenhouse air, outside air)
 *  D4..D7 relays: lights, extra fans, spare, grid-tie contactor
 */
#include <OneWire.h>
#include <DallasTemperature.h>

const float VREF = 5.0;
const float PV_V_DIV = 11.0, TEG_V_DIV = 5.0, BAT_V_DIV = 5.0;  // divider ratios
const float ACS_SENS = 0.100, ACS_OFFSET = 2.5;                 // 20A ACS712: 100 mV/A
const int   RELAY_PINS[4] = {4, 5, 6, 7};
const float DUTY_STEP = 0.005, DUTY_MIN = 0.05, DUTY_MAX = 0.90;

OneWire oneWire(2);
DallasTemperature ds(&oneWire);

struct Mppt { int pin; float duty, lastP; int dir; };
Mppt pv  = {9,  0.4, 0, 1};
Mppt teg = {10, 0.4, 0, 1};

float readV(int pin, float div) { return analogRead(pin) * VREF / 1023.0 * div; }
float readI(int pin) { return (analogRead(pin) * VREF / 1023.0 - ACS_OFFSET) / ACS_SENS; }

void setPwm(int pin, float duty) {  // default ~490 Hz; reconfigure timers for higher frequency
  analogWrite(pin, (int)(constrain(duty, DUTY_MIN, DUTY_MAX) * 255));
}

// Perturb & Observe: keep stepping in the same direction while power rises
void mpptStep(Mppt &m, float v, float i) {
  float p = v * i;
  if (p < 0.5) { m.duty = 0.4; setPwm(m.pin, m.duty); m.lastP = 0; return; }  // source inactive
  if (p < m.lastP) m.dir = -m.dir;
  m.duty = constrain(m.duty + m.dir * DUTY_STEP, DUTY_MIN, DUTY_MAX);
  m.lastP = p;
  setPwm(m.pin, m.duty);
}

void setup() {
  Serial.begin(115200);
  ds.begin();
  for (int k = 0; k < 4; k++) { pinMode(RELAY_PINS[k], OUTPUT); digitalWrite(RELAY_PINS[k], LOW); }
  pinMode(pv.pin, OUTPUT);
  pinMode(teg.pin, OUTPUT);
}

unsigned long tLast = 0, tMppt = 0;

void loop() {
  // Fast loop: MPPT every 50 ms
  if (millis() - tMppt >= 50) {
    tMppt = millis();
    mpptStep(pv,  readV(A0, PV_V_DIV),  readI(A1));
    mpptStep(teg, readV(A2, TEG_V_DIV), readI(A3));
  }
  // Relay commands from Raspberry Pi
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    if (s.startsWith("R,") && s.length() >= 5) {
      int ch = s.charAt(2) - '0', st = s.charAt(4) - '0';
      if (ch >= 0 && ch < 4) digitalWrite(RELAY_PINS[ch], st ? HIGH : LOW);
    }
  }
  // Telemetry at 1 Hz
  if (millis() - tLast >= 1000) {
    tLast = millis();
    ds.requestTemperatures();
    Serial.print("{\"pv_v\":");   Serial.print(readV(A0, PV_V_DIV), 2);
    Serial.print(",\"pv_i\":");   Serial.print(readI(A1), 2);
    Serial.print(",\"teg_v\":");  Serial.print(readV(A2, TEG_V_DIV), 2);
    Serial.print(",\"teg_i\":");  Serial.print(readI(A3), 2);
    Serial.print(",\"bat_v\":");  Serial.print(readV(A4, BAT_V_DIV), 2);
    Serial.print(",\"bat_i\":");  Serial.print(readI(A5), 2);
    Serial.print(",\"t_hot\":");  Serial.print(ds.getTempCByIndex(0), 1);
    Serial.print(",\"t_cold\":"); Serial.print(ds.getTempCByIndex(1), 1);
    Serial.print(",\"t_air\":");  Serial.print(ds.getTempCByIndex(2), 1);
    Serial.print(",\"t_out\":");  Serial.print(ds.getTempCByIndex(3), 1);
    Serial.println("}");
  }
}
