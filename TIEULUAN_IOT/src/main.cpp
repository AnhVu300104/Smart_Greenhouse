#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>
#include <Preferences.h>
#include <nvs_flash.h>

// ════════════════════════════════════════════════════════════════
//  WIFI / MQTT CREDENTIALS
// ════════════════════════════════════════════════════════════════
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_HOST = "6c938488d68f432cb767b5bcddd90145.s1.eu.hivemq.cloud";
const int   MQTT_PORT = 8883;
const char* MQTT_USER = "daoanhvu123DAOANHVU123";
const char* MQTT_PASS = "daoanhvu123DAOANHVU123";
const char* MQTT_ID   = "esp32_daoanhvu_k46C"; 

// NTP
const char* NTP_SERVER   = "pool.ntp.org";
const long  GMT_OFFSET_S = 7 * 3600;
const int   DST_OFFSET_S = 0;
bool        g_ntpSynced  = false;

// ════════════════════════════════════════════════════════════════
//  PIN DEFINITIONS
// ════════════════════════════════════════════════════════════════
#define PIN_DHT_IN      4
#define PIN_DHT_OUT    15
#define PIN_LDR_IN     32
#define PIN_LDR_OUT    33
#define PIN_SOIL       34
#define PIN_WATER      35
#define PIN_WIND       36
#define PIN_PH         39
#define PIN_CO2_ADC    33   

#define PIN_RAIN       13
#define PIN_FLAME       0
#define PIN_PIR         5
#define PIN_BUZZER      1

#define I2C_SDA        21
#define I2C_SCL        22

#define PIN_R1         14
#define PIN_R2         25
#define PIN_R3         26
#define PIN_R4         27
#define PIN_R5         16
#define PIN_R6         17   
#define PIN_R8         18
#define PIN_R9         19
#define PIN_R10        23

#define PIN_SERVO_ROOF  2
#define PIN_SERVO_NET  12

// ════════════════════════════════════════════════════════════════
//  CONSTANTS & THRESHOLDS
// ════════════════════════════════════════════════════════════════
#define DHT_TYPE           DHT22
#define OLED_WIDTH         128
#define OLED_HEIGHT         64
#define OLED_ADDR         0x3C

#define INTERVAL_SENSOR   2000UL
#define INTERVAL_PUBLISH  1000UL // Tốc độ cập nhật UI siêu mượt (1 giây/lần)
#define INTERVAL_OLED     1000UL
#define INTERVAL_PAGE     4000UL
#define ALARM_DURATION    8000UL
#define DEBOUNCE_FLAME     50UL

#define THR_TEMP_FAN_ON      30.0f
#define THR_TEMP_FAN_OFF     28.0f
#define THR_TEMP_MIST_HOT    32.0f
#define THR_TEMP_MIST_COOL   30.0f
#define THR_TEMP_HEAT_ON     20.0f
#define THR_TEMP_HEAT_OFF    22.0f
#define THR_HUMID_MIST_ON    55.0f
#define THR_HUMID_MIST_OFF   60.0f
#define THR_SOIL_PUMP_ON     40.0f
#define THR_SOIL_PUMP_OFF    75.0f
#define THR_WATER_LOW        20.0f
#define THR_LIGHT_LED_ON   2500.0f
#define THR_LIGHT_LED_OFF  3000.0f
#define THR_LIGHT_NET_ON  10000.0f
#define THR_LIGHT_NET_OFF  8000.0f
#define THR_CO2_VALVE_ON    400.0f
#define THR_CO2_VALVE_OFF   700.0f
#define THR_CO2_ALARM      1500.0f
#define THR_CO2_FIRE       2000.0f
#define THR_WIND_ROOF_ON      8.0f
#define THR_WIND_ROOF_OFF     6.0f
#define THR_PH_LOW            6.0f
#define THR_PH_HIGH           7.5f
#define THR_TEMP_FIRE        50.0f

#define SERVO_OPEN            0
#define SERVO_CLOSE          90

#define ADC_SAMPLES          10

// Frozen sensor check
#define FROZEN_TIMEOUT    600000UL
#define FROZEN_EPS_TEMP      0.3f
#define FROZEN_EPS_HUMID     1.0f
#define FROZEN_EPS_LIGHT    50.0f
#define FROZEN_EPS_SOIL      1.0f
#define FROZEN_EPS_WATER     1.0f
#define FROZEN_EPS_PH        0.05f
#define FROZEN_EPS_CO2      10.0f
#define FROZEN_EPS_WIND      0.2f

// Runtimes & Cooldowns
#define RUNTIME_PUMP      300000UL
#define RUNTIME_FERT      120000UL
#define RUNTIME_MIST      180000UL
#define RUNTIME_BVTV      120000UL
#define RUNTIME_VALVE     300000UL
#define COOLDOWN_PUMP     300000UL
#define COOLDOWN_FERT     300000UL
#define COOLDOWN_MIST     300000UL
#define COOLDOWN_BVTV     600000UL
#define COOLDOWN_VALVE    300000UL

#define LED_LEDC_CH          0
#define LED_LEDC_FREQ        5000
#define LED_LEDC_RES         8

// MQTT Topics
#define T_SENSORS         "nhakinh/sensors/all"
#define T_RELAY_STATUS    "nhakinh/relay/status"
#define T_RUNTIME_STATUS  "nhakinh/system/runtime"
#define T_MODE            "nhakinh/control/mode"
#define T_CTRL_ROOF_PCT   "nhakinh/control/servo/roof/pct"
#define T_CTRL_NET_PCT    "nhakinh/control/servo/net/pct"
#define T_LED_BRIGHT      "nhakinh/control/led/brightness"
#define T_SYS_STATUS      "nhakinh/system/status"
#define T_ALERT           "nhakinh/alert"
#define T_SAFETY_WARN     "nhakinh/safety/warning"
#define T_EVENT_LOG       "nhakinh/log/event"
#define T_VOICE_ALERT     "nhakinh/voice_alert"

void sendEventLog(const char* type, const char* msg);

