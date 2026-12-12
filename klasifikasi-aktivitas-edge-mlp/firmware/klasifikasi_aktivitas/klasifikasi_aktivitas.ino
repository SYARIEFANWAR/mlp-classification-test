#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "model.h"

#define FW_TITLE "EdgeMLP Aktivitas"
#define FW_VERSION "1.0.0"
#define FW_BOARD "esp32"

const char* WIFI_SSID = "NAMA_WIFI_KAMU";
const char* WIFI_PASSWORD = "PASSWORD_WIFI_KAMU";

const char* MQTT_HOST = "iot.reslab-csub.cloud";
const uint16_t MQTT_PORT = 8883;
const char* TOPIC_PREFIX = "iot";
const char* ACCESS_TOKEN = "ISI_ACCESS_TOKEN_DEVICE_RESLAB";

#define USE_TLS 1

const char* ROOT_CA = R"PEM(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
)PEM";

#define MPU_ADDR 0x68
#define OLED_ADDR 0x3C
#define OLED_W 128
#define OLED_H 64

const unsigned long PERIODE_US = 20000;
const int WIN_SIZE = 128;
const int STEP_SIZE = 64;

const char* NAMA_KELAS[3] = {"DIAM", "JALAN", "LARI"};

float buf[4][WIN_SIZE];
int idxBuf = 0;

Adafruit_SSD1306 oled(OLED_W, OLED_H, &Wire, -1);
bool oledOk = false;

#if USE_TLS
WiFiClientSecure network;
#else
WiFiClient network;
#endif
PubSubClient mqtt(network);

String topicTelemetry, topicFirmware, topicStatus, topicErrors;

unsigned long waktuSample = 0;
unsigned long lastMqttTry = 0;
unsigned long lastStatus = 0;
unsigned long lastKirim = 0;
int kelasTerakhir = -1;

const unsigned long STATUS_EVERY_MS = 5UL * 60 * 1000;
const unsigned long KIRIM_EVERY_MS = 10500;

void tulisMPU(byte reg, byte val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

int16_t baca16() {
  byte h = Wire.read();
  byte l = Wire.read();
  return (int16_t)((h << 8) | l);
}

bool bacaMPU(float &ax, float &ay, float &az) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)6);
  if (Wire.available() < 6) return false;

  ax = baca16() / 4096.0f;
  ay = baca16() / 4096.0f;
  az = baca16() / 4096.0f;
  return true;
}

void hitungFitur(float fitur[20]) {
  for (int k = 0; k < 4; k++) {
    float sum = 0.0f;
    float sumSq = 0.0f;
    float mn = buf[k][0];
    float mx = buf[k][0];

    for (int i = 0; i < WIN_SIZE; i++) {
      float v = buf[k][i];
      sum += v;
      sumSq += v * v;
      if (v < mn) mn = v;
      if (v > mx) mx = v;
    }

    float mean = sum / WIN_SIZE;
    float varSum = 0.0f;
    for (int i = 0; i < WIN_SIZE; i++) {
      float d = buf[k][i] - mean;
      varSum += d * d;
    }
    float stdVal = sqrtf(varSum / WIN_SIZE);
    float rms = sqrtf(sumSq / WIN_SIZE);

    int base = k * 5;
    fitur[base + 0] = mean;
    fitur[base + 1] = stdVal;
    fitur[base + 2] = mn;
    fitur[base + 3] = mx;
    fitur[base + 4] = rms;
  }
}

int prediksiMLP(const float fitur[20]) {
  float x[20];
  for (int i = 0; i < 20; i++) {
    x[i] = (fitur[i] - MEAN[i]) / STD[i];
  }

  float h1[16];
  for (int j = 0; j < 16; j++) {
    float s = b1[j];
    for (int i = 0; i < 20; i++) s += x[i] * W1[i][j];
    h1[j] = s > 0.0f ? s : 0.0f;
  }

  float h2[8];
  for (int j = 0; j < 8; j++) {
    float s = b2[j];
    for (int i = 0; i < 16; i++) s += h1[i] * W2[i][j];
    h2[j] = s > 0.0f ? s : 0.0f;
  }

  float out[3];
  int terbaik = 0;
  for (int j = 0; j < 3; j++) {
    float s = b3[j];
    for (int i = 0; i < 8; i++) s += h2[i] * W3[i][j];
    out[j] = s;
    if (j > 0 && out[j] > out[terbaik]) terbaik = j;
  }
  return terbaik;
}

void tampilOLED(const char* teks, const char* statusBar) {
  if (!oledOk) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);

  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println(statusBar);
  oled.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  oled.setTextSize(3);
  oled.setCursor(10, 28);
  oled.println(teks);
  oled.display();
}

