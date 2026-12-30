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
| 2 | **Tối ưu chi phí Amazon CloudWatch** | Chỉnh thời gian lưu trữ log (**Retention setting**) cho 2 log group của dự án là `/aws/lambda/WeatherAlertHandler` và `/aws/lambda/WeatherApiHandler` từ *Never expire* thành **14 days (2 weeks)**. | 2 | Hoàn thành |
| 3 | **Tối ưu cảnh báo SNS & Cập nhật Lambda** | Cập nhật mã nguồn `lambda_function.py` của hàm `WeatherAlertHandler` bổ sung cơ chế **cooldown 5 phút (300 giây)** theo từng `device_id` (`LAST_ALERT_TIME`) để tránh gửi email cảnh báo liên tục khi dữ liệu vượt ngưỡng nhiệt độ (`> 38°C`) hoặc độ ẩm (`> 85%`). Thêm biến môi trường `COOLDOWN_SECONDS = 300`, deploy thành công và kiểm thử trả về `ALERT_SENT` (lần 1) / `COOLDOWN_SKIPPED` (lần 2 trong vòng 5 phút). | 2 | Hoàn thành |
| 4 | **Kiểm tra ngân sách**   | Đối chiếu **Cost Management** và thanh ngân sách trên **AWS Academy Learner Lab** (ghi nhận chi phí hiện tại: **`$0.00`**, **`Used $0 of $50`**). | 2 | Hoàn thành |
| | **TỔNG CỘNG** | | **8.0** | |

---

## 3. Kết quả kỹ thuật chính đạt được
- **Amazon S3:** Lifecycle Rule `expire-old-data` ở trạng thái **Enabled**, tự động dọn dữ liệu cũ sau **30 ngày** trên bucket `weather-station-aws-2026-duong`



![alt text](image-22.png)



- **Amazon CloudWatch:** 2 log group chính (`/aws/lambda/WeatherAlertHandler`, `/aws/lambda/WeatherApiHandler`) đã được đặt Retention là **14 days (2 weeks)** thay vì *Never expire*.



![alt text](image-23.png)




- **Amazon SNS / AWS Lambda:** Đã cấu hình biến môi trường `COOLDOWN_SECONDS = 300` (5 phút) trong `WeatherAlertHandler`, giúp hạn chế spam email cảnh báo và giảm số lần gọi `sns.publish()`.


![alt text](image-24.png)

![alt text](image-25.png)


- **Ngân sách cuối kỳ:** `$0.00` (`Used $0 of $50`).


![alt text](image-26.png)





---