// Relay configs
const int RLY_PIN[11] = { 0, PIN_R1, PIN_R2, PIN_R3, PIN_R4, PIN_R5, PIN_R6, 0, PIN_R8, PIN_R9, PIN_R10 };
const char* RLY_NAME[11] = { "", "Quat", "Suoi", "BomN", "BomP", "Suong", "LED", "", "BVTV", "CO2", "Van" };
const unsigned long RLY_MAX_RUNTIME[11] = { 0, 0, 0, RUNTIME_PUMP, RUNTIME_FERT, RUNTIME_MIST, 0, 0, RUNTIME_BVTV, 0, RUNTIME_VALVE };
const unsigned long RLY_COOLDOWN[11] = { 0, 0, 0, COOLDOWN_PUMP, COOLDOWN_FERT, COOLDOWN_MIST, 0, 0, COOLDOWN_BVTV, 0, COOLDOWN_VALVE };

// ════════════════════════════════════════════════════════════════
//  STRUCTS & GLOBALS
// ════════════════════════════════════════════════════════════════
struct FrozenTracker {
  float         lastVal  = -9999.0f;
  unsigned long lastChg  = 0;
  bool          initDone = false;
};
FrozenTracker ftTempIn, ftHumidIn, ftTempOut, ftHumidOut, ftLightIn, ftLightOut, ftSoil, ftWater, ftPh, ftCo2, ftWind;

enum SysState { SYS_NORMAL, SYS_WARNING, SYS_FIRE };
SysState g_sysState = SYS_NORMAL;

struct SensorData {
  float tempIn = 26.0f, humidIn = 60.0f, tempOut = 28.0f, humidOut = 55.0f;
  float lightIn = 3500.0f, lightOut = 7000.0f, soil = 55.0f, water = 70.0f;
  float ph = 6.8f, co2 = 550.0f, wind = 2.0f;
  bool  rain = false, flame = false, pir = false;
  bool errDhtIn = false, errDhtOut = false, errLdrIn = false, errLdrOut = false;
  bool errSoil = false, errWater = false, errPh = false, errWind = false;
  bool frzTempIn = false, frzHumidIn = false, frzTempOut = false, frzHumidOut = false;
  bool frzLightIn = false, frzLightOut = false, frzSoil = false, frzWater = false;
  bool frzPh = false, frzCo2 = false, frzWind = false;
  float co2Prev = 550.0f;
  bool  co2Spike = false;
} sens;

unsigned long flameDebounceStart = 0;
bool flameRaw = false, flameConfirmed = false;

bool relayState[11] = {};
unsigned long relayOnTime[11] = {}, relayOffTime[11] = {};
bool relayTimedOut[11] = {};

int servoRoofPct = 0, servoNetPct = 0;
unsigned long lastServoRoofMove = 0, lastServoNetMove = 0;

int  g_ledBrightness = 0;
bool g_autoMode = false, g_wifiLostAuto = false;

enum AlarmType { ALARM_NONE, ALARM_FLAME, ALARM_CO2, ALARM_WATER, ALARM_PIR };
AlarmType g_alarm = ALARM_NONE;
unsigned long g_alarmStart = 0;
unsigned long lastVoiceAlertTs = 0;      
AlarmType lastVoiceAlarm = ALARM_NONE;

unsigned long tSensor = 0, tPublish = 0, tOled = 0, tPage = 0;
int oledPage = 0;

DHT dhtIn(PIN_DHT_IN, DHT_TYPE), dhtOut(PIN_DHT_OUT, DHT_TYPE);
WiFiClientSecure netClient;
PubSubClient mqtt(netClient);
Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
Servo servoRoof, servoNet;
Preferences prefs;

// ════════════════════════════════════════════════════════════════
//  HELPER FUNCTIONS
// ════════════════════════════════════════════════════════════════
void initNTP() {
  configTime(GMT_OFFSET_S, DST_OFFSET_S, NTP_SERVER);
  struct tm ti;
  unsigned long t0 = millis();
  while (!getLocalTime(&ti) && millis() - t0 < 5000) delay(200);
  g_ntpSynced = getLocalTime(&ti);
}

String getNTPTimeStr() {
  struct tm ti; if (!getLocalTime(&ti)) return "--:--:--";
  char buf[10]; snprintf(buf, sizeof(buf), "%02d:%02d:%02d", ti.tm_hour, ti.tm_min, ti.tm_sec);
  return String(buf);
}

String getNTPTimestamp() {
  struct tm ti; if (!getLocalTime(&ti)) return "1970-01-01T00:00:00+07:00";
  char buf[30]; snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02d+07:00", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday, ti.tm_hour, ti.tm_min, ti.tm_sec);
  return String(buf);
}

int readADC_avg(int pin) {
  long sum = 0; for (int i = 0; i < ADC_SAMPLES; i++) { sum += analogRead(pin); delay(1); }
  return (int)(sum / ADC_SAMPLES);
}
bool isADCFault(int raw) { return (raw <= 10 || raw >= 4085); }
float mapF(float x, float a, float b, float c, float d) { return constrain((x - a) * (d - c) / (b - a) + c, c, d); }

bool checkFrozen(FrozenTracker& ft, float newVal, float eps) {
  if (!ft.initDone) { ft.lastVal = newVal; ft.lastChg = millis(); ft.initDone = true; return false; }
  if (fabsf(newVal - ft.lastVal) > eps) { ft.lastVal = newVal; ft.lastChg = millis(); return false; }
  return (millis() - ft.lastChg > FROZEN_TIMEOUT);
}

void initPrefs() {
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) { nvs_flash_erase(); nvs_flash_init(); }
}
void savePrefs() {
  if (!prefs.begin("nk", false)) return;
  prefs.putBool("auto", g_autoMode); prefs.putInt("roofPct", servoRoofPct); prefs.putInt("netPct", servoNetPct); prefs.putInt("ledBrt", g_ledBrightness);
  prefs.end();
}
void loadPrefs() {
  if (!prefs.begin("nk", false)) return;
  g_autoMode = prefs.getBool("auto", false); servoRoofPct = prefs.getInt("roofPct", 0); servoNetPct = prefs.getInt("netPct", 0); g_ledBrightness = prefs.getInt("ledBrt", 0);
  prefs.end();
}

