// Level 2 - Level 1 + PWM LED (ledc) + alarm suhu > 35 C
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define NIM_ID "2410020032"                 // GANTI dengan NIM Anda
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_HOST = "broker.emqx.io";
const int   MQTT_PORT = 1883;

#define DHT_PIN  15
#define DHT_TYPE DHT22
#define LED_PIN  2
#define SUHU_BATAS 35.0

const char* TOPIC_SUHU       = "iot/" NIM_ID "/sensor/suhu";
const char* TOPIC_LED        = "iot/" NIM_ID "/aktuator/led";
const char* TOPIC_PWM        = "iot/" NIM_ID "/aktuator/pwm";
const char* TOPIC_STATUS_LED = "iot/" NIM_ID "/status/led";
const char* TOPIC_ALARM      = "iot/" NIM_ID "/alarm/suhu";

#ifndef ESP_ARDUINO_VERSION_MAJOR
  #define ESP_ARDUINO_VERSION_MAJOR 2
#endif
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define LED_PWM_SETUP()  ledcAttach(LED_PIN, 5000, 8)
  #define LED_PWM_WRITE(v) ledcWrite(LED_PIN, v)
#else
  #define LED_PWM_SETUP()  do { ledcSetup(0, 5000, 8); ledcAttachPin(LED_PIN, 0); } while (0)
  #define LED_PWM_WRITE(v) ledcWrite(0, v)
#endif

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long lastSend = 0;
bool ledOn = false;
int  pwmVal = 255;
bool wasHot = false;

void publishLedStatus() { mqtt.publish(TOPIC_STATUS_LED, ledOn ? "ON" : "OFF", true); }

void applyLed() {
  LED_PWM_WRITE(ledOn ? pwmVal : 0);
  publishLedStatus();
}

void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg;
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim();
  String t = String(topic);
  Serial.println("Terima [" + t + "] = " + msg);

  if (t == TOPIC_LED) {
    msg.toUpperCase();
    if (msg == "ON")  { ledOn = true; if (pwmVal == 0) pwmVal = 255; applyLed(); Serial.println("LED ON, PWM=" + String(pwmVal)); }
    if (msg == "OFF") { ledOn = false; applyLed(); Serial.println("LED OFF"); }
  } else if (t == TOPIC_PWM) {
    pwmVal = constrain(msg.toInt(), 0, 255);
    ledOn = (pwmVal > 0);
    applyLed();
    Serial.println("PWM = " + String(pwmVal));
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
      mqtt.subscribe(TOPIC_PWM);
      publishLedStatus();
    } else {
      Serial.println("gagal rc=" + String(mqtt.state()));
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  LED_PWM_SETUP();
  LED_PWM_WRITE(0);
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

  if (millis() - lastSend >= 5000) {
    lastSend = millis();
    float t = dht.readTemperature();
    if (isnan(t)) { Serial.println("Gagal baca DHT22"); return; }
    char buf[16];
    dtostrf(t, 1, 1, buf);
    mqtt.publish(TOPIC_SUHU, buf);
    Serial.println(String("Publish suhu: ") + buf);

    bool hot = t > SUHU_BATAS;
    if (hot) {
      mqtt.publish(TOPIC_ALARM, "ALARM", true);
      Serial.println("ALARM: suhu > 35 C");
    } else if (wasHot) {
      mqtt.publish(TOPIC_ALARM, "NORMAL", true);
      Serial.println("Suhu kembali normal");
    }
    wasHot = hot;
  }
}
