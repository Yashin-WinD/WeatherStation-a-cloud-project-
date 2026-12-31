#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHTesp.h>
#include <Adafruit_BMP085.h>
#include <time.h>

#include "aws_config.h"
#include "aws_cert.h"

#define DHT_PIN 15
#define BMP_SDA 21
#define BMP_SCL 22

DHTesp dhtSensor;
Adafruit_BMP085 bmp;
bool bmpOk = false;

WiFiClientSecure net;
PubSubClient mqtt(net);

unsigned long lastPublish = 0;
const unsigned long publishInterval = 10000;  // 10 giay
int sentCount = 0;

// ---------- Callback: nhan lai tin tu chinh topic (test Subscribe/Receive) ----------
void onMessage(char* topic, byte* payload, unsigned int len) {
    Serial.print("[RECV] ");
    Serial.print(topic);
    Serial.print(" -> ");
    for (unsigned int i = 0; i < len; i++) Serial.print((char)payload[i]);
    Serial.println();
}

// ---------- NTP ----------
void syncTime() {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    Serial.print("Dong bo NTP");
    int tries = 0;
    while (time(nullptr) < 1700000000 && tries < 30) {
        delay(1000);
        Serial.print(".");
        tries++;
    }
    Serial.println();
    Serial.println(time(nullptr) < 1700000000 ? "NTP THAT BAI!" : "NTP OK");
}

// ---------- WiFi ----------
void connectWiFi() {
    Serial.print("Ket noi WiFi");
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    Serial.print("WiFi OK, IP: ");
    Serial.println(WiFi.localIP());
}

// ---------- MQTT ----------
void connectMQTT() {
    while (!mqtt.connected()) {
        Serial.println("Ket noi AWS IoT Core...");
        if (mqtt.connect(MQTT_CLIENT_ID)) {
            Serial.println("MQTT OK");
            if (mqtt.subscribe(MQTT_TOPIC)) {
                Serial.print("Da subscribe: ");
                Serial.println(MQTT_TOPIC);
            }
        } else {
            Serial.print("MQTT loi, state = ");
            Serial.println(mqtt.state());
            // -2: khong toi duoc endpoint | 5: khong co quyen (policy/cert)
            delay(3000);
        }
    }
}

// ---------- Gui 1 ban tin ----------
bool publishPayload(float t, float h, float p, const char* tag) {
    time_t now = time(nullptr);
    if (now < 1700000000) {
        Serial.println("Chua co gio NTP, khong gui (time se sai).");
        return false;
    }

    String payload = "{";
    payload += "\"device_id\":\"" DEVICE_ID "\",";
    payload += "\"time\":" + String((unsigned long)now) + ",";   // SO, khong co dau nhay
    payload += "\"temperature\":" + String(t, 2) + ",";
    payload += "\"humidity\":" + String(h, 2) + ",";
    payload += "\"pressure\":" + String(p, 2);
    payload += "}";

    Serial.println("--------------------------------");
    Serial.print("[");
    Serial.print(tag);
    Serial.println("] Gui:");
    Serial.println(payload);

    bool ok = mqtt.publish(MQTT_TOPIC, payload.c_str());
    Serial.println(ok ? ">> Publish OK" : ">> Publish THAT BAI");
    if (ok) sentCount++;
    return ok;
}

// ---------- Doc cam bien that ----------
float readPressure() {
    return bmpOk ? bmp.readPressure() / 100.0 : 1008.6;  // hPa, gia neu khong co BMP180
}

void publishReal() {
    TempAndHumidity d = dhtSensor.getTempAndHumidity();
    if (dhtSensor.getStatus() != 0) {
        Serial.println("Loi doc DHT22!");
        return;
    }
    publishPayload(d.temperature, d.humidity, readPressure(), "REAL");
}

// ---------- Lenh test qua Serial ----------
void printStatus() {
    Serial.println("======== STATUS ========");
    Serial.print("WiFi : "); Serial.println(WiFi.status() == WL_CONNECTED ? "OK" : "MAT KET NOI");
    Serial.print("NTP  : "); Serial.println(time(nullptr) > 1700000000 ? "OK" : "CHUA DONG BO");
    Serial.print("Epoch: "); Serial.println((unsigned long)time(nullptr));
    Serial.print("MQTT : "); Serial.println(mqtt.connected() ? "OK" : "MAT KET NOI");
    Serial.print("BMP  : "); Serial.println(bmpOk ? "OK" : "KHONG CO (dung gia tri gia)");
    Serial.print("Da gui: "); Serial.println(sentCount);
    Serial.println("Lenh: n=binh thuong | a=nhiet do cao | h=do am cao | b=ca hai | s=status");
    Serial.println("========================");
}

void testWrongClientId() {
    mqtt.disconnect();
    bool ok = mqtt.connect("weather-station-99");
    Serial.print("[NEG clientId] state = ");
    Serial.println(mqtt.state());
    Serial.println(ok ? "FAIL: ket noi duoc" : "PASS: bi tu choi");
    if (ok) mqtt.disconnect();
}

void testWrongTopic() {
    if (!mqtt.connected()) { Serial.println("Chua ket noi, thu lai sau"); return; }
    mqtt.publish("weather/station-99/telemetry", "{\"test\":\"unauthorized\"}");
    unsigned long t0 = millis();
    while (mqtt.connected() && millis() - t0 < 5000) { mqtt.loop(); delay(10); }
    Serial.println(mqtt.connected() ? "[NEG topic] FAIL: van ket noi"
                                    : "[NEG topic] PASS: bi ngat ket noi");
}

void handleSerial() {
    while (Serial.available()) {
        char c = Serial.read();
        switch (c) {
            case 'n': publishPayload(28.5, 72.0, 1008.6, "TEST-NORMAL"); break;
            case 'a': publishPayload(40.0, 60.0, 1008.6, "TEST-TEMP>38");  break;
            case 'h': publishPayload(30.0, 90.0, 1008.6, "TEST-HUM>85");   break;
            case 'b': publishPayload(41.0, 95.0, 1008.6, "TEST-BOTH");     break;
            case 's': printStatus(); break;
            case 'i': testWrongClientId(); break;
            case 'x': testWrongTopic(); break;
            case 'd': Serial.println("[TEST] Ngat MQTT"); mqtt.disconnect(); break;
            case 'w': Serial.println("[TEST] Ngat WiFi"); WiFi.disconnect(); break;
            default: break;
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);

    dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

    Wire.begin(BMP_SDA, BMP_SCL);
    bmpOk = bmp.begin();
    Serial.println(bmpOk ? "BMP180 OK" : "Khong thay BMP180 -> dung ap suat gia");

    connectWiFi();
    syncTime();

    net.setCACert(AWS_ROOT_CA);
    net.setCertificate(AWS_DEVICE_CERT);
    net.setPrivateKey(AWS_PRIVATE_KEY);

    mqtt.setServer(AWS_IOT_ENDPOINT, MQTT_PORT);
    mqtt.setCallback(onMessage);
    mqtt.setBufferSize(1024);
    mqtt.setKeepAlive(60);
    connectMQTT();
    printStatus();
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) connectWiFi();
    if (!mqtt.connected()) connectMQTT();
    mqtt.loop();

    handleSerial();

    if (millis() - lastPublish >= publishInterval) {
        lastPublish = millis();
        publishReal();
    }
}