// ════════════════════════════════════════════════════════════════
//  ACTUATORS (LED, SERVO, RELAY)
// ════════════════════════════════════════════════════════════════
void initLED() { ledcSetup(LED_LEDC_CH, LED_LEDC_FREQ, LED_LEDC_RES); ledcAttachPin(PIN_R6, LED_LEDC_CH); }
void setLED(int pct) {
  pct = constrain(pct, 0, 100); g_ledBrightness = pct; relayState[6] = (pct > 0);
  ledcWrite(LED_LEDC_CH, map(pct, 0, 100, 0, 255));
}

int pctToAngle(int pct) { return map(constrain(pct, 0, 100), 0, 100, SERVO_OPEN, SERVO_CLOSE); }

void applyServoRoof(int pct, bool force = false) {
  pct = constrain(pct, 0, 100);
  if (!force && pct == servoRoofPct) return;
  servoRoofPct = pct; servoRoof.write(pctToAngle(pct)); lastServoRoofMove = millis();
}
void applyServoNet(int pct, bool force = false) {
  pct = constrain(pct, 0, 100);
  if (!force && pct == servoNetPct) return;
  servoNetPct = pct; servoNet.write(pctToAngle(pct)); lastServoNetMove = millis();
}

bool canTurnOn(int n) {
  if (!relayTimedOut[n]) return true;
  if (RLY_COOLDOWN[n] == 0) { relayTimedOut[n] = false; return true; }
  if (millis() - relayOffTime[n] > RLY_COOLDOWN[n]) { relayTimedOut[n] = false; return true; }
  return false;
}

void setRelayRaw(int n, bool on) {
  if (n < 1 || n > 10 || n == 7) return;
  if (n == 6) { on ? setLED(g_ledBrightness > 0 ? g_ledBrightness : 80) : setLED(0); return; }
  if (on && !relayState[n]) relayOnTime[n] = millis();
  if (!on && relayState[n]) relayOffTime[n] = millis();
  relayState[n] = on;
  if (RLY_PIN[n]) digitalWrite(RLY_PIN[n], on ? HIGH : LOW);
}

bool setRelay(int n, bool on) {
  if (n < 1 || n > 10 || n == 7) return false;
  if (n == 6) { on ? setLED(g_ledBrightness > 0 ? g_ledBrightness : 80) : setLED(0); return true; }
  if (on && !canTurnOn(n)) return false; 
  
  if (n == 1 && on && relayState[2]) setRelayRaw(2, false);
  if (n == 2 && on && relayState[1]) setRelayRaw(1, false);
  setRelayRaw(n, on);
  return true;
}

void allRelaysOff() {
  for (int n = 1; n <= 10; n++) {
    if (n == 7) continue;
    if (n == 6) { setLED(0); continue; }
    setRelayRaw(n, false); relayOffTime[n] = millis();
  }
}
void lockWaterDevices() { setRelayRaw(3, false); setRelayRaw(4, false); setRelayRaw(5, false); setRelayRaw(8, false); setRelayRaw(10, false); }

void checkRuntimeLimits() {
  unsigned long now = millis();
  for (int n = 1; n <= 10; n++) {
    if (n == 6 || n == 7 || !relayState[n] || RLY_MAX_RUNTIME[n] == 0) continue;
    if (now - relayOnTime[n] > RLY_MAX_RUNTIME[n]) {
      setRelayRaw(n, false); relayTimedOut[n] = true; relayOffTime[n] = millis();
    }
  }
}

// ════════════════════════════════════════════════════════════════
//  SYSTEM LOGIC & MQTT
// ════════════════════════════════════════════════════════════════
void buzzerOn(bool on) { digitalWrite(PIN_BUZZER, on ? HIGH : LOW); }
void buzzerBeep(int times, int ms = 80) {
  for (int i = 0; i < times; i++) { digitalWrite(PIN_BUZZER, HIGH); delay(ms); digitalWrite(PIN_BUZZER, LOW); delay(ms); }
}

void sendEventLog(const char* type, const char* msg) {
  if (!mqtt.connected()) return;
  StaticJsonDocument<400> doc;
  doc["ts"] = getNTPTimestamp(); doc["type"] = type; doc["msg"] = msg;
  char buf[400]; serializeJson(doc, buf); mqtt.publish(T_EVENT_LOG, buf, false);
}

bool isFireDetected() {
  if (flameConfirmed) return true;
  if (!sens.errDhtIn && sens.tempIn > THR_TEMP_FIRE) return true;
  if (sens.co2Spike && sens.co2 > THR_CO2_FIRE) return true;
  return false;
}

void handleFireMode() {
  // Mở mái và mở lưới hoàn toàn
  applyServoRoof(0, true); 
  applyServoNet(0, true);
  
  // Tắt tất cả các thiết bị không liên quan
  setRelayRaw(1, false); // Quạt
  setRelayRaw(2, false); // Sưởi
  setRelayRaw(4, false); // Bơm phân
  setLED(0);             // Tắt LED
  setRelayRaw(8, false); // BVTV
  setRelayRaw(9, false); // CO2

  // Bật thiết bị chữa cháy nếu đủ nước
  bool hasEnoughWater = (!sens.errWater && sens.water >= THR_WATER_LOW);
  if (hasEnoughWater) {
    setRelayRaw(3, true);  // Bơm nước
    setRelayRaw(5, true);  // Phun sương
    setRelayRaw(10, true); // BẬT VAN CHIA VÙNG
  } else {
    setRelayRaw(3, false);
    setRelayRaw(5, false);
    setRelayRaw(10, false); // Tắt van nếu không đủ nước
  }
}

void publishRelayStatus(); 

