# Weather Station IoT – ESP32 & AWS Serverless

> **Đề tài:** A Weather Station with a Real ESP32/Raspberry Pi Connected to AWS IoT Core *(Group: Integration & IoT)*
> **Môn học:** Điện toán đám mây (Cloud Computing) – Đợt 2, HK1 2026–2027
> **Giảng viên hướng dẫn:** Huỳnh Xuân Phụng

## Thành viên nhóm

| STT | Họ và tên                   | MSSV         |
| --- | ------------------------------ | ------------ |
| 1   | **Lê Trần Hoài Bão** | `24110164` |
| 2   | **Võ Ngọc Dương**    | `24110188` |

---

## Giới thiệu dự án

Hệ thống trạm quan trắc thời tiết sử dụng **ESP32** (mô phỏng trên **Wokwi / PlatformIO**) kết nối bảo mật lên **AWS IoT Core** qua giao thức **MQTT + Mutual TLS (mTLS, cổng 8883)**. Toàn bộ hạ tầng đám mây được xây dựng theo kiến trúc **Serverless** trên **AWS Academy Learner Lab** (`us-east-1`, `LabRole`, không cần VPC/NAT Gateway) nhằm thu thập, lưu trữ, cảnh báo vượt ngưỡng tức thời và hiển thị biểu đồ thời gian thực trên Web Dashboard.

---

## Kiến trúc hệ thống

```mermaid
flowchart LR
    subgraph EDGE["Edge / Mô phỏng Wokwi"]
        DHT22["DHT22 (GPIO 15)"] --> ESP32["ESP32 DevKit v1\n(mTLS X.509)"]
        BMP180["BMP180 (I2C 21/22)"] --> ESP32
    end

    subgraph AWS["AWS Cloud (us-east-1 · Serverless · LabRole)"]
        IOT["AWS IoT Core\nThing: Esp32_WeatherStation"] --> RULE["WeatherTelemetryRule\nSELECT * FROM 'weather/+/telemetry'"]
        RULE --> S3RAW["S3 Data Lake\nweather-station-aws-2026"]
        RULE --> DDB["DynamoDB\nWeatherStation"]
        RULE --> LALERT["Lambda\nWeatherAlertHandler"]
        LALERT -->|"Temp > 38°C / Hum > 85%"| SNS["Amazon SNS\nWeatherAlerts"]
        S3WEB["S3 Static Web\nweather-station-dashboard"] -->|"GET /telemetry"| APIGW["API Gateway\nWeatherStationAPI"]
        APIGW --> LAPI["Lambda\nWeatherApiHandler"]
        LAPI -->|"Query"| DDB
    end

    ESP32 -->|"MQTT + mTLS :8883\nweather/station-01/telemetry"| IOT
    USER["Người dùng"] -->|"HTTPS"| S3WEB
    SNS -.->|"Email Alert"| ADMIN["Quản trị viên"]
```

---

## Tổng hợp tài nguyên AWS đã triển khai

- **Region:** `us-east-1` (N. Virginia) · **IAM Role:** `LabRole`
- **Tags chuẩn:** `Project = WeatherStation-IoT`, `Owner = BaoAndDuong`

| Dịch vụ AWS                   | Tên tài nguyên              | Cấu hình chính                                                                                        |
| ------------------------------- | ------------------------------ | -------------------------------------------------------------------------------------------------------- |
| **AWS IoT Core**          | Thing `Esp32_WeatherStation` | Topic `weather/station-01/telemetry`, Policy `WeatherStation01Policy`, Rule `WeatherTelemetryRule` |
| **Amazon DynamoDB**       | `WeatherStation`             | On-Demand · PK: `device_id` (`String`), SK: `time` (`Number`)                                   |
| **Amazon S3 (Data Lake)** | `weather-station-aws-2026`   | Block all public access: ON · Lưu `raw/YYYY/MM/DD/*.json`                                            |
| **Amazon S3 (Dashboard)** | `weather-station-dashboard`  | Static Website Hosting (`index.html`) · Public `s3:GetObject`                                       |
| **AWS Lambda**            | `WeatherAlertHandler`        | Kiểm tra ngưỡng (`temperature > 38` / `humidity > 85`) → gọi SNS                                |
| **AWS Lambda**            | `WeatherApiHandler`          | `Query` N bản ghi mới nhất từ `WeatherStation` trả JSON + CORS                                  |
| **Amazon SNS**            | `WeatherAlerts`              | Standard Topic · Email Subscription đã `Confirmed`                                                  |
| **Amazon API Gateway**    | `WeatherStationAPI`          | HTTP API · Stage `$default` · Route `GET /telemetry` (CORS ON)                                     |
| **Amazon CloudWatch**     | Log Groups                     | Tự động ghi log thực thi Lambda & giám sát kết nối MQTT                                          |

## Phần cứng & Lược đồ dữ liệu (Telemetry JSON)

- **Vi điều khiển:** ESP32 DevKit v1 (`esp32doit-devkit-v1`, PlatformIO + Arduino framework)
- **Cảm biến:**
  - **DHT22** (Nhiệt độ °C, Độ ẩm %) → `GPIO 15`
  - **BMP180** (Áp suất hPa, giao tiếp I2C) → `SDA: GPIO 21`, `SCL: GPIO 22`
- **Định dạng bản tin JSON gửi lên `weather/station-01/telemetry`:**

```json
{
  "device_id": "weather-station-01",
  "time": 1765353600,
  "temperature": 28.5,
  "humidity": 72.0,
  "pressure": 1008.6
}
```

## Tài liệu liên quan

- [Báo cáo tiến độ &amp; Kiến trúc hệ thống (`knowledge.md`)](./knowledge.md)
- [Thông số cấu hình AWS &amp; Bằng chứng triển khai (`requirements.md`)](./requirements.md)
