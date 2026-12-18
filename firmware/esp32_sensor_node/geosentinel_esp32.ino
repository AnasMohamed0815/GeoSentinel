// ==========================================
// 0. Blynk Credentials (Replace before flashing)
// ==========================================
#define BLYNK_TEMPLATE_ID   "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "GeoSentinel"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"

// Generate a unique, random key for this device.
// Keep the real value out of public GitHub repositories.
#define DEVICE_API_KEY     "YOUR_DEVICE_API_KEY"

// Paste the PEM Root CA certificate that validates your HTTPS backend.
// Do NOT leave the placeholder certificate when deploying.
static const char* ROOT_CA_CERT = R"EOF(
-----BEGIN CERTIFICATE-----
PASTE_REAL_ROOT_CA_CERTIFICATE_HERE
-----END CERTIFICATE-----
)EOF";

#define BLYNK_PRINT Serial

#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <math.h>

// ==========================================
// 1. Network & Server Configuration (Placeholders)
// ==========================================
const char* WIFI_SSID  = "YOUR_WIFI_SSID";
const char* WIFI_PASS  = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL = "https://YOUR_BACKEND_HOST/api/cloud/update";
const char* DEVICE_ID  = "FIELD-ESP32";

// ==========================================
// 2. Pinout Definitions
// ==========================================
#define I2C_SDA_PIN      19
#define I2C_SCL_PIN      18

#define DHT_PIN          33
#define RAINDROP_PIN     34   // Raindrop (AO)
#define WATER_LEVEL_PIN  32   // C43 Water Level (AO) -> GPIO 32

#define BUZZER_1_PIN     27
#define BUZZER_2_PIN     26
#define BUZZER_3_PIN     25

#define TRAFFIC_R_PIN    15
#define TRAFFIC_Y_PIN    16
#define TRAFFIC_G_PIN    17

// Note: Move RELAY_MOTOR_PIN from GPIO 12 to GPIO 14 if strapping issues occur
#define RELAY_MOTOR_PIN  12   // Relay 1: DC Motor (Earthquake simulation)
#define RELAY_PUMP_PIN   13   // Relay 2: Water Pump (Flood simulation)

#define RELAY_ACTIVE_LOW true

// ==========================================
// 3. Hazard Thresholds (Unified with Backend)
// ==========================================
const float EQ_WARNING_G         = 0.06;
const float EQ_DANGER_G          = 0.14;

const int   WATER_LEVEL_WARNING  = 1200;
const int   WATER_LEVEL_DANGER   = 1500;

const int   RAINDROP_WARNING     = 3100;
const int   RAINDROP_DANGER      = 2900;

const float TEMP_WARNING_C       = 34.0;
const float TEMP_DANGER_C        = 35.0;

// ==========================================
// 4. Objects & Runtime State
// ==========================================
#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);
Adafruit_SH1106G display(128, 64, &Wire, -1);

WiFiClientSecure secureClient;
HTTPClient http;

const int MPU_ADDR = 0x68;
float baselineG    = 1.0;

float lastTempC    = 25.0;
float lastHumPct   = 50.0;

unsigned long lastSampleMs    = 0;
unsigned long lastDhtMs       = 0;
unsigned long lastUploadMs    = 0;
unsigned long lastOledMs      = 0;
unsigned long lastBlynkSyncMs = 0;

unsigned long eqHoldUntil     = 0;
int           heldEqSev       = 0;
float         windowPeakG     = 0.0;

const unsigned long HAZARD_HOLD_MS    = 2500;
const unsigned long MIN_UPLOAD_GAP_MS = 1500;

bool remoteSirenActive = false;
bool pumpSimActive     = false;
bool eqSimActive       = false;
bool blynkPumpSim      = false;   // Blynk V1: Flood pump simulation
bool blynkMotorSim     = false;   // Blynk V0: Earthquake motor simulation
bool wasHazardActive   = false;

void setRelay(uint8_t pin, bool turnOn) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(pin, turnOn ? LOW : HIGH);
  } else {
    digitalWrite(pin, turnOn ? HIGH : LOW);
  }
}