void onMqttMessage(char* topic, byte* payload, unsigned int len) {
  String t = topic, v = "";
  for (unsigned int i = 0; i < len; i++) v += (char)payload[i];
  v.trim();

  if (t == T_MODE) {
    bool prev = g_autoMode; g_autoMode = (v == "1"); g_wifiLostAuto = false;
    if (prev != g_autoMode) { savePrefs(); }
    publishRelayStatus();
    return;
  }

  // Nếu đang AUTO hoặc đang BÁO CHÁY, chặn TOÀN BỘ lệnh điều khiển thủ công và lịch hẹn
  if (g_autoMode || g_sysState == SYS_FIRE) return;

  if (t == T_LED_BRIGHT) {
    int pct = constrain(v.toInt(), 0, 100); 
    setLED(pct); 
    publishRelayStatus();
    return;
  }

  if (t.startsWith("nhakinh/control/relay")) {
    int n = t.substring(21).toInt();
    if (n >= 1 && n <= 10 && n != 7) {
      bool s = (v == "1");
      setRelay(n, s); 
      publishRelayStatus(); 
    }
    return;
  }

  // Servo Control
  if (t == T_CTRL_ROOF_PCT) {
    applyServoRoof(constrain(v.toInt(), 0, 100), true); 
    savePrefs(); publishRelayStatus();
  }
  else if (t == T_CTRL_NET_PCT) {
    applyServoNet(constrain(v.toInt(), 0, 100), true); 
    savePrefs(); publishRelayStatus();
  }
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA); WiFi.begin(WIFI_SSID, WIFI_PASS);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(500);
  if (WiFi.status() == WL_CONNECTED && !g_ntpSynced) initNTP();
}

void handleWifiLoss() {
  static bool wasConn = false; bool nowConn = (WiFi.status() == WL_CONNECTED);
  if (wasConn && !nowConn) { if (!g_autoMode) { g_autoMode = true; g_wifiLostAuto = true; } }
  if (!wasConn && nowConn) { if (g_wifiLostAuto) { loadPrefs(); g_wifiLostAuto = false; } if (!g_ntpSynced) initNTP(); }
  wasConn = nowConn;
}

void connectMQTT() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  netClient.setInsecure(); 
  
  mqtt.setServer(MQTT_HOST, MQTT_PORT); 
  mqtt.setCallback(onMqttMessage); 
  mqtt.setBufferSize(2500); 
  mqtt.setKeepAlive(60);

  int tries = 0;
  while (!mqtt.connected() && tries < 5) {
    Serial.print("Dang ket noi toi HiveMQ... ");
    if (mqtt.connect(MQTT_ID, MQTT_USER, MQTT_PASS, T_SYS_STATUS, 0, true, "offline")) {
      Serial.println("THANH CONG!");
      for (int n = 1; n <= 10; n++) { char s[42]; snprintf(s, sizeof(s), "nhakinh/control/relay%d", n); mqtt.subscribe(s); }
      mqtt.subscribe(T_MODE); mqtt.subscribe(T_CTRL_ROOF_PCT); mqtt.subscribe(T_CTRL_NET_PCT); mqtt.subscribe(T_LED_BRIGHT);
      mqtt.publish(T_SYS_STATUS, "online", true);
    } else {
      Serial.print("THAT BAI. Ma loi = ");
      Serial.println(mqtt.state());
      delay(2000); 
      tries++;
    }
  }
}

// ════════════════════════════════════════════════════════════════
//  MAIN SENSING & AUTO LOOP
// ════════════════════════════════════════════════════════════════
void readSensors() {
  float tIn = dhtIn.readTemperature(), hIn = dhtIn.readHumidity();
  if (isnan(tIn) || isnan(hIn) || tIn < -10 || tIn > 80 || hIn < 0 || hIn > 100) sens.errDhtIn = true;
  else { sens.tempIn = tIn; sens.humidIn = hIn; sens.errDhtIn = false; sens.frzTempIn = checkFrozen(ftTempIn, tIn, FROZEN_EPS_TEMP); sens.frzHumidIn = checkFrozen(ftHumidIn, hIn, FROZEN_EPS_HUMID); }

  float tOut = dhtOut.readTemperature(), hOut = dhtOut.readHumidity();
  if (isnan(tOut) || isnan(hOut) || tOut < -10 || tOut > 80 || hOut < 0 || hOut > 100) sens.errDhtOut = true;
  else { sens.tempOut = tOut; sens.humidOut = hOut; sens.errDhtOut = false; sens.frzTempOut = checkFrozen(ftTempOut, tOut, FROZEN_EPS_TEMP); sens.frzHumidOut = checkFrozen(ftHumidOut, hOut, FROZEN_EPS_HUMID); }

  int rLIn = readADC_avg(PIN_LDR_IN);
  if (isADCFault(rLIn)) sens.errLdrIn = true; else { sens.lightIn = mapF(rLIn, 0, 4095, 0, 15000); sens.errLdrIn = false; sens.frzLightIn = checkFrozen(ftLightIn, sens.lightIn, FROZEN_EPS_LIGHT); }

  int rLOut = readADC_avg(PIN_LDR_OUT);
  if (isADCFault(rLOut)) sens.errLdrOut = true; else { sens.lightOut = mapF(rLOut, 0, 4095, 0, 20000); sens.errLdrOut = false; sens.frzLightOut = checkFrozen(ftLightOut, sens.lightOut, FROZEN_EPS_LIGHT); }

  int rCo2 = readADC_avg(PIN_CO2_ADC);
  if (rCo2 > 10 && rCo2 < 4085) { float nC = mapF(rCo2, 0, 4095, 300, 2000); sens.co2Spike = (nC - sens.co2Prev > 300.0f); sens.co2Prev = sens.co2; sens.co2 = nC; sens.frzCo2 = checkFrozen(ftCo2, nC, FROZEN_EPS_CO2); }

  int rSoil = readADC_avg(PIN_SOIL);
  if (isADCFault(rSoil)) sens.errSoil = true; else { sens.soil = mapF(4095 - rSoil, 0, 4095, 0, 100); sens.errSoil = false; sens.frzSoil = checkFrozen(ftSoil, sens.soil, FROZEN_EPS_SOIL); }

  int rWater = readADC_avg(PIN_WATER);
  if (isADCFault(rWater)) sens.errWater = true; else { sens.water = mapF(rWater, 0, 4095, 0, 100); sens.errWater = false; sens.frzWater = checkFrozen(ftWater, sens.water, FROZEN_EPS_WATER); }

  int rWind = readADC_avg(PIN_WIND);
  if (isADCFault(rWind)) sens.errWind = true; else { sens.wind = mapF(rWind, 0, 4095, 0, 15); sens.errWind = false; sens.frzWind = checkFrozen(ftWind, sens.wind, FROZEN_EPS_WIND); }

  int rPh = readADC_avg(PIN_PH);
  if (isADCFault(rPh)) sens.errPh = true; else { sens.ph = mapF(rPh, 0, 4095, 4.0f, 9.0f); sens.errPh = false; sens.frzPh = checkFrozen(ftPh, sens.ph, FROZEN_EPS_PH); }

  sens.rain = (digitalRead(PIN_RAIN) == LOW);
  bool rawF = (digitalRead(PIN_FLAME) == LOW);
  if (rawF != flameRaw) { flameRaw = rawF; flameDebounceStart = millis(); }
  if (millis() - flameDebounceStart >= DEBOUNCE_FLAME) flameConfirmed = flameRaw;
  sens.flame = flameConfirmed;
  sens.pir = (digitalRead(PIN_PIR) == HIGH);

  if (sens.frzTempIn || sens.frzHumidIn) sens.errDhtIn = true;
  if (sens.frzLightIn) sens.errLdrIn = true;
  if (sens.frzSoil) sens.errSoil = true;
  if (sens.frzWater) sens.errWater = true;
  if (sens.frzPh) sens.errPh = true;
  if (sens.frzWind) sens.errWind = true;
}

