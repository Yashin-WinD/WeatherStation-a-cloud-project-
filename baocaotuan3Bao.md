# BÁO CÁO TIẾN ĐỘ TUẦN 3 – MONITORING, SECURITY HARDENING & AUTOMATION / IaC

- **Môn học:** Điện toán đám mây (Cloud Computing) – Đợt 2, HK1 2026–2027
- **Đề tài:** Hệ thống trạm quan trắc thời tiết sử dụng ESP32 kết nối AWS IoT Core *(Nhóm Integration & IoT)*
- **Thành viên thực hiện:** Lê Trần Hoài Bão (`24110164`)
- **Môi trường triển khai:** AWS Academy Learner Lab · Region `us-east-1` · IAM `LabRole` · Tags: `Project = WeatherStation-IoT`, `Owner = BaoAndDuong`

---

## 1. Giám sát tập trung với Amazon CloudWatch Dashboard

Xây dựng bảng giám sát **`WeatherStation-Monitoring`** tổng hợp 4 nhóm chỉ số (metrics) quan trọng của toàn bộ luồng dữ liệu Serverless:

| Widget                                        | Dịch vụ AWS                                               | Chỉ số theo dõi (Metrics)                                  |
| --------------------------------------------- | ----------------------------------------------------------- | ------------------------------------------------------------- |
| **1. IoT Core – Ingestion & Rules**    | AWS IoT Core                                                | `Connect.Success`, `PublishIn.Success`, `RulesExecuted` |
| **2. Lambda – Alert & API**            | AWS Lambda (`WeatherAlertHandler`, `WeatherApiHandler`) | `Invocations`, `Errors`, `Duration`                     |
| **3. DynamoDB – WeatherStation**       | Amazon DynamoDB                                             | `ConsumedReadCapacityUnits`, `ConsumedWriteCapacityUnits` |
| **4. API Gateway – WeatherStationAPI** | Amazon API Gateway (`dpdzcpxtb2`)                         | `Count`, `4xx`, `5xx`, `Latency`                      |

![CloudWatch Dashboard WeatherStation-Monitoring](image/baocaotuan3Bao/1798171268775.png)

---

## 2. CloudWatch Alarms, Log Retention & Logs Insights

### 2.1. Cảnh báo lỗi vận hành (CloudWatch Alarm → Amazon SNS)

- **Tên Alarm:** `WeatherAlertHandler-ErrorAlarm`
- **Metric:** `AWS/Lambda` → `Errors` của hàm `WeatherAlertHandler` (`Statistic: Sum`, `Period: 5 minutes`)
- **Điều kiện kích hoạt:** `Errors >= 1`
- **Hành động (Notification):** Tự động gửi email cảnh báo qua SNS Topic **`WeatherAlerts`** (`lebao2006dh@gmail.com`).

![CloudWatch Alarm WeatherAlertHandler-ErrorAlarm](image/baocaotuan3Bao/1798171407316.png)

### 2.2. Tối ưu chi phí lưu nhật ký (Log Retention)

- Thiết lập thời gian lưu trữ **7 ngày (1 week)** cho cả 2 Log Groups `/aws/lambda/WeatherAlertHandler` và `/aws/lambda/WeatherApiHandler` thay vì giữ vĩnh viễn mặc định.

![CloudWatch Log Groups Retention 7 ngày](image/baocaotuan3Bao/1798171481941.png)

### 2.3. Truy vấn nhật ký với CloudWatch Logs Insights

Sử dụng truy vấn sau trên `/aws/lambda/WeatherAlertHandler` để lọc nhanh các bản tin telemetry và sự kiện gửi cảnh báo SNS:

```text
fields @timestamp, @message
| filter @message like /SNS alert published|Received telemetry/
| sort @timestamp desc
| limit 20
```

![Kết quả truy vấn CloudWatch Logs Insights](image/baocaotuan3Bao/1798171520217.png)

---

## 3. Tăng cường bảo mật đám mây (Cloud Security Hardening)

### 3.1. Siết CORS & Bật Throttling trên API Gateway (`WeatherStationAPI`)

- **Siết chặt CORS:** Thay đổi `Access-Control-Allow-Origin` từ `*` về duy nhất nguồn hợp lệ là S3 Static Website:
  `http://weather-station-dashboard.s3-website-us-east-1.amazonaws.com`

![Cấu hình CORS trên WeatherStationAPI](image/baocaotuan3Bao/1798171621740.png)

- **Cập nhật Lambda `WeatherApiHandler`** ([`lambda/weather_api_handler.py`](./lambda/weather_api_handler.py)): Gỡ các header `Access-Control-Allow-*` hardcode để API Gateway quản lý tập trung, chặn hoàn toàn request từ các domain trái phép:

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

    try:
        limit = max(1, min(int(params.get("limit", 20)), 100))
    except ValueError:
        limit = 20

    resp = table.query(
        KeyConditionExpression=Key("device_id").eq(device_id),
        ScanIndexForward=False,
        Limit=limit,
    )
    items = resp.get("Items", [])
    items.reverse()

    # CORS is enforced centrally by API Gateway HTTP API (WeatherStationAPI)
    return {
        "statusCode": 200,
        "headers": {
            "Content-Type": "application/json",
        },
        "body": json.dumps(items, cls=DecimalEncoder),
    }
