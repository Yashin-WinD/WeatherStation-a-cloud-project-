# BÁO CÁO TIẾN ĐỘ TUẦN 2 – TRIỂN KHAI & KIỂM THỬ CÁC TÍNH NĂNG CỐT LÕI TRÊN AWS

- **Môn học:** Điện toán đám mây (Cloud Computing) – Đợt 2, HK1 2026–2027
- **Đề tài:** Hệ thống trạm quan trắc thời tiết sử dụng ESP32 kết nối AWS IoT Core *(Nhóm Integration & IoT)*
- **Thành viên thực hiện:** Lê Trần Hoài Bão (`24110164`)
- **Môi trường triển khai:** AWS Academy Learner Lab · Region `us-east-1` · IAM `LabRole` · Tags: `Project = WeatherStation-IoT`, `Owner = BaoAndDuong`

---

## 1. Triển khai & Chuẩn hóa 2 hàm AWS Lambda

### 1.1. Hàm `WeatherAlertHandler` (Kiểm tra ngưỡng & Gửi cảnh báo SNS)

- **Trigger:** AWS IoT Rule `WeatherTelemetryRule` (`SELECT * FROM 'weather/+/telemetry'`)
- **Environment Variables:**
  - `SNS_TOPIC_ARN`: `arn:aws:sns:us-east-1:961193603285:WeatherAlerts`
  - `TEMP_THRESHOLD`: `38`
  - `HUMIDITY_THRESHOLD`: `85`

```python
import json
import os
import boto3

sns = boto3.client("sns")
SNS_TOPIC_ARN = os.environ["SNS_TOPIC_ARN"]
TEMP_THRESHOLD = float(os.environ.get("TEMP_THRESHOLD", "38"))
HUMIDITY_THRESHOLD = float(os.environ.get("HUMIDITY_THRESHOLD", "85"))


def lambda_handler(event, context):
    print("Received telemetry:", json.dumps(event))
    device_id = event.get("device_id", "unknown")
    record_time = event.get("time", event.get("timestamp", 0))
    temp = float(event.get("temperature", 0))
    hum = float(event.get("humidity", 0))
    pressure = float(event.get("pressure", 0))

    alerts = []
    if temp > TEMP_THRESHOLD:
        alerts.append(f"Nhiệt độ cao: {temp}°C (ngưỡng > {TEMP_THRESHOLD}°C)")
    if hum > HUMIDITY_THRESHOLD:
        alerts.append(f"Độ ẩm cao: {hum}% (ngưỡng > {HUMIDITY_THRESHOLD}%)")

    if alerts:
        sns.publish(
            TopicArn=SNS_TOPIC_ARN,
            Subject=f"[CẢNH BÁO THỜI TIẾT] Trạm {device_id}",
            Message=(
                f"Trạm: {device_id}\nThời gian (Unix): {record_time}\n"
                f"Nhiệt độ: {temp}°C | Độ ẩm: {hum}% | Áp suất: {pressure} hPa\n\n"
                f"Cảnh báo:\n- " + "\n- ".join(alerts)
            ),
        )
        print("SNS alert published:", alerts)
        return {"status": "ALERT_SENT", "alerts": alerts}

    print("Telemetry normal.")
    return {"status": "OK"}
```

### 1.2. Hàm `WeatherApiHandler` (Truy vấn DynamoDB & Trả JSON + CORS)

- **Trigger:** Amazon API Gateway `WeatherStationAPI` (`GET /telemetry`)
- **Environment Variables:**
  - `TABLE_NAME`: `WeatherStation`

