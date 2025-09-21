#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoPixel.h>
#include <TimeLib.h>
#include <WiFiUdp.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"


// --- WiFi and API Credentials ---
#define WIFI_SSID "Napapat_2.4G"
#define WIFI_PASSWORD "kai949456"
#define API_KEY "AIzaSyDRn8HHi_a4SAgFDAOvm0-ks_IGVfhCEZ0"
#define DATABASE_URL "https://dashboard-4de68-default-rtdb.asia-southeast1.firebasedatabase.app"
#define USER_EMAIL "espauth@gmail.com"
#define USER_PASSWORD "espauth_0688"


#define SUPABASE_API_URL "https://filyujdgxtjoqkebvegb.supabase.co/rest/v1/sensor_logs"
#define SUPABASE_API_KEY "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6ImZpbHl1amRneHRqb3FrZWJ2ZWdiIiwicm9sZSI6ImFub24iLCJpYXQiOjE3NTA3NTk1NjAsImV4cCI6MjA2NjMzNTU2MH0.2-CROlvK_eQYoIvI9PqRRmLGOfLD2TQnsQfwMAyxJ0k"


// --- Hardware and System Configuration ---
#define Firebase_id "floor1" // Used for Firebase path
#define Supabase_id "1"        // Used for Supabase payload (as integer)


#define RELAY_LIGHT 4
#define RELAY_FAN 5
#define RELAY_PUMP 6
#define RELAY_FERT_A 15
#define RELAY_FERT_B 16


#define RGB_PIN 48
#define RGB_NUM_PIXELS 1
#define RGB_BRIGHTNESS 90


#define NANO_RX_PIN 17
#define NANO_TX_PIN 18


// --- Timing Intervals (in milliseconds) ---
#define SENSOR_INTERVAL 1000
#define FIREBASE_SENSOR_INTERVAL 2000
#define FIREBASE_RELAY_INTERVAL 1000
#define REMOTE_CONFIG_INTERVAL 30000
#define WIFI_CHECK_INTERVAL 45000
#define MEMORY_CHECK_INTERVAL 60000
#define NANO_DATA_TIMEOUT_MS 15000
const uint32_t TOKEN_REFRESH_INTERVAL = 35 * 60 * 1000; // 35 minutes


// --- Firebase Objects ---
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
bool firebaseReady = false;
bool signupOK = false;


// --- Firebase Re-initialization Control (FIXED) ---
uint8_t fbReinitFailures = 0;
uint32_t lastFbReinitMs = 0;
const uint32_t FB_REINIT_MIN_INTERVAL_MS = 5000;
const uint8_t FB_REINIT_MAX_TRIES = 5;
uint32_t lastTokenRefresh = 0;


// --- Hardware Objects ---
HardwareSerial nanoSerial(2);
Adafruit_NeoPixel rgbLed(RGB_NUM_PIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);
WiFiUDP Udp;


// --- Sensor and State Variables ---
bool nanoAvailable = false;
float currentTemp = 28.0;
float currentHumid = 60.0;
float currentWt   = 25.0;
float currentPh   = 7.0;
float currentEc   = 1500.0;
float currentLux  = 0.0;


// --- Relay Control ---
String relayMode = "manual";
DynamicJsonDocument relayTimeDoc(2048);
bool relayStates[5] = {false, false, false, false, false};
const uint8_t relayPins[] = {RELAY_LIGHT, RELAY_FAN, RELAY_PUMP, RELAY_FERT_A, RELAY_FERT_B};
const char* relayNames[] = {"light", "fan", "pump", "fertA", "fertB"};
const int relayCount = 5;


// --- Remote Logging ---
bool supabaseLogEnabled = false;
unsigned long supabaseLogIntervalMs = 60000;


// --- Timers ---
unsigned long lastFirebaseSensorUpdate = 0;
unsigned long lastFirebaseRelayCheck = 0;
unsigned long lastRemoteConfigCheck = 0;
unsigned long lastSupabaseSend = 0;
unsigned long lastWiFiCheck = 0;
unsigned long lastValidNanoDataMs = 0;
unsigned long lastMemoryCheck = 0;


// --- NTP Configuration ---
const char* ntpServerName = "pool.ntp.org";
const int timeZone = 7;