```

- **Bật Throttling trên stage `$default`:** Giới hạn **`Rate limit = 10 req/s`**, **`Burst limit = 20`** nhằm chống spam request làm phát sinh chi phí DynamoDB/Lambda.

![Cấu hình Throttling trên stage $default](image/baocaotuan3Bao/1798171989623.png)

### 3.2. Cấu hình Error Action cho IoT Rule (`WeatherTelemetryRule`)

- Bổ sung **Error action** đẩy các bản tin lỗi định tuyến sang S3 bucket **`weather-station-aws-2026`** với khóa **`errors/${timestamp()}.json`** (ACL `private`, sử dụng `LabRole`), giúp không bị mất dấu dữ liệu khi có sự cố ghi DynamoDB/Lambda.

![Cấu hình Error Action trên WeatherTelemetryRule](image/baocaotuan3Bao/1798172131532.png)

### 3.3. Xác minh bảo mật Amazon S3 Data Lake (`weather-station-aws-2026`)

- **Block all public access:** Đang bật **On** (kiểm chứng truy cập công khai trả về `HTTP 403 Forbidden`).

![Block all public access trên weather-station-aws-2026](image/baocaotuan3Bao/1798172192578.png)

- **Default encryption:** Đang bật mã hóa phía máy chủ **SSE-S3 (`AES256`)**.

![Default encryption SSE-S3 trên weather-station-aws-2026](image/baocaotuan3Bao/1798172241939.png)

---

## 4. Infrastructure as Code (AWS CloudFormation)

Xây dựng template IaC tại [`iac/template.yaml`](./iac/template.yaml) cho phép tái lập toàn bộ kiến trúc Serverless của hệ thống chỉ trong một lần triển khai trên **AWS Academy Learner Lab** (nhận `LabRoleArn` qua Parameter để tuân thủ giới hạn không tạo mới IAM Role và dùng prefix `weather-station-iac` tách biệt với hệ thống đang chạy):

- **Tài nguyên định nghĩa trong template:**

  1. `AWS::DynamoDB::Table` (`PAY_PER_REQUEST`, `device_id` + `time`).
  2. `AWS::S3::Bucket` Data Lake (Block Public Access + SSE-S3 + Lifecycle Rule `raw/`).
  3. `AWS::S3::Bucket` + `AWS::S3::BucketPolicy` Static Website Hosting.
  4. `AWS::SNS::Topic` + `AWS::SNS::Subscription` (Email).
  5. 2 hàm `AWS::Lambda::Function` (`alert-handler`, `api-handler`) + 2 `AWS::Logs::LogGroup` (Retention 7 ngày).
  6. `AWS::ApiGatewayV2::Api` + Integration + Route `GET /telemetry` + Stage `$default` (CORS chặt + Throttling 10/20).
  7. `AWS::IoT::TopicRule` (3 Actions + Error Action S3).
  8. `AWS::CloudWatch::Alarm` (Lambda `Errors >= 1` → SNS).

![CloudFormation Stack CREATE_COMPLETE](image/baocaotuan3Bao/1798172381257.png)

![CloudFormation Stack Resources](image/baocaotuan3Bao/1798172392760.png)

![CloudFormation Stack Outputs](image/baocaotuan3Bao/1798172406666.png)

---

## 5. Tự động hóa vận hành (S3 Lifecycle Rule & Script Kiểm thử)

### 5.1. S3 Lifecycle Rule (`ArchiveRawTelemetry`)

- Tạo quy tắc vòng đời trên bucket **`weather-station-aws-2026`** áp dụng cho tiền tố **`raw/`**:

  - Sau **30 ngày:** Tự động chuyển các tệp JSON thô sang lớp lưu trữ tiết kiệm chi phí (`Standard-IA` / `Glacier Instant Retrieval`).
  - Sau **365 ngày:** Tự động xóa các đối tượng hết hạn để kiểm soát dung lượng lâu dài.

![S3 Lifecycle Rule ArchiveRawTelemetry](image/baocaotuan3Bao/1798172491774.png)

### 5.2. Script PowerShell tự động kiểm thử hệ thống & bảo mật

Xây dựng script [`scripts/verify_aws.ps1`](./scripts/verify_aws.ps1) kiểm tra đồng thời 5 hạng mục bằng 1 lệnh:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\verify_aws.ps1
```

| STT | Hạng mục kiểm thử tự động    | Kết quả kỳ vọng                                                                     |  Trạng thái  |
| --- | ----------------------------------- | --------------------------------------------------------------------------------------- | :------------: |
| 1   | API Gateway `GET /telemetry`      | `HTTP 200 OK`, trả về bản ghi mới nhất từ DynamoDB                              | **PASS** |
| 2   | CORS Positive (Origin S3 Dashboard) | Trả về đúng `http://weather-station-dashboard.s3-website-us-east-1.amazonaws.com` | **PASS** |
| 3   | CORS Negative (Origin trái phép)  | Không trả header `Access-Control-Allow-Origin` (bị chặn)                          | **PASS** |
| 4   | S3 Static Website Dashboard         | `HTTP 200 OK`, trang Dashboard hoạt động                                           | **PASS** |
| 5   | S3 Data Lake Public Access Block    | `HTTP 403 Forbidden`, chặn truy cập công khai                                      | **PASS** |

![Kết quả chạy scripts/verify_aws.ps1 đạt 5/5 PASS](image/baocaotuan3Bao/1798172543285.png)
