# BÁO CÁO TIẾN ĐỘ TUẦN 4 

**Dự án:** Trạm Quan Trắc Thời Tiết Trên Đám Mây (Weather Station - A Cloud Project)  
**Repository:** `Yashin-WinD/WeatherStation-a-cloud-project-`  
**Sinh viên thực hiện:** Võ Ngọc Dương   
**MSSV:** 24110188  
**Tài khoản AWS Learner Lab:** `1772-1791-5540`  
**Khu vực triển khai (Region):** `us-east-1` (United States - N. Virginia)  
**Tổng thời gian làm việc tuần 4:** **8.0 giờ**

---

## 1. Mục tiêu tuần 4

- Tối ưu chi phí lưu trữ và vận hành trên AWS Learner Lab (S3 Lifecycle, CloudWatch Logs Retention, Lambda Alert Cooldown).).
- Kiểm tra chi phí cuối kỳ, chuẩn bị dọn dẹp tài nguyên 

---

## 2. Chi tiết các công việc đã thực hiện & Bảng phân bổ thời gian (Worklog)

| STT | Hạng mục công việc | Chi tiết thực hiện | Thời gian (giờ) | Trạng thái |
| :-: | :--- | :--- | :-: | :-: |
| 1 | **Tối ưu chi phí Amazon S3** | Cấu hình Lifecycle Rule `expire-old-data` trên bucket `weather-station-aws-2026-duong` (áp dụng toàn bộ object), tự động xóa các phiên bản object hiện tại sau **30 ngày** (*Expire current versions of objects: 30 days*) nhằm tiết kiệm dung lượng lưu trữ. | 2 | Hoàn thành |
| 2 | **Tối ưu chi phí Amazon CloudWatch** | Chỉnh thời gian lưu trữ log (**Retention setting**) cho 2 log group của dự án là `/aws/lambda/WeatherAlertHandler` và `/aws/lambda/WeatherApiHandler` từ *Never expire* thành **7days (1 weeks)**. | 2 | Hoàn thành |
| 3 | **Tối ưu cảnh báo SNS & Cập nhật Lambda** | Cập nhật mã nguồn `lambda_function.py` của hàm `WeatherAlertHandler` bổ sung cơ chế **cooldown 5 phút (300 giây)** theo từng `device_id` (`LAST_ALERT_TIME`) để tránh gửi email cảnh báo liên tục khi dữ liệu vượt ngưỡng nhiệt độ (`> 38°C`) hoặc độ ẩm (`> 85%`). Thêm biến môi trường `COOLDOWN_SECONDS = 300`, deploy thành công và kiểm thử trả về `ALERT_SENT` (lần 1) / `COOLDOWN_SKIPPED` (lần 2 trong vòng 5 phút). | 2 | Hoàn thành |
| 4 | **Kiểm tra ngân sách và đồng bộ cấu hình với nhánh còn lại**   | Đối chiếu **Cost Management** và thanh ngân sách trên **AWS Academy Learner Lab** (ghi nhận chi phí hiện tại: **`$0.00`**, **`Used $0 of $50`**)  ,đồng bộ cấu hình với nhánh còn lại | 2 | Hoàn thành |
| | **TỔNG CỘNG** | | **8.0** | |

---

## 3. Kết quả kỹ thuật chính đạt được



**Amazon S3** – Quản lý vòng đời dữ liệu

- **Bucket:** `weather-station-aws-2026-duong`
- **Lifecycle Rule:** `expire-old-data`
- **Trạng thái:** **Enabled**
- **Phạm vi áp dụng:** tiền tố `raw/`

| Thời gian từ khi tạo tệp | Hành động |
|---|---|
| Sau **30 ngày** | Chuyển sang **Standard-IA** để tiết kiệm chi phí |
| Sau **365 ngày** | Tự động xóa để kiểm soát dung lượng |

> **Lưu ý:** Mặc định, tệp nhỏ hơn 128 KB không được chuyển sang Standard-IA nhưng vẫn bị xóa sau 365 ngày.


![alt text](image-28.png)




- **Amazon CloudWatch:** 2 log group chính (`/aws/lambda/WeatherAlertHandler`, `/aws/lambda/WeatherApiHandler`) đã được đặt Retention là **7 days (1 weeks)** thay vì *Never expire*.



![alt text](image-27.png)




- **Amazon SNS / AWS Lambda:** Đã cấu hình biến môi trường `COOLDOWN_SECONDS = 300` (5 phút) trong `WeatherAlertHandler`, giúp hạn chế spam email cảnh báo và giảm số lần gọi `sns.publish()`.


![alt text](image-24.png)

