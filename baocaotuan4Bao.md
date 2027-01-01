# BÁO CÁO TIẾN ĐỘ TUẦN 4 – ĐỒNG BỘ HỆ THỐNG, TỐI ƯU CHI PHÍ & HOÀN THIỆN

- **Môn học:** Điện toán đám mây (Cloud Computing) – Đợt 2, HK1 2026–2027
- **Đề tài:** Hệ thống trạm quan trắc thời tiết sử dụng ESP32 kết nối AWS IoT Core *(Nhóm Integration & IoT)*
- **Thành viên thực hiện:** Lê Trần Hoài Bão (`24110164`)
- **Tài khoản AWS Learner Lab:** `961193603285` · Region `us-east-1` · IAM `LabRole` · Tags: `Project = WeatherStation-IoT`, `Owner = BaoAndDuong`

---

## 1. Mục tiêu Tuần 4

- Hoàn thiện môi trường giả lập **PlatformIO + Wokwi**, đồng bộ mã nguồn firmware giữa 2 nhánh (`byBao` và `byDuong`) và bổ sung bộ dữ liệu mẫu để trực quan hóa đầy đủ biểu đồ trên Web Dashboard.
- Nâng cấp hàm Lambda `WeatherAlertHandler` bổ sung cơ chế **Cooldown 300 giây** chống spam email SNS và tổng hợp phân tích **tối ưu chi phí (Cost Optimization)** trên AWS Academy Learner Lab.
- Đối chiếu đồng bộ toàn bộ cấu hình AWS giữa 2 tài khoản thành viên và chuẩn hóa kho lưu trữ Git (`main`).

---

## 2. Đồng bộ Firmware ESP32/Wokwi & Bổ sung dữ liệu Dashboard

### 2.1. Đồng bộ mã nguồn & Khắc phục lỗi kết nối giả lập

- Đồng bộ [`src/main.cpp`](./src/main.cpp) và [`include/aws_config.h`](./include/aws_config.h) với bản nâng cấp mới nhất của nhóm:
  - Chỉnh sửa cấu hình mạng ảo `WIFI_SSID = "Wokwi-GUEST"` (mật khẩu trống `""`), khắc phục lỗi ESP32 không kết nối được Access Point trên Wokwi.
  - Chuẩn hóa trường `"time"` dạng số nguyên Unix Epoch (bỏ dấu ngoặc kép thừa) khớp Sort Key bảng DynamoDB `WeatherStation`.
  - Tích hợp đầy đủ bộ lệnh điều khiển qua Serial Monitor (`n`, `a`, `h`, `b`, `s`, `i`, `x`, `d`, `w`) và callback `[RECV]` xác nhận Subscribe/Receive.
  - Tăng cường bảo mật Git: thêm `include/aws_cert.h` vào [`.gitignore`](./.gitignore) và gỡ khỏi Git index (`git rm --cached`) để khóa riêng X.509 chỉ lưu cục bộ.

### 2.2. Bổ sung dữ liệu mẫu trực quan hóa Web Dashboard

- Tạo bộ dữ liệu mẫu gồm 12 bản tin thời tiết nối tiếp theo đường cong nhiệt độ/độ ẩm/áp suất trong ngày tại [`scripts/sample_telemetry.json`](./scripts/sample_telemetry.json) và chạy Wokwi đẩy dữ liệu trực tiếp lên AWS IoT Core giúp biểu đồ trên S3 Dashboard hiển thị trực quan, liên tục.

![1798777026808](image/baocaotuan4Bao/1798777026808.png)

<!-- Chèn ảnh Evidence 1: Wokwi chạy live kết nối AWS IoT Core & biểu đồ Web Dashboard đầy đủ dữ liệu -->

---

## 3. Tối ưu chi phí trên AWS (Cost Optimization)

### 3.1. Nâng cấp `WeatherAlertHandler` với cơ chế Alert Cooldown 300 giây