void updateSysState() {
  SysState oldState = g_sysState; // Lưu trạng thái trước đó

  if (isFireDetected()) g_sysState = SYS_FIRE;
  else if (sens.co2 > THR_CO2_ALARM || (sens.errWater || sens.water < THR_WATER_LOW) || sens.pir) g_sysState = SYS_WARNING;
  else g_sysState = SYS_NORMAL;

  // Nếu hệ thống VỪA HẾT CHÁY (Chuyển trạng thái từ FIRE sang Normal/Warning)
  if (oldState == SYS_FIRE && g_sysState != SYS_FIRE) {
    allRelaysOff();           // Tắt toàn bộ relay (Bơm, quạt, sưởi, led, van,...)
    applyServoRoof(0, true);  // Trả mái về vị trí ban đầu
    applyServoNet(0, true);   // Trả lưới về vị trí ban đầu
    g_alarm = ALARM_NONE;     // Tắt còi báo động
    buzzerOn(false);
    
    sendEventLog("SYSTEM", "Da het chay, he thong tat cac thiet bi de khoi phuc.");
    // Ngay sau hàm này, runAutoLogic() sẽ kích hoạt nếu đang ở AUTO để bật lại những gì cần thiết
  }
}

void checkAlarms() {
  AlarmType cur = ALARM_NONE;
  if (sens.flame || g_sysState == SYS_FIRE) cur = ALARM_FLAME;
  else if (sens.co2 > THR_CO2_ALARM) cur = ALARM_CO2;
  else if (sens.errWater || sens.water < THR_WATER_LOW) cur = ALARM_WATER;
  else if (sens.pir) cur = ALARM_PIR;

  if (cur != ALARM_NONE && g_alarm == ALARM_NONE) {
    g_alarm = cur; g_alarmStart = millis();
    if (mqtt.connected()) {
      const char* am = cur == ALARM_FLAME ? "KHAN CAP: LUA / CHAY!" : cur == ALARM_CO2 ? "CANH BAO: CO2 cao!" : cur == ALARM_WATER ? "CANH BAO: Muc nuoc THAP!" : "CANH BAO: Phat hien xam nhap!";
      mqtt.publish(T_ALERT, am, false); sendEventLog("ALARM", am);
    }
  }

  if (cur != ALARM_NONE) {
    if (cur != lastVoiceAlarm || millis() - lastVoiceAlertTs > 15000UL) {
      const char* voiceMsg = "";
      if (cur == ALARM_FLAME) voiceMsg = "Cảnh báo khẩn cấp, phát hiện có cháy!";
      else if (cur == ALARM_CO2) voiceMsg = "Cảnh báo, nồng độ CO2 vượt ngưỡng an toàn!";
      else if (cur == ALARM_WATER) voiceMsg = "Cảnh báo, mực nước bồn chứa quá thấp!";
      else if (cur == ALARM_PIR) voiceMsg = "Cảnh báo an ninh, có người đột nhập vào khu vực!";

      if (mqtt.connected()) mqtt.publish(T_VOICE_ALERT, voiceMsg, false);
      lastVoiceAlarm = cur;
      lastVoiceAlertTs = millis();
    }
  } else {
    lastVoiceAlarm = ALARM_NONE; 
  }

  if (g_alarm != ALARM_NONE) {
    unsigned long dt = millis() - g_alarmStart;
    if (dt >= ALARM_DURATION) { if (cur == ALARM_NONE) { g_alarm = ALARM_NONE; buzzerOn(false); return; } else g_alarmStart = millis(); }
    switch (g_alarm) {
      case ALARM_FLAME: buzzerOn((dt % 200) < 150); break;
      case ALARM_CO2: buzzerOn((dt % 400) < 200); break;
      case ALARM_WATER: buzzerOn((dt % 1000) < 200); break;
      case ALARM_PIR: buzzerOn((dt % 600) < 150); break;
      default: buzzerOn(false);
    }
  }
}

