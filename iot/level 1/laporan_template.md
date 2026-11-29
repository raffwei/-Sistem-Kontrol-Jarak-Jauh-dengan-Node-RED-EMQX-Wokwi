# Laporan Challenge IoT – Level ___

Nama / NIM : ...

## 1. Arsitektur sistem (diagram blok)
```
[DHT22]--GPIO15-->[ESP32 (Wokwi)]--WiFi-->[Broker MQTT: broker.emqx.io:1883]<--[Node-RED + Dashboard 2]
[LED GPIO2] <--[ESP32]  (Level 3: Buzzer GPIO4, Servo GPIO13)
Node-RED: ui-gauge, ui-switch, ui-slider, ui-text, ui-notification
```

## 2. Daftar topik MQTT
| Topik | Arah | Isi |
|---|---|---|
| iot/2410020032/sensor/suhu | ESP32 -> Node-RED | suhu (°C), tiap 5 detik |
| iot/2410020032/aktuator/led | Node-RED -> ESP32 | ON / OFF |
| iot/2410020032/status/led | ESP32 -> Node-RED | ON / OFF |
| iot/2410020032/aktuator/pwm (L2) | Node-RED -> ESP32 | 0-255 |
| iot/2410020032/alarm/suhu (L2) | ESP32 -> Node-RED | ALARM / NORMAL |
| iot/2410020032/mode (L3) | Node-RED -> ESP32 | AUTO / MANUAL |
| iot/2410020032/aktuator/buzzer (L3) | Node-RED -> ESP32 | ON / OFF |
| iot/2410020032/aktuator/servo (L3) | Node-RED -> ESP32 | 0-180 |
| iot/2410020032/status/mode, status/buzzer, status/servo (L3) | ESP32 -> Node-RED | status |

## 3. Screenshot Serial Monitor Wokwi
(tempel gambar)

## 4. Screenshot Dashboard Node-RED
(tempel gambar)

## 5. Kendala dan solusi
...

## 6. Link project Wokwi
Level 1: ...
Level 2: ...
Level 3: ...
