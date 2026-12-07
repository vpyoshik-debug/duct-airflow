/*
  Duct Airflow Meter  -  pitot tube + Sensirion SDP810-500Pa + 16x2 I2C LCD
  ---------------------------------------------------------------------------
  Measures velocity pressure (VP) at traverse points I1..I5 at each duct
  station D1, D2, D3 ... and shows average FPM, CFM and m3/h.

  Formulas (same as the web calculator):
    air density  rho = 1.2041 * 293.15/(T+273.15) * (1 - 2.25577e-5*alt)^5.25588   [kg/m3]
    velocity     V   = sqrt(2 * VP / rho)                     [m/s, VP in Pa]
    average      Vavg = sqrt(2/rho) * mean( sqrt(VP_i) )      (average sqrt of VP, not VP)
    area         A   = PI * (D/1000)^2 / 4                    [m2, D in mm]
    airflow      Q   = Vavg * A * 3600                        [m3/h]
                 CFM = m3/h / 1.699,   FPM = m/s * 196.85

  Wiring (Arduino Uno / Nano; ESP32 works too, use its SDA/SCL pins)
    SDP810  VDD -> 5V (Uno) or 3.3V (ESP32), GND -> GND, SDA -> A4, SCL -> A5
    LCD I2C backpack: same SDA/SCL bus, address 0x27 (some are 0x3F)
    Buttons to GND (internal pull-ups used):
      D2 = SAVE   : record the reading at the current point I1..I5
      D3 = NEXT   : finish this station, go to the next one (D1 -> D2 -> D3)
      D4 = DIA +  : duct diameter +10 mm   (only before the first point is saved)
      D5 = DIA -  : duct diameter -10 mm
    Pitot tube: "+" port of the SDP810 -> pitot TOTAL (tip) port,
                "-" port            -> pitot STATIC (side) port.

  Libraries: Wire (built in), LiquidCrystal_I2C (by Frank de Brabander).
  Range: SDP810-500Pa reads up to 500 Pa  ~ 28.9 m/s ~ 5,700 FPM at 1.2 kg/m3.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

// ---------- settings you can change ----------
const uint8_t SDP_ADDR   = 0x25;
const uint8_t LCD_ADDR   = 0x27;
const int     POINTS     = 5;      // I1..I5 per station (your sketch)
int           diaMm      = 500;    // starting duct diameter, mm
float         ductTempC  = 30.0;   // air temperature inside the duct, deg C
float         altitudeM  = 0.0;    // site altitude, m
const uint8_t PIN_SAVE = 2, PIN_NEXT = 3, PIN_UP = 4, PIN_DOWN = 5;
// ---------------------------------------------

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

float zeroPa = 0;                  // offset measured at power-up
float sqrtVp[POINTS];              // stored sqrt(VP) for each point
float vpPa[POINTS];
int   pointIdx = 0;                // 0..POINTS-1
int   station  = 1;                // D1, D2 ...
bool  stationDone = false;
float livePa = 0;                  // smoothed live reading

// ---- Sensirion CRC-8 (poly 0x31, init 0xFF) ----
uint8_t crc8(const uint8_t *d, uint8_t n) {
  uint8_t crc = 0xFF;
  for (uint8_t i = 0; i < n; i++) {
    crc ^= d[i];
    for (uint8_t b = 0; b < 8; b++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
  }
  return crc;
}

bool sdpCommand(uint8_t hi, uint8_t lo) {
  Wire.beginTransmission(SDP_ADDR);
  Wire.write(hi); Wire.write(lo);
  return Wire.endTransmission() == 0;
}

// Reads pressure (Pa) and sensor temperature (C) in continuous mode
bool sdpRead(float &pa, float &tc) {
  uint8_t b[9];
  if (Wire.requestFrom(SDP_ADDR, (uint8_t)9) != 9) return false;
  for (uint8_t i = 0; i < 9; i++) b[i] = Wire.read();
  for (uint8_t i = 0; i < 9; i += 3) if (crc8(&b[i], 2) != b[i + 2]) return false;
  int16_t dp = (int16_t)((b[0] << 8) | b[1]);
  int16_t t  = (int16_t)((b[3] << 8) | b[4]);
  int16_t sf = (int16_t)((b[6] << 8) | b[7]);
  if (sf == 0) return false;
  pa = (float)dp / sf;
  tc = t / 200.0;
  return true;
}

float rho() {
  return 1.2041 * 293.15 / (ductTempC + 273.15) * pow(1.0 - 2.25577e-5 * altitudeM, 5.25588);
}
float areaM2() { return PI * sq(diaMm / 1000.0) / 4.0; }
float velFromSqrt(float s) { return sqrt(2.0 / rho()) * s; }          // m/s

// Average of n readings over ~n*20 ms (steadier value for SAVE / zero)
float averagePa(int n) {
  float sum = 0, pa, tc; int got = 0;
  for (int i = 0; i < n; i++) {
    if (sdpRead(pa, tc)) { sum += pa; got++; }
    delay(20);
  }
  return got ? sum / got : 0;
}

// ---- buttons: returns true once per press ----
bool pressed(uint8_t pin) {
  static uint32_t last[8];
  static bool prev[8] = {1,1,1,1,1,1,1,1};
  bool now = digitalRead(pin);
  bool hit = false;
  if (prev[pin] && !now && millis() - last[pin] > 200) { hit = true; last[pin] = millis(); }
  prev[pin] = now;
  return hit;
}

void showResult() {
  float s = 0;
  for (int i = 0; i < POINTS; i++) s += sqrtVp[i];
  float v   = velFromSqrt(s / POINTS);          // m/s
  float fpm = v * 196.85;
  float m3h = v * areaM2() * 3600.0;
  float cfm = m3h / 1.699;

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("D"); lcd.print(station); lcd.print(" "); lcd.print((long)fpm); lcd.print(" FPM");
  lcd.setCursor(0, 1); lcd.print((long)cfm); lcd.print("cfm "); lcd.print((long)m3h); lcd.print("m3h");

  // CSV line for the serial monitor / Excel
  Serial.print("D"); Serial.print(station); Serial.print(","); Serial.print(diaMm);
  for (int i = 0; i < POINTS; i++) { Serial.print(","); Serial.print(vpPa[i], 1); }
  Serial.print(","); Serial.print(fpm, 0); Serial.print(","); Serial.print(v, 2);
  Serial.print(","); Serial.print(cfm, 0); Serial.print(","); Serial.println(m3h, 0);
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(PIN_SAVE, INPUT_PULLUP); pinMode(PIN_NEXT, INPUT_PULLUP);
  pinMode(PIN_UP, INPUT_PULLUP);   pinMode(PIN_DOWN, INPUT_PULLUP);
  lcd.init(); lcd.backlight();

  sdpCommand(0x3F, 0xF9);                 // stop any running measurement
  delay(10);
  if (!sdpCommand(0x36, 0x15)) {          // continuous diff. pressure, averaged
    lcd.print("Sensor not found"); while (true) delay(1000);
  }
  delay(50);

  lcd.print("Disconnect tubes");
  lcd.setCursor(0, 1); lcd.print("Zeroing...");
  delay(3000);
  zeroPa = averagePa(100);                // ~2 s average = zero offset
  lcd.clear(); lcd.print("Zero "); lcd.print(zeroPa, 2); lcd.print(" Pa");
  delay(1500);

  Serial.print("Station,Dia_mm");
  for (int i = 0; i < POINTS; i++) { Serial.print(",I"); Serial.print(i + 1); Serial.print("_Pa"); }
  Serial.println(",Avg_FPM,Avg_m_s,CFM,m3_h");
}

void loop() {
  // live reading, smoothed
  float pa, tc;
  if (sdpRead(pa, tc)) livePa = 0.8 * livePa + 0.2 * (pa - zeroPa);

  if (pressed(PIN_UP)   && pointIdx == 0 && !stationDone) diaMm += 10;
  if (pressed(PIN_DOWN) && pointIdx == 0 && !stationDone && diaMm > 20) diaMm -= 10;

  if (pressed(PIN_SAVE) && !stationDone) {
    lcd.clear(); lcd.print("Hold still...");
    float p = averagePa(100) - zeroPa;    // ~2 s average at this point
    if (p < 0) p = 0;                     // negative = tubes swapped or no flow
    vpPa[pointIdx]   = p;
    sqrtVp[pointIdx] = sqrt(p);
    pointIdx++;
    if (pointIdx >= POINTS) { stationDone = true; showResult(); }
  }

  if (pressed(PIN_NEXT)) {
    if (stationDone) station++;           // keep station number if not finished
    pointIdx = 0; stationDone = false;
  }

  // live screen while measuring
  static uint32_t lastDraw = 0;
  if (!stationDone && millis() - lastDraw > 300) {
    lastDraw = millis();
    float p = livePa > 0 ? livePa : 0;
    float v = sqrt(2.0 * p / rho());
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("D"); lcd.print(station); lcd.print(" I"); lcd.print(pointIdx + 1);
    lcd.print("/"); lcd.print(POINTS); lcd.print(" "); lcd.print(diaMm); lcd.print("mm");
    lcd.setCursor(0, 1);
    lcd.print((long)(v * 196.85)); lcd.print("fpm "); lcd.print(p, 0); lcd.print("Pa");
  }
  delay(20);
}
