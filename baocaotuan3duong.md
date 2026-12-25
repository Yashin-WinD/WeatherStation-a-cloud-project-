### Báo cáo tuần 3

**Tên:** Võ Ngọc Dương  
**MSSV:** 24110188

2. Võ Ngọc Dương (24110188) — 8.0 giờ
STT	Hạng mục công việc	Nội dung chi tiết & Đầu ra	Số giờ
1	Tích hợp End-to-End (src/main.cpp, include/aws_config.h)	Đồng bộ hoàn chỉnh weather/station-01/telemetry, device_id: weather-station-01, trường time (Unix Epoch Number) và chạy luồng thật từ Wokwi (DHT22 + BMP180) → AWS IoT Core → DynamoDB/S3/SNS → Web Dashboard.	2.0h
2	Bảo mật tầng IoT (mTLS X.509 & Least Privilege Policy)	Siết WeatherStation01Policy chỉ cấp quyền đúng client/weather-station-01 ; tách mẫu aws_cert.example.h và chặn tuyệt đối aws_cert.h trên .gitignore.	2.0h
3	Kiểm thử bảo mật âm (Security Negative Testing)	Thực hiện test cố tình gửi sai Client ID, publish lên topic trái phép (weather/station-99/telemetry)  để chứng minh AWS IoT Core từ chối/ngắt kết nối ngay lập tức.	1.5h
4	Kiểm thử độ ổn định & kịch bản vượt ngưỡng (Resilience & E2E)	Chạy Wokwi liên tục chu kỳ 10s, kiểm thử tự động reconnect khi rớt mạng/MQTT, kéo cảm biến DHT22 vượt ngưỡng (> 38°C, > 85%) đo độ trễ nhận email SNS và cập nhật biểu đồ Dashboard.	1.5h
5	Thu thập Evidence & Hoàn thiện báo cáo Tuần 3	Chụp ảnh luồng End-to-End, kết quả Negative Test, Serial Monitor + CloudWatch IoT Metrics và tổng hợp bảng Pass/Fail phần Integration & Security.   1h



## Nội dung kiểm thử

Tuần này em tiếp tục kiểm thử hệ thống Weather Station, tập trung vào kết nối end-to-end, xử lý lỗi kết nối và cảnh báo nhiệt độ, độ ẩm.

## Kết quả kiểm thử

| Test case | Kết quả mong đợi | Evidence cần thu thập | Pass/Fail | Ghi chú |
|---|---|---|---|---|
| 1. End-to-End | Dữ liệu đến Database, S3 và Dashboard | Serial Monitor, DynamoDB, S3, Dashboard | PASS |  |
| 2. Sai Client ID | Kết nối bị từ chối | Serial Monitor, CloudWatch | PASS |  |
| 3. Sai topic | Thiết bị bị ngắt kết nối hoặc không gửi được dữ liệu | Serial Monitor  | PASS |  |
| 4. Rớt WiFi/MQTT | Thiết bị tự kết nối lại khi mạng/dịch vụ hoạt động | Serial Monitor | PASS |  |
| 5. Nhiệt độ > 38°C | Gửi email cảnh báo, Dashboard cập nhật | Email, Dashboard | PASS |  |
| 6. Độ ẩm > 85% | Gửi email cảnh báo, Dashboard cập nhật | Email, Dashboard | PASS |  |

## Khu vuc anh test case

### Test case 1 — End-to-End
#### a.Anh xac nhan ket noi tren serial


![alt text](image-4.png)
#### b.Anh S3 da luu du lieu

![alt text](image-5.png)

c.Anh DynamoDb luu item

![alt text](image-7.png)

d.Du lieu tren dashboard

![alt text](image-8.png)




### Test case 2 — Sai Client ID

#### Cap nhat policy


![alt text](image-9.png)

#### Ham test sai client

void testWrongClientId() {
    mqtt.disconnect();
    bool ok = mqtt.connect("weather-station-99");
    Serial.print("[NEG clientId] state = ");
    Serial.println(mqtt.state());
    Serial.println(ok ? "FAIL: ket noi duoc" : "PASS: bi tu choi");
    if (ok) mqtt.disconnect();
}


#### Anh test tren serial

![alt text](image-10.png)

#### Anh xem tren clould watch

![alt text](image-11.png)




### Test case 3 — Sai topic

#### Code test sai topic

void testWrongTopic() {
    if (!mqtt.connected()) { Serial.println("Chua ket noi, thu lai sau"); return; }
    mqtt.publish("weather/station-99/telemetry", "{\"test\":\"unauthorized\"}");
    unsigned long t0 = millis();
    while (mqtt.connected() && millis() - t0 < 5000) { mqtt.loop(); delay(10); }
    Serial.println(mqtt.connected() ? "[NEG topic] FAIL: van ket noi"
                                    : "[NEG topic] PASS: bi ngat ket noi");
}


Anh minh chung sai topic

![alt text](image-12.png)




### Test case 4 — Rớt WiFi/MQTT


#### Doan code test mat ket noi ( them 2 case de test)

 case 'd': Serial.println("[TEST] Ngat MQTT"); mqtt.disconnect(); break;
 case 'w': Serial.println("[TEST] Ngat WiFi"); WiFi.disconnect(); break;

Anh minh chung

a.Ngat MQTT

![alt text](image-13.png)

b.Ngat wifi

![alt text](image-14.png)


### Test case 5 — Nhiệt độ > 38°C

a.Anh email

![alt text](image-16.png)

b.Anh dashboard

![alt text](image-17.png)







### Test case 6 — Độ ẩm > 85%

a.Anh email

![alt text](image-19.png)

b.Anh dashboard

![alt text](image-21.png)


## Nhận xét
Các test case trong bảng đều đạt. Thiết bị sai Client ID hoặc publish sai topic bị AWS IoT Core từ chối/ngắt kết nối.Lambda chưa có cooldown nên có thể gửi email liên tục

