# AWS & Hardware Configuration Requirements

## 1. General AWS Learner Lab Settings

- **Region:** `us-east-1` (N. Virginia)
- **IAM Role:** `LabRole` (sử dụng chung cho Lambda & IoT Rule Actions, không tạo IAM User/Role mới)
- **Networking:** Không tạo VPC / NAT Gateway (Serverless hoàn toàn)
- **Tags (áp dụng cho mọi tài nguyên):**
  - `Project`: `WeatherStation-IoT`
  - `Owner`: `BaoAndDuong`

---

## 2. Amazon DynamoDB (Hot Storage)

- **Table name:** `WeatherStation`
- **Capacity mode:** On-Demand
- **Primary Key:**
  - **Partition Key:** `device_id` (`String`)
  - **Sort Key:** `time` (`Number`)

---

## 3. Amazon S3

- **Bucket 1 (Data Lake – Dữ liệu thô):** `weather-station-aws-2026`
  - **Block all public access:** ON
  - **Key structure:** `raw/${parse_time("yyyy/MM/dd", timestamp())}/${device_id}_${time}.json`
- **Bucket 2 (Web Dashboard – Static Website Hosting):** `weather-station-dashboard`
  - **Block all public access:** OFF
  - **Static website hosting:** Enabled (`index.html`)
  - **Bucket Policy:** Public Read `s3:GetObject` trên `arn:aws:s3:::weather-station-dashboard/*`

---

## 4. Amazon SNS (Cảnh báo Email)

- **Topic name:** `WeatherAlerts` (Standard)
- **Topic ARN:** `arn:aws:sns:us-east-1:961193603285:WeatherAlerts`
- **Subscription:** `lebao2006dh@gmail.com` (`EMAIL` – Status: `Confirmed`)

---

## 5. AWS Lambda (Python 3.15 · Role: `LabRole`)

- **Function 1:** `WeatherAlertHandler`
  - **Trigger:** AWS IoT Rule (`WeatherTelemetryRule`)
  - **Environment Variables:**
    - `SNS_TOPIC_ARN`: `arn:aws:sns:us-east-1:961193603285:WeatherAlerts`
    - `TEMP_THRESHOLD`: `38`
    - `HUMIDITY_THRESHOLD`: `85`
- **Function 2:** `WeatherApiHandler`
  - **Trigger:** API Gateway (`GET /telemetry`)
  - **Environment Variables:**
    - `TABLE_NAME`: `WeatherStation`

---

## 6. Amazon API Gateway

- **API Type:** HTTP API
- **API Name:** `WeatherStationAPI`
- **Stage:** `$default` (Auto-deploy: ON)
- **Route:** `GET /telemetry` → `WeatherApiHandler`
- **CORS:**
  - `Access-Control-Allow-Origin`: `*`
  - `Access-Control-Allow-Methods`: `GET`, `OPTIONS`
  - `Access-Control-Allow-Headers`: `content-type`
- **Invoke URL:** `https://dpdzcpxtb2.execute-api.us-east-1.amazonaws.com/telemetry`

---

## 7. AWS IoT Core

- **Thing:** `Esp32_WeatherStation`
- **MQTT Topic:** `weather/station-01/telemetry` (Port `8883`, mTLS)
- **Device Data Endpoint:** `a3l54874kxorrh-ats.iot.us-east-1.amazonaws.com`
- **Policy:** `WeatherStation01Policy`
  - `iot:Connect`
  - `iot:Publish`
  - `iot:Receive`
  - `iot:Subscribe`
- **IoT Rules Engine:** `WeatherTelemetryRule`
  - **SQL:** `SELECT * FROM 'weather/+/telemetry'`
  - **Actions (Role: `LabRole`):**
    1. **DynamoDBv2** → Table `WeatherStation`
    2. **Amazon S3** → Bucket `weather-station-aws-2026`, Key `raw/${parse_time("yyyy/MM/dd", timestamp())}/${device_id}_${time}.json`
    3. **AWS Lambda** → Function `WeatherAlertHandler`

---

## 8. Hardware & Telemetry Payload

- **Board:** ESP32 DevKit v1 (PlatformIO / Wokwi)
- **Sensors:**
  - **DHT22** (Nhiệt độ, Độ ẩm) → `GPIO 15`
  - **BMP180** (Áp suất, I2C) → `SDA: GPIO 21`, `SCL: GPIO 22`
- **JSON Payload (khớp khóa chính DynamoDB `device_id` + `time`):**

```json
{
  "device_id": "weather-station-01",
  "time": 1765353600,
  "temperature": 28.5,
  "humidity": 72.0,
  "pressure": 1008.6
}
```

---

## 9. Evidence

### 9.1. Amazon DynamoDB

![DynamoDB Evidence](image/requirements/1796970977178.png)

### 9.2. Amazon S3

![S3 Bucket 1 Evidence](image/requirements/1796971077514.png)

![S3 Bucket 2 Evidence](image/requirements/1796971119194.png)

### 9.3. AWS Lambda

![Lambda Evidence](image/requirements/1796971206684.png)

### 9.4. Amazon SNS

![SNS Topic Evidence](image/requirements/1796971414630.png)

![SNS Subscription / Alert Evidence](image/requirements/1796971483394.png)

### 9.5. Amazon API Gateway

![API Gateway Evidence](image/requirements/1796971543754.png)

### 9.6. AWS IoT Core

![IoT Core Evidence 1](image/requirements/1796971699968.png)

![IoT Core Evidence 2](image/requirements/1796971729689.png)

![IoT Core Evidence 3](image/requirements/1796971875774.png)