// --- Function Prototypes ---
void setupWiFi();
void setupFirebase();
void setupSensors();
void setRgbColor(uint8_t r, uint8_t g, uint8_t b);
void readFromNano();
void checkWiFiConnection();
void checkFirebaseConnection();
void tryRebeginFirebase(const char* reason);
void updateFirebaseSensorData();
void updateRelayStatus();
void updateRemoteConfig();
void sendToSupabase();
void manageMemory();
String getCurrentTimeString();
int timeToMinutes(const String &timeStr);
bool isTimeInRange(const String &currentTime, const String &startTime, const String &endTime);
time_t getNtpTime();
void handleFirebaseUnavailable();
bool pushRelayStatesToFirebase();
bool checkTokenStatus();


// --- Time Helper Functions ---
int timeToMinutes(const String &timeStr) {
  if (timeStr.length() != 5 || timeStr.charAt(2) != ':') return -1;
  int hh = timeStr.substring(0, 2).toInt();
  int mm = timeStr.substring(3, 5).toInt();
  if (hh < 0 || hh > 23 || mm < 0 || mm > 59) return -1;
  return hh * 60 + mm;
}


bool isTimeInRange(const String &currentTime, const String &startTime, const String &endTime) {
  if (startTime.length() == 0 || endTime.length() == 0 || startTime == endTime) return false;
  int current = timeToMinutes(currentTime);
  int start = timeToMinutes(startTime);
  int end = timeToMinutes(endTime);
  if (current < 0 || start < 0 || end < 0) return false;
  if (start <= end) return (current >= start && current < end);
  return (current >= start || current < end);
}


String getCurrentTimeString() {
  char timeStr[6];
  snprintf(timeStr, sizeof(timeStr), "%02d:%02d", hour(), minute());
  return String(timeStr);
}


bool checkTwoPeriodsOn(const String &nowTime, const JsonObject &parent) {
  bool on = false;
  if (parent.containsKey("period1")) {
    JsonObject p1 = parent["period1"].as<JsonObject>();
    if (p1.containsKey("start") && p1.containsKey("end")) {
      String s = p1["start"].as<String>();
      String e = p1["end"].as<String>();
      if (isTimeInRange(nowTime, s, e)) on = true;
    }
  }
  if (!on && parent.containsKey("period2")) {
    JsonObject p2 = parent["period2"].as<JsonObject>();
    if (p2.containsKey("start") && p2.containsKey("end")) {
      String s = p2["start"].as<String>();
      String e = p2["end"].as<String>();
      if (isTimeInRange(nowTime, s, e)) on = true;
    }
  }
  return on;
}


bool checkSinglePeriodOn(const String &nowTime, const JsonObject &parent) {
  if (!parent.containsKey("period1")) return false;
  JsonObject p = parent["period1"].as<JsonObject>();
  if (!p.containsKey("start") || !p.containsKey("end")) return false;
  String s = p["start"].as<String>();
  String e = p["end"].as<String>();
  return isTimeInRange(nowTime, s, e);
}


// --- Fertilizer State Machine ---
enum FertState { FERT_IDLE = 0, FERT_AVG_WINDOW, FERT_DOSING };
FertState fertState = FERT_IDLE;
bool fertActiveWindow = false;
unsigned long fertStateStartMs = 0;
const unsigned long FERT_AVG_WINDOW_MS = 10000;
const unsigned long FERT_DOSE_MS = 10000;
const float FERT_EC_THRESHOLD = 500.0;


void resetFertSM() {
  fertState = FERT_IDLE;
  fertActiveWindow = false;
  digitalWrite(RELAY_FERT_A, LOW);
  digitalWrite(RELAY_FERT_B, LOW);
}