```python
import json
import os
from decimal import Decimal
import boto3
from boto3.dynamodb.conditions import Key

dynamodb = boto3.resource("dynamodb")
table = dynamodb.Table(os.environ.get("TABLE_NAME", "WeatherStation"))


class DecimalEncoder(json.JSONEncoder):
    def default(self, obj):
        if isinstance(obj, Decimal):
            return int(obj) if obj % 1 == 0 else float(obj)
        return super().default(obj)


def lambda_handler(event, context):
    params = event.get("queryStringParameters") or {}
    device_id = params.get("device_id", "weather-station-01")
    limit = max(1, min(int(params.get("limit", 20)), 100))

    resp = table.query(
        KeyConditionExpression=Key("device_id").eq(device_id),
        ScanIndexForward=False,
        Limit=limit,
    )
    items = resp.get("Items", [])
    items.reverse()

    return {
        "statusCode": 200,
        "headers": {
            "Content-Type": "application/json",
            "Access-Control-Allow-Origin": "*",
            "Access-Control-Allow-Methods": "GET,OPTIONS",
            "Access-Control-Allow-Headers": "content-type",
        },
        "body": json.dumps(items, cls=DecimalEncoder),
    }
```

---

## 2. Kiểm thử Ingestion & Lưu trữ (Luồng bình thường)

- **Công cụ kiểm thử:** AWS IoT Core → MQTT Test Client
- **Topic:** `weather/station-01/telemetry`
- **Payload kiểm thử (dưới ngưỡng cảnh báo):**

```json
{
  "device_id": "weather-station-01",
  "time": 1766040000,
  "temperature": 29.4,
  "humidity": 68.0,
  "pressure": 1009.2
}
```

- **Kết quả kiểm thử:**
  - Bảng **DynamoDB (`WeatherStation`)** đã tiếp nhận và cập nhật thành công bản ghi mới (`time = 1766040000`).
  - Do các thông số nằm trong ngưỡng an toàn (`temperature <= 38°C`, `humidity <= 85%`), hệ thống **không gửi email cảnh báo** qua SNS đúng như thiết kế.

![Kết quả lưu bản ghi bình thường trên DynamoDB](image/baocaotuanBao/1797573691267.png)

---

## 3. Kiểm thử Cảnh báo SNS, CloudWatch & API Gateway (Luồng vượt ngưỡng)

- **Topic:** `weather/station-01/telemetry`
- **Payload kiểm thử (vượt ngưỡng nhiệt độ `39.8°C > 38°C`):**

```json
{
  "device_id": "weather-station-01",
  "time": 1766040120,
  "temperature": 39.8,
  "humidity": 74.5,
  "pressure": 1006.4
}
```

### 3.1. Kết quả lưu trữ trên DynamoDB (`WeatherStation`)

Bản ghi vượt ngưỡng (`time = 1766040120`) đã được `WeatherTelemetryRule` ghi thành công vào bảng `WeatherStation`:

![Bản ghi vượt ngưỡng trên DynamoDB](image/baocaotuanBao/1797574214809.png)

### 3.2. Kết quả cảnh báo Email qua Amazon SNS (`WeatherAlerts`)

Hàm `WeatherAlertHandler` phát hiện nhiệt độ vượt ngưỡng và kích hoạt SNS gửi email cảnh báo tức thời về hộp thư quản trị:

![Email cảnh báo vượt ngưỡng từ Amazon SNS](image/baocaotuanBao/1797574245816.png)

### 3.3. Giám sát nhật ký CloudWatch & Kiểm thử API Gateway

Kiểm tra log thực thi trên **Amazon CloudWatch** và gọi trực tiếp endpoint `https://dpdzcpxtb2.execute-api.us-east-1.amazonaws.com/telemetry`:

![Nhật ký thực thi trên CloudWatch](image/baocaotuanBao/1797574455027.png)

![Kiểm thử truy vấn API Gateway trả về dữ liệu JSON](image/baocaotuanBao/1797574542441.png)

---

## 4. Triển khai & Kiểm thử Web Dashboard trên Amazon S3

- **Mã nguồn:** [`dashboard/index.html`](./dashboard/index.html)
- **Triển khai:** Upload lên bucket **`weather-station-dashboard`** (Static Website Hosting).
- **Kết quả:** Giao diện kết nối thành công tới `WeatherStationAPI`, hiển thị đầy đủ thẻ thông số hiện tại, 2 biểu đồ thời gian thực, bảng lịch sử bản tin và thanh cảnh báo vượt ngưỡng:

![Giao diện Web Dashboard hiển thị dữ liệu thực tế từ AWS](image/baocaotuanBao/1797575095663.png)
