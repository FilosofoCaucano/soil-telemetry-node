// Soil telemetry node: reads soil moisture, air temperature and humidity on an
// ESP32 and publishes them as JSON over MQTT.
//
// Two modes, chosen at compile time:
//   - Demo (default): public test broker, no account needed.
//   - AWS: used when secrets.h exists (copy it from secrets.example.h).

#include <ArduinoJson.h>
#include <DHT.h>
#include <PubSubClient.h>
#include <WiFi.h>

#if __has_include("secrets.h")
#define USE_AWS 1
#include <WiFiClientSecure.h>
#include "secrets.h"
#else
#define USE_AWS 0
// Wokwi's simulated access point
const char WIFI_SSID[] = "Wokwi-GUEST";
const char WIFI_PASSWORD[] = "";
#endif

const int SOIL_PIN = 34;  // Analog input (ADC1, which works while WiFi is on)
const int DHT_PIN = 15;

// Raw ADC readings at 0 % and 100 % moisture. Capacitive sensors read higher
// when dry. Measure both values again with the real sensor.
const int SOIL_RAW_DRY = 3000;
const int SOIL_RAW_WET = 1200;

const unsigned long PUBLISH_EVERY_MS = 30000;
const unsigned long RETRY_EVERY_MS = 5000;

DHT dht(DHT_PIN, DHT22);

#if USE_AWS
WiFiClientSecure network;
#else
WiFiClient network;
#endif
PubSubClient mqtt(network);

String clientId;
String topic;
unsigned long lastPublish = 0;
unsigned long lastAttempt = 0;

float soilMoisturePercent(int raw) {
  float percent = 100.0f * (SOIL_RAW_DRY - raw) / (SOIL_RAW_DRY - SOIL_RAW_WET);
  return constrain(percent, 0.0f, 100.0f);
}

int readSoilRaw() {
  const int samples = 10;
  long total = 0;
  for (int i = 0; i < samples; i++) {
    total += analogRead(SOIL_PIN);
    delay(5);
  }
  return total / samples;
}

void connectWifi() {
  Serial.print("Connecting to WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println(" connected");
}

void setupMqtt() {
#if USE_AWS
  // TLS needs the right time to check certificates
  configTime(0, 0, "pool.ntp.org");
  struct tm now;
  if (!getLocalTime(&now, 15000)) {
    Serial.println("Warning: could not get the time from NTP");
  }

  network.setCACert(AWS_ROOT_CA);
  network.setCertificate(DEVICE_CERTIFICATE);
  network.setPrivateKey(DEVICE_PRIVATE_KEY);
  mqtt.setServer(AWS_IOT_ENDPOINT, 8883);
  clientId = THING_NAME;  // The AWS policy only accepts the thing's own name
  topic = "soil/" + clientId + "/telemetry";
#else
  // Random ID, because everyone shares the public broker
  clientId = "soil-demo-" + String(esp_random(), HEX);
  mqtt.setServer("broker.hivemq.com", 1883);
  topic = "soil-demo/" + clientId + "/telemetry";
#endif

  mqtt.setBufferSize(512);
  Serial.println("Mode: " + String(USE_AWS ? "AWS IoT Core" : "demo (public broker)"));
  Serial.println("Topic: " + topic);
}

void connectMqtt() {
  if (lastAttempt != 0 && millis() - lastAttempt < RETRY_EVERY_MS) return;
  lastAttempt = millis();

  Serial.print("Connecting to MQTT... ");
  if (mqtt.connect(clientId.c_str())) {
    Serial.println("connected");
  } else {
    Serial.printf("failed (state %d), retrying\n", mqtt.state());
  }
}

void publishReading() {
  int soilRaw = readSoilRaw();
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  JsonDocument doc;
  doc["soil_raw"] = soilRaw;
  doc["soil_moisture_pct"] = round(soilMoisturePercent(soilRaw) * 10) / 10.0;
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT22 read failed, sending soil data only");
  } else {
    doc["air_temperature_c"] = round(temperature * 10) / 10.0;
    doc["air_humidity_pct"] = round(humidity * 10) / 10.0;
  }
  doc["uptime_s"] = millis() / 1000;

  char payload[256];
  serializeJson(doc, payload, sizeof(payload));
  bool sent = mqtt.publish(topic.c_str(), payload);
  Serial.printf("%s %s\n", sent ? "Published" : "Publish failed:", payload);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  connectWifi();
  setupMqtt();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWifi();

  if (!mqtt.connected()) {
    connectMqtt();
  } else if (lastPublish == 0 || millis() - lastPublish >= PUBLISH_EVERY_MS) {
    lastPublish = millis();
    publishReading();
  }

  mqtt.loop();
  delay(10);
}