void runFertilizerAuto(bool withinPeriod1) {
  unsigned long nowMs = millis();
  unsigned long fertSamples = 0;
  double fertEcAccum = 0.0;
  
  if (withinPeriod1 && !fertActiveWindow) {
    fertActiveWindow = true;
    fertState = FERT_AVG_WINDOW;
    fertStateStartMs = nowMs;
    if (relayStates[3]) { relayStates[3] = false; digitalWrite(RELAY_FERT_A, LOW); }
    if (relayStates[4]) { relayStates[4] = false; digitalWrite(RELAY_FERT_B, LOW); }
  } else if (!withinPeriod1) {
    if (relayStates[3]) { relayStates[3] = false; digitalWrite(RELAY_FERT_A, LOW); }
    if (relayStates[4]) { relayStates[4] = false; digitalWrite(RELAY_FERT_B, LOW); }
    resetFertSM();
    return;
  }
  switch (fertState) {
    case FERT_IDLE: break;
    case FERT_AVG_WINDOW:
      if (!isnan(currentEc) && currentEc >= 0) { fertEcAccum += currentEc; fertSamples++; }
      if (nowMs - fertStateStartMs >= FERT_AVG_WINDOW_MS) {
        double avg = (fertSamples > 0) ? (fertEcAccum / (double)fertSamples) : 999999.0;
        if (avg < FERT_EC_THRESHOLD) {
          fertState = FERT_DOSING;
          fertStateStartMs = nowMs;
          if (!relayStates[3]) { relayStates[3] = true; digitalWrite(RELAY_FERT_A, HIGH); }
          if (!relayStates[4]) { relayStates[4] = true; digitalWrite(RELAY_FERT_B, HIGH); }
        } else {
          fertState = FERT_IDLE;
        }
      }
      break;
    case FERT_DOSING:
      if (nowMs - fertStateStartMs >= FERT_DOSE_MS) {
        if (relayStates[3]) { relayStates[3] = false; digitalWrite(RELAY_FERT_A, LOW); }
        if (relayStates[4]) { relayStates[4] = false; digitalWrite(RELAY_FERT_B, LOW); }
        fertState = FERT_IDLE;
      }
      break;
  }
}


// --- Main Setup and Loop ---
void setup() {
  Serial.begin(250000);
  btStop();
  setCpuFrequencyMhz(160);

  rgbLed.begin();
  rgbLed.setBrightness(RGB_BRIGHTNESS);
  setRgbColor(255, 255, 255); // White on boot

  for (int i = 0; i < relayCount; i++) { pinMode(relayPins[i], OUTPUT); digitalWrite(relayPins[i], LOW); }

  setupWiFi();
  setupFirebase();
  setupSensors();

  Udp.begin(8888);
  setSyncProvider(getNtpTime);
  setSyncInterval(1800);
}


void loop() {
  unsigned long nowMs = millis();

  readFromNano();
  // Refresh time after serial read to avoid underflow if lastValidNanoDataMs updated inside readFromNano
  nowMs = millis();
  unsigned long elapsedSinceNano = nowMs - lastValidNanoDataMs;
  if (nanoAvailable && (elapsedSinceNano > NANO_DATA_TIMEOUT_MS)) {
    Serial.printf("[LED][YELLOW] Nano timeout: no data for %lu ms (threshold %lu ms)\n",
                  (unsigned long)elapsedSinceNano, (unsigned long)NANO_DATA_TIMEOUT_MS);
    nanoAvailable = false;
    setRgbColor(255, 255, 0); // Yellow for Nano timeout
  }
  
  if (nowMs - lastFirebaseRelayCheck >= FIREBASE_RELAY_INTERVAL) {
    if (firebaseReady) updateRelayStatus(); else handleFirebaseUnavailable();
    lastFirebaseRelayCheck = nowMs;
  }
  
  if (nowMs - lastFirebaseSensorUpdate >= FIREBASE_SENSOR_INTERVAL) {
    if (firebaseReady) updateFirebaseSensorData(); else handleFirebaseUnavailable();
    lastFirebaseSensorUpdate = nowMs;
  }
  
  if (nowMs - lastRemoteConfigCheck >= REMOTE_CONFIG_INTERVAL) {
    if (firebaseReady) updateRemoteConfig(); else handleFirebaseUnavailable();
    lastRemoteConfigCheck = nowMs;
  }
  
  if (supabaseLogEnabled && (nowMs - lastSupabaseSend >= supabaseLogIntervalMs)) {
    if (WiFi.status() == WL_CONNECTED) sendToSupabase();
    lastSupabaseSend = nowMs;
  }
  
  if (nowMs - lastWiFiCheck >= WIFI_CHECK_INTERVAL) {
    checkWiFiConnection();
    checkFirebaseConnection();
    lastWiFiCheck = nowMs;
  }

  if (nowMs - lastTokenRefresh >= TOKEN_REFRESH_INTERVAL) {
    Firebase.refreshToken(&config);
    lastTokenRefresh = nowMs;
  }

  if (nowMs - lastMemoryCheck >= MEMORY_CHECK_INTERVAL) {
    manageMemory();
    lastMemoryCheck = nowMs;
  }

  Firebase.ready();
  delay(20);
}