void runAutoLogic() {
  // Ưu tiên cao nhất: Báo cháy (Sẽ ép chạy bất kể AUTO hay MANUAL)
  if (g_sysState == SYS_FIRE) { handleFireMode(); return; }

  // BẢO VỆ MÁI KHI MƯA (Ép chạy bất kể AUTO hay MANUAL)
  static bool wasRaining = false;
  if (sens.rain) {
    if (!wasRaining) {
      sendEventLog("SAFETY", "Troi mua! He thong tu dong dong mai de bao ve.");
      wasRaining = true;
    }
    applyServoRoof(100); // 100% = Đóng kín mái
  } else {
    if (wasRaining) {
      sendEventLog("SAFETY", "Da tanh mua. Tra lai quyen dieu khien mai.");
      wasRaining = false;
    }
  }

  // Nếu không cháy và chế độ MANUAL đang bật thì thoát vòng lặp tự động
  if (!g_autoMode) return;

  bool waterDanger = sens.errWater || sens.frzWater || (sens.water < THR_WATER_LOW);
  if (waterDanger) lockWaterDevices();

  if (!sens.errDhtIn) {
    if (sens.tempIn > THR_TEMP_FAN_ON && !relayState[1]) setRelay(1, true);
    else if (sens.tempIn < THR_TEMP_FAN_OFF && relayState[1]) setRelay(1, false);

    if (!relayState[1]) {
      if (sens.tempIn < THR_TEMP_HEAT_ON && !relayState[2]) setRelay(2, true);
      else if (sens.tempIn > THR_TEMP_HEAT_OFF && relayState[2]) setRelay(2, false);
    } else setRelay(2, false);

    if (!waterDanger) {
      bool needMist = relayState[5] ? !((sens.tempIn < THR_TEMP_MIST_COOL) && (sens.humidIn > THR_HUMID_MIST_OFF)) : ((sens.tempIn > THR_TEMP_MIST_HOT) || (sens.humidIn < THR_HUMID_MIST_ON));
      setRelay(5, needMist);
    }
  }

  if (!waterDanger && !sens.errSoil && !sens.frzSoil) {
    if (sens.soil < THR_SOIL_PUMP_ON && !relayState[3]) setRelay(3, true);
    else if (sens.soil > THR_SOIL_PUMP_OFF && relayState[3]) setRelay(3, false);
    setRelay(10, relayState[3]);
  } else { setRelay(3, false); setRelay(10, false); }

  if (!sens.errLdrIn && !sens.frzLightIn) {
    if (sens.lightIn < THR_LIGHT_LED_ON && !relayState[6]) setLED(100);
    else if (sens.lightIn > THR_LIGHT_LED_OFF && relayState[6]) setLED(0);
    else if (relayState[6]) {
      int pct = (int)mapF(sens.lightIn, 0, THR_LIGHT_LED_ON, 100, 30);
      if (abs(pct - g_ledBrightness) >= 5) setLED(pct);
    }
  }

  if (sens.co2 < THR_CO2_VALVE_ON && !relayState[9]) setRelay(9, true);
  else if (sens.co2 > THR_CO2_VALVE_OFF && relayState[9]) setRelay(9, false);

  if (!sens.errPh && !sens.frzPh && !waterDanger) setRelay(4, (sens.ph < THR_PH_LOW || sens.ph > THR_PH_HIGH));
  else setRelay(4, false);

  // Điều khiển mái theo gió (Chỉ hoạt động tự động khi KHÔNG CÓ MƯA)
  if (!sens.rain) {
    int roofPct = servoRoofPct;
    if (!sens.errWind && !sens.frzWind) {
      if (sens.wind >= THR_WIND_ROOF_ON) roofPct = (int)mapF(sens.wind, THR_WIND_ROOF_ON, 15.0f, 70, 100);
      else if (sens.wind < THR_WIND_ROOF_OFF) roofPct = 0;
    }
    applyServoRoof(roofPct);
  }

  int netPct = servoNetPct;
  if (!sens.errLdrOut && !sens.frzLightOut) {
    if (sens.lightOut > THR_LIGHT_NET_ON) netPct = 100;
    else if (sens.lightOut < THR_LIGHT_NET_OFF) netPct = 0;
    else netPct = (int)mapF(sens.lightOut, THR_LIGHT_NET_OFF, THR_LIGHT_NET_ON, 0, 100);
  }
  applyServoNet(netPct);
}

// ════════════════════════════════════════════════════════════════
//  PUBLISH JSON
// ════════════════════════════════════════════════════════════════
void publishRelayStatus() {
  if (!mqtt.connected()) return;
  StaticJsonDocument<800> doc;
  for (int n = 1; n <= 10; n++) { if (n == 7) continue; char k[8]; snprintf(k, sizeof(k), "relay%d", n); doc[k] = relayState[n] ? 1 : 0; }
  doc["led_brightness"] = g_ledBrightness; doc["servo_roof_pct"] = servoRoofPct; doc["servo_net_pct"] = servoNetPct;
  doc["mode"] = g_wifiLostAuto ? "AUTO_FALLBACK" : (g_autoMode ? "AUTO" : "MANUAL");
  doc["state"] = g_sysState == SYS_FIRE ? "FIRE" : (g_sysState == SYS_WARNING ? "WARNING" : "NORMAL");
  char buf[800]; serializeJson(doc, buf); mqtt.publish(T_RELAY_STATUS, buf, false);
}

void publishRuntimeStatus() {
  if (!mqtt.connected()) return;
  StaticJsonDocument<600> doc; unsigned long now = millis(); const int rL[] = {3, 4, 5, 8, 10};
  for (int ri = 0; ri < 5; ri++) {
    int n = rL[ri]; char kR[12], kM[12], kT[12], kCD[16];
    snprintf(kR, sizeof(kR), "r%d_run_s", n); snprintf(kM, sizeof(kM), "r%d_max_s", n); snprintf(kT, sizeof(kT), "r%d_timeout", n); snprintf(kCD, sizeof(kCD), "r%d_cd_s", n);
    doc[kR] = relayState[n] ? (int)((now - relayOnTime[n]) / 1000) : 0; doc[kM] = (int)(RLY_MAX_RUNTIME[n] / 1000); doc[kT] = relayTimedOut[n] ? 1 : 0;
    if (relayTimedOut[n]) { unsigned long elapsed = now - relayOffTime[n]; doc[kCD] = (elapsed < RLY_COOLDOWN[n]) ? (RLY_COOLDOWN[n] - elapsed) / 1000 : 0; }
    else doc[kCD] = 0;
  }
  char buf[600]; serializeJson(doc, buf); mqtt.publish(T_RUNTIME_STATUS, buf, false);
}