void publishJson(const String& topic, JsonDocument& doc) {
  String text;
  serializeJson(doc, text);
  mqtt.publish(topic.c_str(), text.c_str());
  Serial.printf("-> %s %s\n", topic.c_str(), text.c_str());
}

void reportFirmwareVersion() {
  JsonDocument doc;
  doc["title"] = FW_TITLE;
  doc["version"] = FW_VERSION;
  doc["board"] = FW_BOARD;
  doc["mac"] = WiFi.macAddress();
  publishJson(topicFirmware, doc);
}

void kirimAktivitas(int kelas) {
  if (!mqtt.connected()) return;
  JsonDocument doc;
  doc["aktivitas"] = NAMA_KELAS[kelas];
  publishJson(topicTelemetry, doc);
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  String t(topic);
  if (t == topicErrors) {
    Serial.printf("PLATFORM ERROR: %.*s\n", (int)length, (const char*)payload);
  }
}

void jagaKoneksi() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqtt.connected()) return;

  unsigned long sekarang = millis();
  if (sekarang - lastMqttTry < 5000) return;
  lastMqttTry = sekarang;

  String clientId = "esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("Menghubungkan MQTT %s:%u ... ", MQTT_HOST, MQTT_PORT);
  if (mqtt.connect(clientId.c_str(), ACCESS_TOKEN, ACCESS_TOKEN, topicStatus.c_str(), 1, true, "offline")) {
    Serial.println("ok");
    mqtt.subscribe(topicErrors.c_str(), 0);
    mqtt.publish(topicStatus.c_str(), "online", true);
    lastStatus = sekarang;
    reportFirmwareVersion();
  } else {
    Serial.printf("gagal (state %d)\n", mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  Wire.setClock(400000);

  if (oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    oledOk = true;
    tampilOLED("...", "Menyiapkan...");
  } else {
    Serial.println("OLED tidak ketemu di 0x3C");
  }

  Wire.beginTransmission(MPU_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println("MPU6050 tidak ketemu, cek kabel");
    tampilOLED("ERR", "MPU6050 gagal");
  }
  tulisMPU(0x6B, 0x00);
  tulisMPU(0x1C, 0x10);
  tulisMPU(0x1A, 0x04);
  delay(100);

  String base = String(TOPIC_PREFIX) + "/" + ACCESS_TOKEN;
  topicTelemetry = base + "/telemetry";
  topicFirmware = base + "/firmware";
  topicStatus = base + "/status";
  topicErrors = base + "/errors";

  Serial.printf("Menghubungkan Wi-Fi %s", WIFI_SSID);
  tampilOLED("WiFi", "Menghubungkan...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long mulaiWifi = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - mulaiWifi < 10000) {
    delay(300);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWi-Fi tersambung, IP %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nWi-Fi belum tersambung, lanjut mode offline dulu");
  }

#if USE_TLS
  network.setCACert(ROOT_CA);
#endif
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(2048);

  tampilOLED("SIAP", WiFi.status() == WL_CONNECTED ? "MQTT: tunggu" : "WiFi: off");
  waktuSample = micros();
}

void loop() {
  jagaKoneksi();
  if (mqtt.connected()) {
    mqtt.loop();
    if (millis() - lastStatus >= STATUS_EVERY_MS) {
      lastStatus = millis();
      mqtt.publish(topicStatus.c_str(), "online", true);
    }
  }

  if ((long)(micros() - waktuSample) < 0) return;
  waktuSample += PERIODE_US;

  float ax, ay, az;
  if (!bacaMPU(ax, ay, az)) return;

  buf[0][idxBuf] = ax;
  buf[1][idxBuf] = ay;
  buf[2][idxBuf] = az;
  buf[3][idxBuf] = sqrtf(ax * ax + ay * ay + az * az);
  idxBuf++;

  if (idxBuf >= WIN_SIZE) {
    float fitur[20];
    hitungFitur(fitur);
    int kelas = prediksiMLP(fitur);

    Serial.println(NAMA_KELAS[kelas]);
    const char* statusBar = mqtt.connected() ? "RESLAB: ON" : "RESLAB: OFF";
    tampilOLED(NAMA_KELAS[kelas], statusBar);

    unsigned long sekarang = millis();
    if (kelasTerakhir == -1 || (sekarang - lastKirim >= KIRIM_EVERY_MS)) {
      kirimAktivitas(kelas);
      kelasTerakhir = kelas;
      lastKirim = sekarang;
    }

    for (int k = 0; k < 4; k++) {
      for (int i = 0; i < WIN_SIZE - STEP_SIZE; i++) {
        buf[k][i] = buf[k][i + STEP_SIZE];
      }
    }
    idxBuf = WIN_SIZE - STEP_SIZE;

    waktuSample = micros();
  }
}