// --- Networking and Firebase Functions ---
void setupWiFi() {
  setRgbColor(0, 0, 255); // Blue for connecting
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(true);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    setRgbColor(0, 255, 0); // Green for connected
  } else {
    Serial.println("[ERROR] WiFi connect failed at boot -> restarting soon");
    setRgbColor(255, 0, 0); // Red for failure
    delay(2000);
    ESP.restart();
  }
}


void setupFirebase() {
  config.api_key = API_KEY;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;
  config.database_url = DATABASE_URL;
  config.signer.preRefreshSeconds = 300;
  config.token_status_callback = tokenStatusCallback;
  fbdo.setResponseSize(4096);
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  unsigned long startTime = millis();
  while (!Firebase.ready() && (millis() - startTime < 15000)) {
    delay(100);
  }

  if (Firebase.ready()) {
    firebaseReady = true;
    signupOK = true;
    setRgbColor(0, 255, 0);
  } else {
    firebaseReady = false;
    setRgbColor(255, 255, 0); // Yellow warning for FB init fail
    Serial.println("[LED][YELLOW] Firebase init failed: TokenHelper not ready at boot");
  }
  
  fbReinitFailures = 0;
  lastFbReinitMs = millis();
  lastTokenRefresh = millis();
}


void setupSensors() {
  nanoSerial.begin(115200, SERIAL_8N1, NANO_RX_PIN, NANO_TX_PIN);
  nanoSerial.setRxBufferSize(512); 
}


void setRgbColor(uint8_t r, uint8_t g, uint8_t b) {
  rgbLed.clear();
  rgbLed.setPixelColor(0, rgbLed.Color(r, g, b));
  rgbLed.show();
}


void checkWiFiConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    setRgbColor(255, 0, 0); // Red for lost connection
    WiFi.disconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}


void tryRebeginFirebase(const char* reason) {
  uint32_t nowMs = millis();

  if (nowMs - lastFbReinitMs < FB_REINIT_MIN_INTERVAL_MS) {
    return;
  }

  if (fbReinitFailures >= FB_REINIT_MAX_TRIES) {
    Serial.println("[ERROR] Firebase reinit exceeded max tries, restarting ESP32...");
    setRgbColor(255, 0, 255); // Purple for fatal error
    delay(2000);
    ESP.restart();
  }

  if (WiFi.status() != WL_CONNECTED) {
    checkWiFiConnection();
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
      delay(500);
      attempts++;
    }
    if (WiFi.status() != WL_CONNECTED) {
      fbReinitFailures++;
      return;
    }
  }

  Firebase.begin(&config, &auth);
  lastFbReinitMs = nowMs;

  if (Firebase.ready()) {
    firebaseReady = true;
    signupOK = true;
    fbReinitFailures = 0;
    setRgbColor(0, 255, 0);
    lastTokenRefresh = nowMs;
  } else {
    firebaseReady = false;
    signupOK = false;
    fbReinitFailures++;
    Serial.printf("[ERROR] Firebase reinit failed (%d/%d)\n", fbReinitFailures, FB_REINIT_MAX_TRIES);
    setRgbColor(255, 0, 0);
  }
}


void checkFirebaseConnection() {
  if (!Firebase.ready()) {
    if (firebaseReady) {
      setRgbColor(255, 0, 0); // Red
    }
    firebaseReady = false;
    tryRebeginFirebase("not ready in check");
  } else {
    if (!firebaseReady) {
      setRgbColor(0, 255, 0); // Green
    }
    firebaseReady = true;
  }
}


bool checkTokenStatus() {
  if (!Firebase.ready()) return false;
  String uid = auth.token.uid.c_str();
  return (uid.length() > 0);
}