void publishSensors() {
  if (!mqtt.connected()) return;
  DynamicJsonDocument doc(2048); 

  doc["temp_in"] = roundf(sens.tempIn * 10) / 10; doc["humid_in"] = roundf(sens.humidIn * 10) / 10;
  doc["temp_out"] = roundf(sens.tempOut * 10) / 10; doc["humid_out"] = roundf(sens.humidOut * 10) / 10;
  doc["light_in"] = roundf(sens.lightIn); doc["light_out"] = roundf(sens.lightOut);
  doc["soil"] = roundf(sens.soil * 10) / 10; doc["water"] = roundf(sens.water * 10) / 10;
  doc["ph"] = roundf(sens.ph * 100) / 100; doc["co2"] = roundf(sens.co2); doc["wind"] = roundf(sens.wind * 10) / 10;
  
  doc["rain"] = sens.rain ? "1" : "0"; doc["flame"] = sens.flame ? "1" : "0"; doc["pir"] = sens.pir ? "1" : "0";
  doc["co2_spike"] = sens.co2Spike ? 1 : 0;
  
  doc["err_dht_in"] = (sens.errDhtIn || sens.frzTempIn || sens.frzHumidIn) ? 1 : 0;
  doc["err_dht_out"] = (sens.errDhtOut || sens.frzTempOut || sens.frzHumidOut) ? 1 : 0;
  doc["err_ldr_in"] = (sens.errLdrIn || sens.frzLightIn) ? 1 : 0; doc["err_ldr_out"] = (sens.errLdrOut || sens.frzLightOut) ? 1 : 0;
  doc["err_soil"] = (sens.errSoil || sens.frzSoil) ? 1 : 0; doc["err_water"] = (sens.errWater || sens.frzWater) ? 1 : 0;
  doc["err_ph"] = (sens.errPh || sens.frzPh) ? 1 : 0; doc["err_wind"] = (sens.errWind || sens.frzWind) ? 1 : 0;
  doc["err_co2"] = sens.frzCo2 ? 1 : 0;

  doc["mode"] = g_wifiLostAuto ? "AUTO_FALLBACK" : (g_autoMode ? "AUTO" : "MANUAL");
  doc["state"] = g_sysState == SYS_FIRE ? "FIRE" : (g_sysState == SYS_WARNING ? "WARNING" : "NORMAL");
  doc["servo_roof_pct"] = servoRoofPct; doc["servo_net_pct"] = servoNetPct; doc["led_brightness"] = g_ledBrightness;

  for (int n = 1; n <= 10; n++) { if (n == 7) continue; char k[8]; snprintf(k, sizeof(k), "relay%d", n); doc[k] = relayState[n] ? 1 : 0; }
  doc["ts"] = getNTPTimestamp(); doc["ntp_ok"] = g_ntpSynced ? 1 : 0; doc["uptime_s"] = (int)(millis() / 1000);

  char buf[2048]; serializeJson(doc, buf); mqtt.publish(T_SENSORS, buf, false);
  publishRelayStatus(); publishRuntimeStatus();
}

// ════════════════════════════════════════════════════════════════
//  OLED DISPLAY
// ════════════════════════════════════════════════════════════════
void drawStateBar() {
  if (g_sysState == SYS_FIRE) {
    oled.fillRect(0, 0, 128, 9, SSD1306_WHITE); oled.setTextColor(SSD1306_BLACK); oled.setCursor(2, 1);
    oled.print((millis() / 300) % 2 == 0 ? "!! CHAY - KHAN CAP !!" : "   ** FIRE MODE ** "); oled.setTextColor(SSD1306_WHITE);
  } else if (g_sysState == SYS_WARNING) {
    oled.fillRect(0, 0, 128, 9, SSD1306_WHITE); oled.setTextColor(SSD1306_BLACK); oled.setCursor(2, 1); oled.print("CANH BAO - WARNING  "); oled.setTextColor(SSD1306_WHITE);
  } else {
    oled.setCursor(0, 0); oled.print(getNTPTimeStr()); oled.setCursor(68, 0); oled.print(g_wifiLostAuto ? "[FALLBK]" : g_autoMode ? "[AUTO]  " : "[MANUAL]");
  }
  oled.drawLine(0, 9, 127, 9, SSD1306_WHITE);
}