// ==========================================
// 5. Blynk Remote Command Callbacks
// ==========================================
BLYNK_WRITE(V0) {
  blynkMotorSim = (param.asInt() == 1);
  setRelay(RELAY_MOTOR_PIN, blynkMotorSim || eqSimActive);
  Serial.printf("[BLYNK] Earthquake Motor Sim: %s\n", blynkMotorSim ? "ON" : "OFF");
}

BLYNK_WRITE(V1) {
  blynkPumpSim = (param.asInt() == 1);
  setRelay(RELAY_PUMP_PIN, blynkPumpSim || pumpSimActive);
  Serial.printf("[BLYNK] Flood Pump Sim: %s\n", blynkPumpSim ? "ON" : "OFF");
}

BLYNK_CONNECTED() {
  Blynk.virtualWrite(V0, (blynkMotorSim || eqSimActive) ? 1 : 0);
  Blynk.virtualWrite(V1, (blynkPumpSim || pumpSimActive) ? 1 : 0);
}

void setAllBuzzers(bool turnOn) {
  digitalWrite(BUZZER_1_PIN, turnOn ? HIGH : LOW);
  digitalWrite(BUZZER_2_PIN, turnOn ? HIGH : LOW);
  digitalWrite(BUZZER_3_PIN, turnOn ? HIGH : LOW);
}

void setTrafficLight(int severity) {
  digitalWrite(TRAFFIC_G_PIN, severity == 0 ? HIGH : LOW);
  digitalWrite(TRAFFIC_Y_PIN, severity == 1 ? HIGH : LOW);
  digitalWrite(TRAFFIC_R_PIN, severity == 2 ? HIGH : LOW);
}

void setupMPU6050() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission(true);
  delay(100);

  Serial.println("Calibrating MPU6050...");
  float sum = 0.0;
  int validSamples = 0;
  for (int i = 0; i < 100; i++) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);
    Wire.endTransmission(false);
    if (Wire.requestFrom(MPU_ADDR, 6, true) == 6) {
      int16_t rawX = (Wire.read() << 8) | Wire.read();
      int16_t rawY = (Wire.read() << 8) | Wire.read();
      int16_t rawZ = (Wire.read() << 8) | Wire.read();
      float ax = rawX / 16384.0;
      float ay = rawY / 16384.0;
      float az = rawZ / 16384.0;
      sum += sqrt(ax * ax + ay * ay + az * az);
      validSamples++;
    }
    delay(10);
  }
  if (validSamples > 0) {
    baselineG = sum / validSamples;
  }
  Serial.printf("MPU6050 Baseline G = %.3f\n", baselineG);
}

float readDynamicG() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  if (Wire.requestFrom(MPU_ADDR, 6, true) < 6) {
    return 0.0;
  }
  int16_t rawX = (Wire.read() << 8) | Wire.read();
  int16_t rawY = (Wire.read() << 8) | Wire.read();
  int16_t rawZ = (Wire.read() << 8) | Wire.read();

  float ax = rawX / 16384.0;
  float ay = rawY / 16384.0;
  float az = rawZ / 16384.0;
  float totalG = sqrt(ax * ax + ay * ay + az * az);
  return fabs(totalG - baselineG);
}

int readWaterLevelAvg() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(WATER_LEVEL_PIN);
    delayMicroseconds(150);
  }
  return sum / 16;
}

void updateOLED(int overallSev, const char* hazardName, float dynG, int waterAdc, int rainAdc, bool pumpOn, bool motorOn) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(0, 0);
  display.print("GeoSentinel");

  display.setCursor(84, 0);
  display.print(WiFi.status() == WL_CONNECTED ? "WiFi:OK" : "NO-WIFI");
  display.drawLine(0, 10, 127, 10, SH110X_WHITE);

  if (overallSev > 0) {
    display.fillRect(0, 13, 128, 12, SH110X_WHITE);
    display.setTextColor(SH110X_BLACK);
    display.setCursor(4, 15);
    display.print(overallSev == 2 ? "DANGER: " : "WARN: ");
    display.print(hazardName);
    display.setTextColor(SH110X_WHITE);
  } else {
    display.drawRect(0, 13, 128, 12, SH110X_WHITE);
    display.setCursor(22, 15);
    display.print("STATUS: NORMAL");
  }

  display.setCursor(0, 29);
  display.printf("Temp:%2.0fC", lastTempC);
  display.setCursor(66, 29);
  display.printf("Hum:%2.0f%%", lastHumPct);

  display.setCursor(0, 41);
  display.printf("EQ:%.3fg", dynG);
  display.setCursor(66, 41);
  display.printf("Wtr:%d", waterAdc);

  display.setCursor(0, 53);
  display.printf("Rn:%d", rainAdc);
  display.setCursor(66, 53);
  display.printf("P:%s M:%s", pumpOn ? "ON" : "OF", motorOn ? "ON" : "OF");

  display.display();
}