void manageMemory() {
  size_t freeHeap = ESP.getFreeHeap();
  if (freeHeap < 20000) {
    Serial.println("[ERROR] Critical memory - restarting");
    setRgbColor(255, 0, 255); // Purple
    delay(500); 
    ESP.restart();
  }
}


void handleFirebaseUnavailable() {
  static unsigned long lastWarnMs = 0;
  unsigned long nowMs = millis();
  if (nowMs - lastWarnMs >= 5000) { // cooldown to avoid spam
    Serial.println("[LED][YELLOW] Firebase temporarily unavailable - using local operations");
    lastWarnMs = nowMs;
  }
  setRgbColor(255, 255, 0); // Yellow
}


void readFromNano() {
    static char nanoBuffer[256];
    static int bufferPos = 0;
    static unsigned long lastCharMs = 0;
    const unsigned long INTRA_LINE_TIMEOUT_MS = 200; // Timeout ระหว่างตัวอักษร

    // 1. ตรวจสอบ Timeout: ถ้าได้รับข้อมูลมาแค่บางส่วนแล้วเงียบไป
    if (bufferPos > 0 && (millis() - lastCharMs > INTRA_LINE_TIMEOUT_MS)) {
        nanoBuffer[bufferPos] = '\0'; // ปิดท้ายสตริงที่ได้รับมาไม่ครบ
        Serial.printf("[NANO ERROR] Intra-line timeout. Discarding partial data: \"%s\"\n", nanoBuffer);
        bufferPos = 0; // ล้างบัฟเฟอร์เพื่อรอรับข้อมูลใหม่
    }

    while (nanoSerial.available()) {
        char c = nanoSerial.read();
        lastCharMs = millis(); // อัปเดตเวลาที่ได้รับตัวอักษรล่าสุด

        // --- Logic ตรวจสอบว่า Nano ยังทำงานอยู่ (Liveness Check) ---
        // แค่มีการส่งข้อมูลมา ก็ถือว่า Nano ยังอยู่
        lastValidNanoDataMs = lastCharMs;
        if (!nanoAvailable) {
            nanoAvailable = true;
            setRgbColor(0, 255, 0); // กลับมาเป็นสีเขียวเมื่อได้รับข้อมูลอีกครั้ง
            Serial.println("[NANO] Communication has resumed.");
        }
        // --- จบส่วน Liveness Check ---

        if (c == '\n') { // เมื่อเจอตัวขึ้นบรรทัดใหม่ แสดงว่าจบ 1 บรรทัด
            if (bufferPos > 0) {
                nanoBuffer[bufferPos] = '\0'; // ปิดท้ายสตริงให้สมบูรณ์

                // --- เริ่มการแยกและตรวจสอบข้อมูล ---
                char tempBuffer[256]; // ใช้บัฟเฟอร์ชั่วคราวสำหรับ strtok
                strcpy(tempBuffer, nanoBuffer);

                char* token = strtok(tempBuffer, ",");
                float values[6];
                int tokenCount = 0;

                while (token != NULL && tokenCount < 6) {
                    values[tokenCount++] = atof(token);
                    token = strtok(NULL, ",");
                }
                // --- จบการแยกข้อมูล ---

                // 3. ตรวจสอบ Format ข้อมูล: แยกข้อมูลออกมาได้ครบ 6 ค่าหรือไม่
                if (tokenCount == 6) {
                    // กรณีสำเร็จ: ข้อมูลถูกต้อง
                    currentPh = values[0];
                    currentEc = values[1];
                    currentWt = values[2];
                    currentTemp = values[3];
                    currentHumid = values[4];
                    currentLux = values[5];
                    // ถ้าต้องการดูข้อมูลที่ถูกต้องด้วย ให้ uncomment บรรทัดข้างล่าง
                    // Serial.printf("[NANO OK] ph=%.2f, ec=%.2f, wt=%.2f, temp=%.2f, humid=%.2f, lux=%.0f\n",
                    //               currentPh, currentEc, currentWt, currentTemp, currentHumid, currentLux);
                } else {
                    // กรณีล้มเหลว: ข้อมูลรูปแบบผิดพลาด
                    Serial.printf("[NANO ERROR] Malformed data. Expected 6 values, got %d. Raw data: \"%s\"\n", tokenCount, nanoBuffer);
                }
            }
            bufferPos = 0; // รีเซ็ตตำแหน่งบัฟเฟอร์เพื่อรอรับบรรทัดใหม่

        } else if (c != '\r' && c >= 32) { // รับตัวอักษรที่พิมพ์ได้เข้ามาในบัฟเฟอร์
            if (bufferPos < sizeof(nanoBuffer) - 1) {
                nanoBuffer[bufferPos++] = c;
            } else {
                // 2. ตรวจสอบ Buffer Overflow: ข้อมูลที่ส่งมายาวเกินไป
                Serial.printf("[NANO ERROR] Buffer overflow. Discarding received data.\n");
                bufferPos = 0; // ล้างบัฟเฟอร์ทิ้งทั้งหมด
            }
        }
    }
}