Để tránh gọi `sns.publish()` liên tục gây lãng phí tài nguyên và spam hộp thư khi cảm biến duy trì trạng thái vượt ngưỡng qua nhiều chu kỳ, cập nhật [`lambda/weather_alert_handler.py`](./lambda/weather_alert_handler.py) bổ sung biến môi trường `COOLDOWN_SECONDS = 300` (5 phút):

```python
import json
import os
import time
import boto3

sns = boto3.client("sns")
SNS_TOPIC_ARN = os.environ["SNS_TOPIC_ARN"]
TEMP_THRESHOLD = float(os.environ.get("TEMP_THRESHOLD", "38"))
HUMIDITY_THRESHOLD = float(os.environ.get("HUMIDITY_THRESHOLD", "85"))
COOLDOWN_SECONDS = int(os.environ.get("COOLDOWN_SECONDS", "300"))

LAST_ALERT_TIME = {}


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
        now = time.time()
        last_sent = LAST_ALERT_TIME.get(device_id, 0)
        elapsed = now - last_sent

        if elapsed < COOLDOWN_SECONDS:
            remaining = int(COOLDOWN_SECONDS - elapsed)
            print(f"Cooldown active for {device_id}. Skipping SNS ({remaining}s remaining).")
            return {
                "status": "COOLDOWN_SKIPPED",
                "device_id": device_id,
                "remaining_seconds": remaining,
                "alerts": alerts,
            }

        sns.publish(
            TopicArn=SNS_TOPIC_ARN,
            Subject=f"[CẢNH BÁO THỜI TIẾT] Trạm {device_id}",
            Message=(
                f"Trạm: {device_id}\nThời gian (Unix): {record_time}\n"
                f"Nhiệt độ: {temp}°C | Độ ẩm: {hum}% | Áp suất: {pressure} hPa\n\n"
                f"Cảnh báo:\n- " + "\n- ".join(alerts)
            ),
        )
        LAST_ALERT_TIME[device_id] = now
        print("SNS alert published:", alerts)
        return {"status": "ALERT_SENT", "device_id": device_id, "alerts": alerts}

    print("Telemetry normal.")
    return {"status": "OK", "device_id": device_id}
```

- **Kết quả kiểm chứng Cooldown:** Khi gửi liên tiếp 2 bản tin vượt ngưỡng (`temperature > 38°C`), lần đầu trả về `"status": "ALERT_SENT"` (gửi email), lần thứ hai trong vòng 5 phút trả về `"status": "COOLDOWN_SKIPPED"` (bỏ qua gửi trùng).

<!-- Chèn ảnh Evidence 2: Cấu hình COOLDOWN_SECONDS = 300 & kết quả ALERT_SENT / COOLDOWN_SKIPPED -->

### 3.2. Phân tích tối ưu chi phí toàn hệ thống

| STT | Giải pháp tối ưu chi phí                    | Cách triển khai thực tế                                                         | Hiệu quả                                            |
| :-: | ------------------------------------------------ | ----------------------------------------------------------------------------------- | ----------------------------------------------------- |
|  1  | **100% Serverless (No EC2/VPC/NAT)**       | Không khởi tạo EC2, RDS hay NAT Gateway                                          | Loại bỏ ~$40/tháng chi phí chạy rỗi (idle cost) |
|  2  | **DynamoDB On-Demand + `Query`**         | `PAY_PER_REQUEST`, khóa `device_id` + `time` dùng `Query` thay `Scan`   | Chỉ trả theo lượt đọc/ghi thực tế             |
|  3  | **HTTP API Gateway + Throttling**          | Dùng HTTP API (rẻ hơn ~70% REST API) + giới hạn `10 req/s`, `Burst 20`     | Tối ưu phí API và chống spam request             |
|  4  | **S3 Lifecycle (`ArchiveRawTelemetry`)** | Tự chuyển `raw/` sang lớp lưu trữ lạnh sau 30 ngày, tự xóa sau 365 ngày | Kiểm soát dung lượng Data Lake dài hạn          |
|  5  | **CloudWatch Log Retention**               | Giới hạn lưu trữ 7 ngày thay vì giữ vĩnh viễn                              | Tránh tích lũy chi phí lưu log                   |
|  6  | **Lambda Alert Cooldown (`300s`)**       | Tối đa 1 email cảnh báo / 5 phút cho mỗi trạm                                | Giảm số lần gọi `sns.publish()`                 |

