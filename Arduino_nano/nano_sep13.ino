#include <Arduino.h>
#include <Wire.h>
#include <BH1750.h>
#include <Adafruit_SHT31.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <avr/wdt.h> // <<<<<<<< ADDED: Watchdog Timer Library

// ===================== Config =====================
#define SERIAL_BAUD 115200

// I2C
#define SHT3X_ADDR 0x44
BH1750 lightMeter;
Adafruit_SHT31 sht31 = Adafruit_SHT31();

// DS18B20 (water temp)
#define DS18B20_PIN 2
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);

// Analog sensors
#define PH_SENSOR_PIN A0
#define EC_SENSOR_PIN A1

// Timing
const unsigned long SENSOR_INTERVAL_MS = 1000;
unsigned long lastReadMs = 0;

// ADC
const float VREF = 4.96;  // วัดจริงจากบอร์ดจะยิ่งแม่น (เช่น 4.98V)
const int   ADC_MAX = 1023;

// Flags
bool shtAvailable = false;
bool bhAvailable  = false;
bool dsAvailable  = false;

// Sensor Values
float airT = -99.0;
float airH = -99.0;
float lux  = -99.0;
float wtT  = -99.0;
float phV  = -99.0;
float ecV  = -99.0;

// ================= pH Calibration (สำคัญมาก: ต้องแก้ไขค่านี้) =================
float V_buf_4p01 = 3.6f;
float V_buf_6p86 = 3.2f;
float V_buf_9p18 = 2.8f;

float ph_m = 0.0f, ph_b = 7.0f; // Slope and Offset for pH calculation

// --- Helper Functions ---
float clampf(float x, float lo, float hi) {
  return (x < lo) ? lo : ((x > hi) ? hi : x);
}

float analogToVolt(int raw) {
  return (raw * VREF) / (float)ADC_MAX;
}

bool computePHLinearFromBuffers(float v4, float v686, float v918, float &m, float &b) {
  if (isnan(v4) || isnan(v686) || isnan(v918)) return false;
  if (fabs(v918 - v686) < 1e-6 || fabs(v686 - v4) < 1e-6) return false;

  float m1 = (9.18f - 6.86f) / (v918 - v686);
  float m2 = (6.86f - 4.01f) / (v686 - v4);
  m = 0.5f * (m1 + m2);
  b = 6.86f - m * v686;
  return true;
}

float phFromVoltage(float V) {
  float ph = ph_m * V + ph_b;
  return clampf(ph, 0.0f, 14.0f);
}

float convertEC(int raw) {
  float v = analogToVolt(raw);
  float ec = v * 2000.0f;
  return clampf(ec, 0.0f, 5000.0f);
}

// ================= Sensor Reading Functions =====================
void readAllSensors() {
  if (shtAvailable) {
    float t = sht31.readTemperature();
    float h = sht31.readHumidity();
    airT = (!isnan(t) && t > -40 && t < 125) ? t : -99.0;
    airH = (!isnan(h) && h >= 0 && h <= 100) ? h : -99.0;
  }
  if (bhAvailable) {
    float lx = lightMeter.readLightLevel();
    lux = (lx >= 0) ? lx : -99.0;
  }

  if (dsAvailable) {
    ds18b20.requestTemperatures();
    float t = ds18b20.getTempCByIndex(0);
    wtT = (t != DEVICE_DISCONNECTED_C && t > -55 && t < 125) ? t : -99.0;
  }

  const int N = 20;
  long sumPh=0, sumEc=0;
  for (int i=0; i<N; i++) {
    sumPh += analogRead(PH_SENSOR_PIN);
    sumEc += analogRead(EC_SENSOR_PIN);
    delay(2);
  }
  int rawPh = sumPh / N;
  int rawEc = sumEc / N;

  float V = analogToVolt(rawPh);
  phV = phFromVoltage(V);
  ecV = convertEC(rawEc);
}

void sendCSV() {
  char csvBuffer[80];
  char tempFloatBuffer[10];

  dtostrf(phV, 1, 2, tempFloatBuffer);
  strcpy(csvBuffer, tempFloatBuffer);
  strcat(csvBuffer, ",");

  dtostrf(ecV, 1, 2, tempFloatBuffer);
  strcat(csvBuffer, tempFloatBuffer);
  strcat(csvBuffer, ",");

  dtostrf(wtT, 1, 2, tempFloatBuffer);
  strcat(csvBuffer, tempFloatBuffer);
  strcat(csvBuffer, ",");

  dtostrf(airT, 1, 2, tempFloatBuffer);
  strcat(csvBuffer, tempFloatBuffer);
  strcat(csvBuffer, ",");

  dtostrf(airH, 1, 2, tempFloatBuffer);
  strcat(csvBuffer, tempFloatBuffer);
  strcat(csvBuffer, ",");

  dtostrf(lux, 1, 0, tempFloatBuffer);
  strcat(csvBuffer, tempFloatBuffer);
  
  Serial.println(csvBuffer);
}

// ================== Setup & Loop ========================
void setup() {
  Serial.begin(SERIAL_BAUD);
  while (!Serial); 
  delay(100);

  // <<<<<<<< ADDED: Enable Watchdog Timer with a 2-second timeout
  // This will automatically reset the Nano if the code hangs for more than 2 seconds.
  wdt_enable(WDTO_2S); 

  Wire.begin();
  Wire.setClock(100000);

  shtAvailable = sht31.begin(SHT3X_ADDR);
  bhAvailable = lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);

  ds18b20.begin();
  DeviceAddress addr;
  dsAvailable = ds18b20.getAddress(addr, 0);

  if (!computePHLinearFromBuffers(V_buf_4p01, V_buf_6p86, V_buf_9p18, ph_m, ph_b)) {
    ph_m = 0.0f;
    ph_b = 7.0f;
  }
}

void loop() {
  // <<<<<<<< ADDED: "Pet" the watchdog at the start of every loop.
  // As long as the loop runs, this line will be executed, and the Nano will not reset.
  wdt_reset(); 

  unsigned long now = millis();
  if (now - lastReadMs >= SENSOR_INTERVAL_MS) {
    lastReadMs = now;
    
    readAllSensors();
    sendCSV();
  }
}