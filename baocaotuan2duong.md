Sau khi làm phần cứng thì giờ em sẽ tự cấu hình các dịch vụ liên quan tới AWS theo hướng dẫn tuần 1 mà bạn Bão đã setting
Tiếp theo tụi em sẽ test gửi nhận dữ liệu theo từng máy 

# Cấu hình AWS - WeatherStation

## Chung
- Region: `us-east-1`
- IAM Role: `LabRole` (dùng cho Lambda và IoT Rule, không tạo role mới)
- Không tạo VPC / NAT Gateway
- Tag mọi tài nguyên: `Project` = `WeatherStation-IoT`, `Owner` = `BaoAndDuong`

## DynamoDB
- Table: `WeatherStation`
- Capacity mode: On-Demand
- Partition key: `device_id` (String)
- Sort key: `time` (Number)

## S3
**Bucket 1: `weather-station-aws-2026-duong`**
- Block all public access: ON
- Key lưu file: `raw/${parse_time("yyyy/MM/dd", timestamp())}/${device_id}_${time}.json`

**Bucket 2: `weather-station-dashboard-duong`**
- Block all public access: OFF
- Static website hosting: Enable, index document `index.html`
- Bucket policy: Allow `s3:GetObject`, Principal `*`, Resource `arn:aws:s3:::weather-station-dashboard/*`

## SNS
- Topic: `WeatherAlerts` (Standard)
- ARN:`arn:aws:sns:us-east-1:177217915540:WeatherAlerts:f89fe992-a7ad-41e9-9180-11367f956eeb`
- Subscription: Protocol `Email`, Endpoint `ngocduongvo6@gmail.com`, Status `Confirmed`

## Lambda (Python 3.12, Role `LabRole`)
**`WeatherAlertHandler`**
- Trigger: IoT Rule `WeatherTelemetryRule`
- `SNS_TOPIC_ARN` = `arn:aws:sns:us-east-1:961193603285:WeatherAlerts`
- `TEMP_THRESHOLD` = `38`
- `HUMIDITY_THRESHOLD` = `85`

**`WeatherApiHandler`**
- Trigger: API Gateway `GET /telemetry`
- `TABLE_NAME` = `WeatherStation`

## API Gateway
- Type: HTTP API, name `WeatherStationAPI`
- Stage: `$default`, Auto-deploy ON
- Route: `GET
## AWS CORE IOT
Thing name: Esp32_WeatherStation
EndPoint: ano23prthw5s9-ats.iot.us-east-1.amazonaws.com
# Test
![alt text](image-2.png)
![alt text](image-3.png)