![alt text](image-25.png)


- **Ngân sách cuối kỳ:** `$0.00` (`Used $0 of $50`).


![alt text](image-26.png)



- **Amazon CloudWatch Alarm (Cảnh báo lỗi vận hành → SNS):** Đã tạo thành công Alarm **`WeatherAlertHandler-ErrorAlarm`** giám sát trực tiếp metric lỗi của hàm Lambda `WeatherAlertHandler` và tự động gửi thông báo qua SNS Topic `WeatherAlerts`.

| Thông số | Giá trị cấu hình |
| :--- | :--- |
| **Tên Alarm** | `WeatherAlertHandler-ErrorAlarm` |
| **Metric / Namespace** | `Errors` (`AWS/Lambda` – `WeatherAlertHandler`) |
| **Statistic / Period** | `Sum` / `5 minutes` |
| **Điều kiện kích hoạt** | `Errors >= 1 for 1 datapoints within 5 minutes` |
| **Trạng thái hiện tại** | `Insufficient data` *(chờ invocation mới; tự chuyển `OK` khi ổn định)* |
| **Hành động (Actions)** | `Actions enabled` → gửi email qua SNS Topic `WeatherAlerts` |

![alt text](image-29.png)

- **Amazon CloudWatch Dashboard (Giám sát tập trung):** Đã xây dựng bảng giám sát **`WeatherStation-Monitoring`** tổng hợp 4 nhóm chỉ số (metrics) quan trọng của luồng dữ liệu Serverless:

| Widget | Dịch vụ AWS | Chỉ số theo dõi (Metrics) |
| :--- | :--- | :--- |
| **1. IoT Core – Ingestion & Rules** | AWS IoT Core | `MQTT Connect.Success`, `MQTT PublishIn.Success`, `WeatherTelemetryRule TopicMatch` |
| **2. Lambda – Alert & API** | AWS Lambda (`WeatherAlertHandler`, `WeatherApiHandler`) | `Invocations`, `Errors`, `Duration` |
| **3. DynamoDB – WeatherStation** | Amazon DynamoDB | `ConsumedReadCapacityUnits`, `ConsumedWriteCapacityUnits` |
| **4. API Gateway – WeatherStationAPI** | Amazon API Gateway (`vvh9lsycv2`) | `Count`, `4xx`, `5xx` |

![alt text](image-30.png)


- **Amazon CloudWatch Logs Insights / Log Analytics (Truy vấn nhật ký):** Đã thực hiện truy vấn trên Log Group `/aws/lambda/WeatherAlertHandler` (khoảng thời gian `1w`) để lọc nhanh các bản tin telemetry và sự kiện gửi cảnh báo SNS.

![alt text](image-31.png)


- **Amazon API Gateway – Siết CORS (`WeatherStationAPI` – `vvh9lsycv2`):** Thay đổi `Access-Control-Allow-Origin` từ `*` về duy nhất nguồn hợp lệ là S3 Static Website Dashboard (`http://weather-station-dashboard-duong.s3-website-us-east-1.amazonaws.com` hoặc `https://weather-station-dashboard-duong.s3.us-east-1.amazonaws.com`). Đồng thời gỡ các header `Access-Control-Allow-*` hardcode trong Lambda `WeatherApiHandler`, chỉ giữ lại `"Content-Type": "application/json"`.

![alt text](image-37.png)


- **Amazon API Gateway – Bật Throttling (`$default` stage):** Đã cấu hình *Default route throttling* với **Rate limit: `10` requests/second** và **Burst limit: `20` requests** để chống spam request làm phát sinh chi phí DynamoDB/Lambda.

![alt text](image-33.png)


- **AWS IoT Core – Cấu hình Error Action (`WeatherTelemetryRule`):** Đã bổ sung *Error action* đẩy các bản tin lỗi định tuyến sang S3 bucket `weather-station-aws-2026-duong` với khóa `errors/${timestamp()}.json` (ACL `private`, sử dụng IAM role `LabRole`), giúp không bị mất dấu dữ liệu khi có sự cố ghi DynamoDB/Lambda.

![alt text](image-34.png)


- **Amazon S3 Data Lake – Xác minh bảo mật (`weather-station-aws-2026-duong`):**
  - **Block all public access:** Đang bật **`On`** (chặn toàn bộ truy cập công khai qua ACL và Bucket Policy, trả về `HTTP 403 Forbidden` khi truy cập trái phép).

![alt text](image-35.png)

  - **Default encryption:** Đang bật mã hóa phía máy chủ **`SSE-S3` (`AES256`)** kèm **Bucket Key: `Enabled`**.

![alt text](image-36.png)