void showBootScreen(const char* msg) {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(26, 16);
  display.println("GeoSentinel");
  display.drawLine(15, 28, 112, 28, SH110X_WHITE);
  display.setCursor(18, 38);
  display.println(msg);
  display.display();
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 12000) {
    delay(300);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("\nWiFi Connected! IP: ");
    Serial.println(WiFi.localIP());
  }
}

void sendTelemetry(float dynG, int waterLevelAdc, int rainAdc, float tempC, float humPct) {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    if (WiFi.status() != WL_CONNECTED) return;
  }

  http.setReuse(false);
  http.setTimeout(4000);
  if (!http.begin(secureClient, SERVER_URL)) {
    secureClient.stop();
    return;
  }

  http.addHeader("Content-Type", "application/json");

  // The backend must validate this header before accepting telemetry.
  http.addHeader("X-Device-Key", DEVICE_API_KEY);

  char payload[220];
  snprintf(
    payload,
    sizeof(payload),
    "{\"device_id\":\"%s\",\"dynamic_g\":%.3f,\"water_level_adc\":%d,\"rain_adc\":%d,\"temperature_c\":%.1f,\"humidity_pct\":%.1f}",
    DEVICE_ID,
    dynG,
    waterLevelAdc,
    rainAdc,
    tempC,
    humPct
  );

  int httpCode = http.POST((uint8_t*)payload, strlen(payload));
  if (httpCode >= 200 && httpCode < 300) {
    String response = http.getString();
    Serial.printf("[POST %d] Water=%d | Rain=%d | G=%.3f -> %s\n",
                  httpCode, waterLevelAdc, rainAdc, dynG, response.c_str());

    remoteSirenActive = (
      response.indexOf("\"camera_fire\":true") != -1 ||
      response.indexOf("\"camera_fire\": true") != -1
    );
    pumpSimActive = (
      response.indexOf("\"pump_simulation\":true") != -1 ||
      response.indexOf("\"pump_simulation\": true") != -1
    );
    eqSimActive = (
      response.indexOf("\"earthquake_simulation\":true") != -1 ||
      response.indexOf("\"earthquake_simulation\": true") != -1
    );
  } else if (httpCode > 0) {
    Serial.printf("[HTTP ERROR] Server returned status: %d\\n", httpCode);
  } else {
    Serial.printf("[POST ERROR] %s\\n", http.errorToString(httpCode).c_str());
  }

  http.end();
  secureClient.stop();
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(BUZZER_1_PIN, OUTPUT);
  pinMode(BUZZER_2_PIN, OUTPUT);
  pinMode(BUZZER_3_PIN, OUTPUT);
  setAllBuzzers(false);

  pinMode(TRAFFIC_R_PIN, OUTPUT);
  pinMode(TRAFFIC_Y_PIN, OUTPUT);
  pinMode(TRAFFIC_G_PIN, OUTPUT);
  setTrafficLight(0);

  pinMode(RELAY_MOTOR_PIN, OUTPUT);
  pinMode(RELAY_PUMP_PIN, OUTPUT);
  setRelay(RELAY_MOTOR_PIN, false);
  setRelay(RELAY_PUMP_PIN, false);

  analogReadResolution(12);
  dht.begin();

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  display.begin(0x3C, true);
  showBootScreen("Calibrating MPU...");

  setupMPU6050();
  showBootScreen("Connecting WiFi...");
  connectWiFi();

  // Verify the backend certificate instead of accepting any HTTPS server.
  secureClient.setCACert(ROOT_CA_CERT);
  secureClient.setHandshakeTimeout(10);

  showBootScreen("Connecting Blynk...");
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect(5000);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }

  unsigned long now = millis();

  if (now - lastDhtMs >= 2000) {
    lastDhtMs = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) lastTempC = t;
    if (!isnan(h)) lastHumPct = h;
  }

  if (now - lastSampleMs >= 50) {
    lastSampleMs = now;

    float currentG = readDynamicG();
    if (currentG > windowPeakG) {
      windowPeakG = currentG;
    }

    int waterLevelAdc = readWaterLevelAvg();
    int rainAdc       = analogRead(RAINDROP_PIN);
    if (rainAdc <= 5) {
      rainAdc = 4095; // Ignore disconnected zero readings
    }

    int rawEqSev = (currentG >= EQ_DANGER_G) ? 2 : (currentG >= EQ_WARNING_G ? 1 : 0);
    if (rawEqSev > 0) {
      eqHoldUntil = now + HAZARD_HOLD_MS;
      if (rawEqSev > heldEqSev) {
        heldEqSev = rawEqSev;
      }
    } else if (now >= eqHoldUntil) {
      heldEqSev = 0;
    }

    int eqSev     = heldEqSev;
    int floodSev  = (waterLevelAdc >= WATER_LEVEL_DANGER) ? 2 : (waterLevelAdc >= WATER_LEVEL_WARNING ? 1 : 0);
    int rainSev   = (rainAdc <= RAINDROP_DANGER) ? 2 : (rainAdc <= RAINDROP_WARNING ? 1 : 0);
    int fireSev   = (lastTempC >= TEMP_DANGER_C) ? 2 : (lastTempC >= TEMP_WARNING_C ? 1 : 0);
    int remoteSev = remoteSirenActive ? 2 : 0;

    int overallSev = max(max(eqSev, floodSev), max(max(rainSev, fireSev), remoteSev));
    bool anyHazard = (overallSev > 0);

    setAllBuzzers(anyHazard);
    setTrafficLight(overallSev);

    bool pumpOn  = (blynkPumpSim || pumpSimActive);
    bool motorOn = (blynkMotorSim || eqSimActive);

    setRelay(RELAY_PUMP_PIN, pumpOn);
    setRelay(RELAY_MOTOR_PIN, motorOn);

    const char* hazardName = "NONE";
    if (eqSev > 0)          hazardName = "EARTHQUAKE";
    else if (floodSev > 0)  hazardName = "FLOOD";
    else if (rainSev > 0)   hazardName = "HEAVY RAIN";
    else if (fireSev > 0)   hazardName = "HIGH TEMP";
    else if (remoteSev > 0) hazardName = "FIRE CAM";

    float displayG = (eqSev > 0 && windowPeakG > currentG) ? windowPeakG : currentG;

    if (now - lastOledMs >= 200) {
      lastOledMs = now;
      updateOLED(overallSev, hazardName, displayG, waterLevelAdc, rainAdc, pumpOn, motorOn);
    }

    if (Blynk.connected() && (now - lastBlynkSyncMs >= 1000)) {
      lastBlynkSyncMs = now;
      Blynk.virtualWrite(V2, displayG);
      Blynk.virtualWrite(V3, waterLevelAdc);
      Blynk.virtualWrite(V4, overallSev == 2 ? "DANGER" : (overallSev == 1 ? "WARNING" : "NORMAL"));
    }

    bool stateChanged = (anyHazard != wasHazardActive);
    wasHazardActive = anyHazard;

    float gToSend = (windowPeakG > currentG) ? windowPeakG : currentG;
    if ((stateChanged && (now - lastUploadMs >= MIN_UPLOAD_GAP_MS)) || (now - lastUploadMs >= 3000)) {
      lastUploadMs = now;
      windowPeakG = 0.0;
      sendTelemetry(gToSend, waterLevelAdc, rainAdc, lastTempC, lastHumPct);
    }
  }
}