void updateOLED() {
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  if (millis() - tPage > INTERVAL_PAGE) { oledPage = (oledPage + 1) % 5; tPage = millis(); }
  drawStateBar();

  if (oledPage == 0) {
    oled.setCursor(0, 12); sens.errDhtIn ? oled.print("TRONG: LOI DHT!") : oled.printf("T:%.1fC H:%.0f%%", sens.tempIn, sens.humidIn);
    oled.setCursor(0, 22); sens.errDhtOut ? oled.print("NGOAI: LOI DHT!") : oled.printf("N:%.1fC H:%.0f%%", sens.tempOut, sens.humidOut);
    oled.setCursor(0, 32); sens.errLdrIn ? oled.print("Lux-In:LOI!") : oled.printf("Lux-In:%.0f lux", sens.lightIn);
    oled.setCursor(0, 42); oled.printf("CO2:%.0fppm%s", sens.co2, sens.co2 > THR_CO2_ALARM ? "!" : "");
    oled.setCursor(0, 52); oled.printf("Gio:%.1fm/s %s", sens.wind, sens.rain ? "MUA" : "KHO");
  } else if (oledPage == 1) {
    oled.setCursor(0, 12); sens.errSoil ? oled.print(sens.frzSoil ? "Dat:TREO!" : "Dat:LOI!") : oled.printf("Dat:%.1f%%", sens.soil);
    oled.setCursor(0, 22); sens.errWater ? oled.print(sens.frzWater ? "Nuoc:TREO!" : "Nuoc:LOI!") : oled.printf("Nuoc:%.1f%%%s", sens.water, sens.water < THR_WATER_LOW ? " THAP!" : "");
    oled.setCursor(0, 32); sens.errPh ? oled.print(sens.frzPh ? "pH:TREO!" : "pH:LOI!") : oled.printf("pH:%.2f %s", sens.ph, (sens.ph < THR_PH_LOW || sens.ph > THR_PH_HIGH) ? "LECH!" : "OK");
    oled.setCursor(0, 42); oled.printf("Lua:%s PIR:%s", sens.flame ? "CO!" : "KG", sens.pir ? "CO!" : "KG");
    oled.setCursor(0, 52); oled.printf("Mai:%d%% Luoi:%d%%", servoRoofPct, servoNetPct);
  } else if (oledPage == 2) {
    oled.setCursor(0, 11); oled.print("=== RELAY STATUS ===");
    oled.setCursor(0, 21); oled.printf("R1:%s R2:%s R3:%s%s", relayState[1] ? "ON" : "--", relayState[2] ? "ON" : "--", relayState[3] ? "ON" : "--", relayTimedOut[3] ? "*" : "");
    oled.setCursor(0, 30); oled.printf("R4:%s%s R5:%s%s", relayState[4] ? "ON" : "--", relayTimedOut[4] ? "*" : "", relayState[5] ? "ON" : "--", relayTimedOut[5] ? "*" : "");
    oled.setCursor(0, 39); oled.printf("R8:%s%s R9:%s R10:%s%s", relayState[8] ? "ON" : "--", relayTimedOut[8] ? "*" : "", relayState[9] ? "ON" : "--", relayState[10] ? "ON" : "--", relayTimedOut[10] ? "*" : "");
    oled.setCursor(0, 48); oled.printf("LED:%3d%%  RSSI:%ddBm", g_ledBrightness, WiFi.RSSI());
    oled.setCursor(0, 57); oled.printf("STATE:%s", g_sysState == SYS_FIRE ? "FIRE" : g_sysState == SYS_WARNING ? "WARN" : "NORM");
  } else if (oledPage == 3) {
    oled.setCursor(0, 11); oled.print("=== RUNTIME =======");
    unsigned long now2 = millis(); int row = 21; const int rL[] = {3, 4, 5, 8, 10};
    for (int ri = 0; ri < 5; ri++) {
      int n = rL[ri]; oled.setCursor(0, row);
      if (relayTimedOut[n]) { unsigned long elapsed = now2 - relayOffTime[n]; oled.printf("R%d CD:%us", n, (unsigned int)((elapsed < RLY_COOLDOWN[n]) ? (RLY_COOLDOWN[n] - elapsed) / 1000 : 0)); }
      else if (relayState[n]) { oled.printf("R%d %us/%us", n, (unsigned int)((now2 - relayOnTime[n]) / 1000), (unsigned int)(RLY_MAX_RUNTIME[n] / 1000)); }
      else { oled.printf("R%d --", n); }
      row += 9;
    }
  } else {
    oled.setCursor(0, 11); oled.print("=== SYSTEM INFO ===="); int row = 21; bool anyErr = false;
    auto se = [&](bool cond, const char* m) { if (!cond || row > 57) return; oled.setCursor(0, row); oled.print(m); row += 9; anyErr = true; };
    se(sens.errDhtIn, sens.frzTempIn ? "! DHT-In TREO" : "! DHT-In LOI"); se(sens.errDhtOut, sens.frzTempOut ? "! DHT-Out TREO" : "! DHT-Out LOI");
    se(sens.errSoil, sens.frzSoil ? "! Dat TREO" : "! Dat LOI"); se(sens.errWater, sens.frzWater ? "! Nuoc TREO" : "! Nuoc LOI");
    se(sens.errPh, sens.frzPh ? "! pH TREO" : "! pH LOI"); se(sens.errWind, sens.frzWind ? "! Gio TREO" : "! Gio LOI");
    if (!anyErr) { oled.setCursor(0, 21); oled.print("Tat ca OK"); }
    oled.setCursor(0, 54); oled.printf("WiFi:%s MQTT:%s NTP:%s", WiFi.status() == WL_CONNECTED ? "OK" : "--", mqtt.connected() ? "OK" : "--", g_ntpSynced ? "OK" : "--");
  }
  oled.display();
}

// ════════════════════════════════════════════════════════════════
//  SETUP & LOOP
// ════════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  initPrefs();
  const int rPins[] = {PIN_R1, PIN_R2, PIN_R3, PIN_R4, PIN_R5, PIN_R8, PIN_R9, PIN_R10};
  for (int p : rPins) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }

  initLED(); setLED(0);
  pinMode(PIN_RAIN, INPUT_PULLUP); pinMode(PIN_FLAME, INPUT_PULLUP); pinMode(PIN_PIR, INPUT); pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);

  Wire.begin(I2C_SDA, I2C_SCL); dhtIn.begin(); dhtOut.begin();

  ESP32PWM::allocateTimer(0); ESP32PWM::allocateTimer(1);
  servoRoof.setPeriodHertz(50); servoNet.setPeriodHertz(50);
  servoRoof.attach(PIN_SERVO_ROOF, 500, 2400); servoNet.attach(PIN_SERVO_NET, 500, 2400);

  loadPrefs(); servoRoof.write(pctToAngle(servoRoofPct)); servoNet.write(pctToAngle(servoNetPct)); setLED(g_ledBrightness);

  if (oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    oled.clearDisplay(); oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(4, 8); oled.println("NHA KINH THONG MINH"); oled.setCursor(8, 20); oled.println("   v9.7 - TOI UU ");
    oled.setCursor(0, 52); oled.println("Dang khoi dong...   "); oled.display();
  }

  connectWiFi(); connectMQTT();
  readSensors(); updateSysState();

  buzzerBeep(3, 80); sendEventLog("SYSTEM", "ESP32 Nha Kinh v9.7 khoi dong thanh cong");
}

void loop() {
  unsigned long now = millis();

  handleWifiLoss();
  if (WiFi.status() != WL_CONNECTED) { static unsigned long tW = 0; if (now - tW > 15000) { tW = now; connectWiFi(); } }
  if (mqtt.connected()) mqtt.loop(); else if (WiFi.status() == WL_CONNECTED) { static unsigned long tM = 0; if (now - tM > 10000) { tM = now; connectMQTT(); } }

  if (now - tSensor >= INTERVAL_SENSOR) {
    tSensor = now; readSensors(); updateSysState(); checkAlarms(); checkRuntimeLimits(); runAutoLogic();
  }

  if (now - tPublish >= INTERVAL_PUBLISH) { tPublish = now; publishSensors(); }
  if (now - tOled >= INTERVAL_OLED) { tOled = now; updateOLED(); }
  delay(1); 
}