// Level 1 - ESP32 (Wokwi): DHT22 -> MQTT tiap 5 detik, kontrol LED GPIO 2, status LED
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define NIM_ID "2410020032"                 // GANTI dengan NIM Anda (harus sama dengan di Node-RED)
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_HOST = "broker.emqx.io";
const int   MQTT_PORT = 1883;

#define DHT_PIN  15
#define DHT_TYPE DHT22
#define LED_PIN  2

const char* TOPIC_SUHU       = "iot/" NIM_ID "/sensor/suhu";
const char* TOPIC_LED        = "iot/" NIM_ID "/aktuator/led";
const char* TOPIC_STATUS_LED = "iot/" NIM_ID "/status/led";

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long lastSend = 0;
bool ledOn = false;

void publishLedStatus() {
  mqtt.publish(TOPIC_STATUS_LED, ledOn ? "ON" : "OFF", true);
}

void setLed(bool on) {
  ledOn = on;
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  Serial.println(on ? "LED ON" : "LED OFF");
  publishLedStatus();                       // feedback ke broker
}

void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg;
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim();
  msg.toUpperCase();
  Serial.println("Terima [" + String(topic) + "] = " + msg);
  if (String(topic) == TOPIC_LED) {
    if (msg == "ON") setLed(true);
    else if (msg == "OFF") setLed(false);
  }
}

void connectWiFi() {
  Serial.print("Menghubungkan WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  while (WiFi.status() != WL_CONNECTED) { delay(250); Serial.print("."); }
  Serial.println(" OK");
}

void connectMqtt() {
  while (!mqtt.connected()) {
    String cid = "wokwi-" NIM_ID "-" + String(random(0xffff), HEX);
    Serial.print("Menghubungkan MQTT...");
    if (mqtt.connect(cid.c_str())) {
      Serial.println("OK");
      mqtt.subscribe(TOPIC_LED);
      publishLedStatus();
    } else {
      Serial.println("gagal rc=" + String(mqtt.state()));
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  dht.begin();
  connectWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setKeepAlive(60);                    // simulasi Wokwi lambat: cegah broker memutus koneksi
  mqtt.setCallback(onMessage);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectMqtt();
  mqtt.loop();

  if (millis() - lastSend >= 5000) {        // setiap 5 detik
    lastSend = millis();
    float t = dht.readTemperature();
    if (isnan(t)) {
      Serial.println("Gagal baca DHT22");
      return;
    }
    char buf[16];
    dtostrf(t, 1, 1, buf);
    mqtt.publish(TOPIC_SUHU, buf);
    Serial.println(String("Publish suhu: ") + buf);
  }
}
