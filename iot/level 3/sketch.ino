// Level 3 - Level 2 + buzzer (GPIO 4) + servo (GPIO 13) + mode AUTO/MANUAL
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define NIM_ID "2410020032"                 // GANTI dengan NIM Anda
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_HOST = "broker.emqx.io";
const int   MQTT_PORT = 1883;

#define DHT_PIN    15
#define DHT_TYPE   DHT22
#define LED_PIN    2
#define BUZZER_PIN 4
#define SERVO_PIN  13
#define SUHU_BATAS 35.0

const char* TOPIC_SUHU          = "iot/" NIM_ID "/sensor/suhu";
const char* TOPIC_LED           = "iot/" NIM_ID "/aktuator/led";
const char* TOPIC_PWM           = "iot/" NIM_ID "/aktuator/pwm";
const char* TOPIC_BUZZER        = "iot/" NIM_ID "/aktuator/buzzer";
const char* TOPIC_SERVO         = "iot/" NIM_ID "/aktuator/servo";
const char* TOPIC_MODE          = "iot/" NIM_ID "/mode";
const char* TOPIC_STATUS_LED    = "iot/" NIM_ID "/status/led";
const char* TOPIC_STATUS_BUZZER = "iot/" NIM_ID "/status/buzzer";
const char* TOPIC_STATUS_SERVO  = "iot/" NIM_ID "/status/servo";
const char* TOPIC_STATUS_MODE   = "iot/" NIM_ID "/status/mode";
const char* TOPIC_ALARM         = "iot/" NIM_ID "/alarm/suhu";

#ifndef ESP_ARDUINO_VERSION_MAJOR
  #define ESP_ARDUINO_VERSION_MAJOR 2
#endif
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define LED_PWM_SETUP()  ledcAttach(LED_PIN, 5000, 8)
  #define LED_PWM_WRITE(v) ledcWrite(LED_PIN, v)
  #define BUZ_PWM_SETUP()  ledcAttach(BUZZER_PIN, 2000, 8)
  #define BUZ_PWM_WRITE(v) ledcWrite(BUZZER_PIN, v)
#else
  #define LED_PWM_SETUP()  do { ledcSetup(8, 5000, 8); ledcAttachPin(LED_PIN, 8); } while (0)
  #define LED_PWM_WRITE(v) ledcWrite(8, v)
  #define BUZ_PWM_SETUP()  do { ledcSetup(9, 2000, 8); ledcAttachPin(BUZZER_PIN, 9); } while (0)
  #define BUZ_PWM_WRITE(v) ledcWrite(9, v)
#endif

DHT dht(DHT_PIN, DHT_TYPE);
Servo servo;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long lastSend = 0;

bool  autoMode = true;
bool  ledOn = false;
int   pwmVal = 255;
bool  buzzerOn = false;
int   servoAngle = 0;
bool  wasHot = false;
float lastTemp = 0;

void publishAll() {
  mqtt.publish(TOPIC_STATUS_LED, ledOn ? "ON" : "OFF", true);
  mqtt.publish(TOPIC_STATUS_BUZZER, buzzerOn ? "ON" : "OFF", true);
  mqtt.publish(TOPIC_STATUS_SERVO, String(servoAngle).c_str(), true);
  mqtt.publish(TOPIC_STATUS_MODE, autoMode ? "AUTO" : "MANUAL", true);
}

void applyLed()    { LED_PWM_WRITE(ledOn ? pwmVal : 0); }
void applyBuzzer() { BUZ_PWM_WRITE(buzzerOn ? 128 : 0); }
void applyServo()  { servo.write(servoAngle); }

void applyAuto(float t) {                   // logika mode AUTO
  bool hot = t > SUHU_BATAS;
  buzzerOn = hot;
  servoAngle = hot ? 90 : 0;
  applyBuzzer();
  applyServo();
}

void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg;
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim();
  String t = String(topic);
  Serial.println("Terima [" + t + "] = " + msg);
  String up = msg; up.toUpperCase();

  if (t == TOPIC_LED) {
    if (up == "ON")  { ledOn = true; if (pwmVal == 0) pwmVal = 255; }
    if (up == "OFF") { ledOn = false; }
    applyLed();
  } else if (t == TOPIC_PWM) {
    pwmVal = constrain(msg.toInt(), 0, 255);
    ledOn = (pwmVal > 0);
    applyLed();
  } else if (t == TOPIC_MODE) {
    if (up == "AUTO")   { autoMode = true;  applyAuto(lastTemp); }
    if (up == "MANUAL") { autoMode = false; }
    Serial.println(autoMode ? "Mode AUTO" : "Mode MANUAL");
  } else if (t == TOPIC_BUZZER) {
    if (autoMode) Serial.println("Mode AUTO: perintah buzzer diabaikan");
    else { buzzerOn = (up == "ON"); applyBuzzer(); }
  } else if (t == TOPIC_SERVO) {
    if (autoMode) Serial.println("Mode AUTO: perintah servo diabaikan");
    else { servoAngle = constrain(msg.toInt(), 0, 180); applyServo(); }
  }
  publishAll();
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
      mqtt.subscribe(TOPIC_BUZZER);
      mqtt.subscribe(TOPIC_SERVO);
      mqtt.subscribe(TOPIC_MODE);
      publishAll();
    } else {
      Serial.println("gagal rc=" + String(mqtt.state()));
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  servo.attach(SERVO_PIN, 500, 2400);       // servo dipasang lebih dulu
  LED_PWM_SETUP();  LED_PWM_WRITE(0);
  BUZ_PWM_SETUP();  BUZ_PWM_WRITE(0);
  servo.write(0);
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
    lastTemp = t;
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
    }
    wasHot = hot;

    if (autoMode) applyAuto(t);             // mode AUTO: buzzer & servo otomatis
    publishAll();
  }
}