- **Đối chiếu ngân sách thực tế:** Kiểm tra thanh ngân sách trên **AWS Academy Learner Lab** ghi nhận chi phí tiêu tốn gần như bằng **`$0.00`** trong toàn bộ quá trình triển khai.

<!-- Chèn ảnh Evidence 3: Ngân sách sử dụng thực tế trên AWS Academy Learner Lab -->

---

## 4. Đối chiếu đồng bộ cấu hình AWS & Quản lý Git

- Đối chiếu toàn bộ cấu hình AWS giữa tài khoản Bão (`961193603285`) và tài khoản Dương (`177217915540`): xác nhận đồng nhất 100% về Region (`us-east-1`), IAM (`LabRole`), Tags (`Project = WeatherStation-IoT`, `Owner = BaoAndDuong`), bảng DynamoDB (`WeatherStation`), SNS (`WeatherAlerts`), API Gateway (`WeatherStationAPI`), IoT Core (`Esp32_WeatherStation`, `WeatherStation01Policy`, `WeatherTelemetryRule`) và logic Lambda Cooldown `300s`.
- Đưa có chọn lọc các file mã nguồn dùng chung (`.gitignore`, `include/aws_config.h`, `src/main.cpp`, `scripts/sample_telemetry.json`, `lambda/weather_alert_handler.py`) lên nhánh `main`, giữ sạch báo cáo cá nhân theo từng nhánh thành viên (`byBao`, `byDuong`) và đảm bảo không lộ khóa bí mật.

---

## 5. Tổng hợp Workload Tuần 4 – Lê Trần Hoài Bão (`24110164`)

| STT | Hạng mục công việc                                              | Nội dung chi tiết & Đầu ra                                                                                                                                                                              |    Số giờ    |
| :-: | ------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :-------------: |
|  1  | **Dựng giả lập Wokwi & Đồng bộ Firmware**               | Fix cấu hình `Wokwi-GUEST`, đồng bộ `src/main.cpp` & `include/aws_config.h` với nhánh `byDuong`, ẩn `include/aws_cert.h` khỏi Git và build chạy thực tế trên PlatformIO + Wokwi.    |      1.5h      |
|  2  | **Bổ sung bộ dữ liệu kiểm thử Dashboard**               | Xây dựng bộ dữ liệu mẫu 12 bản tin (`scripts/sample_telemetry.json`) và bơm dữ liệu thực từ Wokwi để trực quan hóa biểu đồ trên S3 Dashboard.                                        |      1.0h      |
|  3  | **Tối ưu chi phí & Nâng cấp Alert Cooldown**             | Cập nhật `COOLDOWN_SECONDS = 300` trong `WeatherAlertHandler`, kiểm chứng `ALERT_SENT`/`COOLDOWN_SKIPPED`, tổng hợp 6 giải pháp tối ưu chi phí và đối chiếu ngân sách Learner Lab. |      1.5h      |
|  4  | **Đối chiếu đồng bộ 2 tài khoản AWS & Quản lý Git** | Kiểm tra đồng bộ cấu hình AWS giữa Bão & Dương, đồng bộ mã nguồn dùng chung lên `main` và hoàn thiện báo cáo tiến độ Tuần 4.                                                    |      1.0h      |
|  5  | **Tổng hợp & hoàn thiện Báo cáo đồ án (.docx)**      | Tổng hợp toàn bộ nội dung, mã nguồn và 34 hình ảnh minh chứng qua 4 tuần thành báo cáo chuẩn khung HCMUTE (`BaoCaoCuoiKy_WeatherStation_IoT_HCMUTE.docx`).                                |      3.0h      |
|    | **Tổng cộng**                                               |                                                                                                                                                                                                             | **8.0h** |