void updateFirebaseSensorData() {
  if (!Firebase.ready() || !signupOK) {
    tryRebeginFirebase("not ready in sensor update");
    return;
  }
  
  FirebaseJson json;
  json.set("temp", currentTemp);
  json.set("humid", currentHumid);
  json.set("wt", currentWt);
  json.set("lux", currentLux);
  json.set("ph", currentPh);
  json.set("ec", currentEc);
  
  String path = String("/") + String(Firebase_id) + "/sensor";
  if (!Firebase.RTDB.setJSON(&fbdo, path.c_str(), &json)) {
    String errorReason = fbdo.errorReason();
    Serial.printf("[ERROR] Firebase setJSON failed: %s\n", errorReason.c_str());
    if (errorReason.indexOf("token") >= 0 || errorReason.indexOf("auth") >= 0) {
      Firebase.refreshToken(&config);
    }
  }
}


void updateRemoteConfig() {
  if (!Firebase.ready() || !signupOK) {
    tryRebeginFirebase("not ready in remote config");
    return;
  }
  
  if (Firebase.RTDB.getBool(&fbdo, "/setting/sync/log_enabled")) {
    supabaseLogEnabled = fbdo.boolData();
  }

  if (supabaseLogEnabled) {
    if (Firebase.RTDB.getInt(&fbdo, "/setting/sync/log_interval_minutes")) {
      int minutes = fbdo.intData();
      if (minutes > 0) {
        supabaseLogIntervalMs = (unsigned long)minutes * 60000UL;
      }
    }
  }
}


void sendToSupabase() {
  HTTPClient http;
  http.setTimeout(8000);
  http.begin(SUPABASE_API_URL);
  http.addHeader("apikey", SUPABASE_API_KEY);
  http.addHeader("Authorization", String("Bearer ") + String(SUPABASE_API_KEY));
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Prefer", "return=minimal");
  
  char payload[320];
  snprintf(payload, sizeof(payload),
           "{\"floor\":%s,\"temp\":%.2f,\"humid\":%.2f,\"wt\":%.2f,\"lux\":%.0f,\"ph\":%.2f,\"ec\":%.2f}",
           Supabase_id, currentTemp, currentHumid, currentWt, currentLux, currentPh, currentEc);
  
  int httpCode = http.POST((uint8_t*)payload, strlen(payload));
  if (httpCode <= 0) {
    setRgbColor(255, 0, 0); // Red for connection error
    Serial.printf("[ERROR] Supabase connection failed: %s\n", http.errorToString(httpCode).c_str());
  } else if (httpCode != 201) {
    setRgbColor(255, 165, 0); // Orange for non-OK response
    Serial.printf("[ERROR] Supabase HTTP Error, code: %d\n", httpCode);
  }
  http.end();
}


bool pushRelayStatesToFirebase() {
  if (!Firebase.ready() || !signupOK) {
    tryRebeginFirebase("not ready in push relay states");
    return false;
  }
  
  FirebaseJson js;
  js.set("light", relayStates[0]);
  js.set("fan", relayStates[1]);
  js.set("pump", relayStates[2]);
  js.set("fertA", relayStates[3]);
  js.set("fertB", relayStates[4]);
  
  String pathStatus = String("/") + String(Firebase_id) + "/relay_status";
  return Firebase.RTDB.setJSON(&fbdo, pathStatus.c_str(), &js);
}


