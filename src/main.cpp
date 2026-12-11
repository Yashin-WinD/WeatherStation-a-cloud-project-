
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

// Chan cam bien
#define DHT_PIN 15
#define BMP_SDA 21
#define BMP_SCL 22

// Khoi tao cam bien
DHTesp dhtSensor;
Adafruit_BMP085 bmp;

// Ket noi TLS va MQTT
WiFiClientSecure net;
PubSubClient mqtt(net);

// Bien luu thoi gian gui
unsigned long lastPublish = 0;
const unsigned long publishInterval = 5000;

// Dong bo thoi gian NTP
void syncTime() {
    configTime(0, 0, "pool.ntp.org", "time.google.com");

    Serial.print("Dang dong bo thoi gian");

    time_t now = time(nullptr);

    int attempts = 0;

    while (now < 1700000000 && attempts < 30) {
        delay(1000);
        Serial.print(".");
        now = time(nullptr);
        attempts++;
    }

    Serial.println();

    if (now < 1700000000) {
        Serial.println("Khong dong bo duoc thoi gian!");
    } else {
        Serial.println("Dong bo thoi gian thanh cong!");
    }
}

// Ket noi WiFi
void connectWiFi() {
    Serial.println("Dang ket noi WiFi...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
}

// Cau hinh TLS
void setupTLS() {
    net.setCACert(AWS_ROOT_CA);
    net.setCertificate(AWS_DEVICE_CERT);
    net.setPrivateKey(AWS_PRIVATE_KEY);

    Serial.println("Da cau hinh TLS Certificate!");
}

// Ket noi AWS IoT Core
void connectMQTT() {
    while (!mqtt.connected()) {
        Serial.println("Dang ket noi AWS IoT Core...");

        if (mqtt.connect(MQTT_CLIENT_ID)) {
            Serial.println("MQTT connected!");
        } else {
            Serial.print("MQTT connection failed, state = ");
            Serial.println(mqtt.state());

            delay(3000);
        }
    }
}

// Tao timestamp UTC
String getTimestamp() {
    time_t now = time(nullptr);
    struct tm timeinfo;

    if (now < 1700000000) {
        return "time_not_synced";
    }

    gmtime_r(&now, &timeinfo);

    char buffer[30];

    strftime(
        buffer,
        sizeof(buffer),
        "%Y-%m-%dT%H:%M:%SZ",
        &timeinfo
    );

    return String(buffer);
}

// Doc cam bien va gui du lieu len AWS
void publishSensorData() {

    TempAndHumidity dhtData =
        dhtSensor.getTempAndHumidity();

    if (dhtSensor.getStatus() != 0) {
        Serial.println("Loi doc DHT22!");
        return;
    }

    float temperature = dhtData.temperature;
    float humidity = dhtData.humidity;

    float pressureHpa =
        bmp.readPressure() / 100.0;

    float bmpTemperature =
        bmp.readTemperature();

    // Tao JSON
    String payload = "{";

    payload += "\"device_id\":\"ESP32_Station_01\",";
    payload += "\"temperature\":";
    payload += String(temperature, 2) + ",";
    payload += "\"humidity\":";
    payload += String(humidity, 2) + ",";
    payload += "\"pressure\":";
    payload += String(pressureHpa, 2) + ",";
    payload += "\"bmp_temperature\":";
    payload += String(bmpTemperature, 2) + ",";
    payload += "\"timestamp\":\"";
    payload += getTimestamp();
    payload += "\"";

    payload += "}";

    Serial.println("--------------------------------");
    Serial.println("Du lieu cam bien:");
    Serial.println(payload);

    // Gui MQTT
    bool success = mqtt.publish(
        MQTT_TOPIC,
        payload.c_str()
    );

    if (success) {
        Serial.println("Gui du lieu len AWS thanh cong!");
    } else {
        Serial.println("Gui MQTT that bai!");
    }
}

void setup() {

    Serial.begin(115200);

    // Khoi tao DHT22
    dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

    // Khoi tao BMP180
    Wire.begin(BMP_SDA, BMP_SCL);

    if (!bmp.begin()) {
        Serial.println("Khong tim thay BMP180!");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("BMP180 connected!");
    Serial.println("DHT22 initialized!");

    // Ket noi WiFi
    connectWiFi();

    // Dong bo thoi gian truoc khi TLS
    syncTime();

    // Cau hinh chung chi TLS
    setupTLS();

    // Cau hinh MQTT
    mqtt.setServer(AWS_IOT_ENDPOINT, MQTT_PORT);
    mqtt.setBufferSize(1024);
    mqtt.setKeepAlive(60);

    // Ket noi AWS
    connectMQTT();
}

void loop() {

    // Kiem tra WiFi
    if (WiFi.status() != WL_CONNECTED) {
        connectWiFi();
    }

    // Duy tri ket noi MQTT
    if (!mqtt.connected()) {
        connectMQTT();
    }

    mqtt.loop();

    // Gui du lieu moi 5 giay
    if (millis() - lastPublish >= publishInterval) {

        lastPublish = millis();

        publishSensorData();
    }
}