void updateRelayStatus() {
  if (!Firebase.ready() || !signupOK) {
    tryRebeginFirebase("not ready in relay status");
    return;
  }
  
  String pathMode = String("/") + String(Firebase_id) + "/relay_mode";
  if (Firebase.RTDB.getString(&fbdo, pathMode.c_str())) {
    relayMode = fbdo.stringData(); 
    relayMode.trim();
  }

  if (relayMode == "manual") {
    resetFertSM();
    String pathStatus = String("/") + String(Firebase_id) + "/relay_status";
    if (Firebase.RTDB.getJSON(&fbdo, pathStatus.c_str())) {
      DynamicJsonDocument doc(256);
      deserializeJson(doc, fbdo.payload().c_str());
      for (int i = 0; i < relayCount; i++) {
        bool newState = doc.containsKey(relayNames[i]) ? doc[relayNames[i]].as<bool>() : false;
        if (newState != relayStates[i]) {
          relayStates[i] = newState;
          digitalWrite(relayPins[i], newState ? HIGH : LOW);
        }
      }
    }
  } else if (relayMode == "auto") {
    String pathTime = String("/") + String(Firebase_id) + "/relay_time";
    if (Firebase.RTDB.getJSON(&fbdo, pathTime.c_str())) {
      deserializeJson(relayTimeDoc, fbdo.payload());
    }
    
    String nowTime = getCurrentTimeString();
    bool changed = false;
    
    // Light, Fan, Pump control logic
    const char* timedRelays[] = {"light", "fan", "pump"};
    for (int i=0; i < 3; i++) {
        if (relayTimeDoc.containsKey(timedRelays[i])) {
            JsonObject obj = relayTimeDoc[timedRelays[i]].as<JsonObject>();
            bool shouldOn = checkTwoPeriodsOn(nowTime, obj);
            if (relayStates[i] != shouldOn) {
                relayStates[i] = shouldOn; 
                digitalWrite(relayPins[i], shouldOn ? HIGH : LOW);
                changed = true;
            }
        }
    }
    
    // Fertilizer control logic
    bool beforeA = relayStates[3], beforeB = relayStates[4];
    bool withinFertPeriod = false;
    if (relayTimeDoc.containsKey("fertilizer")) {
      JsonObject fertObj = relayTimeDoc["fertilizer"].as<JsonObject>();
      withinFertPeriod = checkSinglePeriodOn(nowTime, fertObj);
    }
    runFertilizerAuto(withinFertPeriod);
    if (relayStates[3] != beforeA || relayStates[4] != beforeB) {
      changed = true;
    }
    
    if (changed) pushRelayStatesToFirebase();
  }
}


// --- NTP Time Sync ---
time_t getNtpTime() {
  IPAddress ntpServerIP;
  while (Udp.parsePacket() > 0) ;
  if (!WiFi.hostByName(ntpServerName, ntpServerIP)) {
    return 0;
  }
  
  const int NTP_PACKET_SIZE = 48;
  byte packetBuffer[NTP_PACKET_SIZE];
  memset(packetBuffer, 0, NTP_PACKET_SIZE);
  packetBuffer[0] = 0b11100011; packetBuffer[1] = 0; packetBuffer[2] = 6; packetBuffer[3] = 0xEC;
  packetBuffer[12] = 49; packetBuffer[13] = 0x4E; packetBuffer[14] = 49; packetBuffer[15] = 52;
  
  Udp.beginPacket(ntpServerIP, 123); 
  Udp.write(packetBuffer, NTP_PACKET_SIZE); 
  Udp.endPacket();
  
  uint32_t beginWait = millis();
  while (millis() - beginWait < 2500) {
    int size = Udp.parsePacket();
    if (size >= NTP_PACKET_SIZE) {
      Udp.read(packetBuffer, NTP_PACKET_SIZE);
      unsigned long highWord = word(packetBuffer[40], packetBuffer[41]);
      unsigned long lowWord = word(packetBuffer[42], packetBuffer[43]);
      unsigned long secsSince1900 = (highWord << 16) | lowWord;
      const unsigned long seventyYears = 2208988800UL;
      unsigned long epoch = secsSince1900 - seventyYears;
      return (time_t)(epoch + timeZone * 3600);
    }
    delay(10);
  }
  return 0;
}