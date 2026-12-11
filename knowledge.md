# BÁO CÁO TIẾN ĐỘ DỰ ÁN IoT – TUẦN 1

* **Môn học:** Điện toán đám mây (Cloud Computing) – Đợt 2, HK1 2026–2027
* **Giảng viên hướng dẫn:** Huỳnh Xuân Phụng
* **Nhóm thực hiện:** Nhóm Integration & IoT
* **Tên đề tài:** Hệ thống trạm quan trắc thời tiết sử dụng ESP32 kết nối AWS IoT Core (Giai đoạn 1 của đề tài mở rộng:  *Mạng lưới trạm quan trắc môi trường khu vực* )
* **Giai đoạn báo cáo:** Tuần 1 – Khảo sát công nghệ, thiết kế kiến trúc và thiết lập nền tảng

## 1. Mục tiêu Tuần 1

Trong tuần đầu tiên, nhóm tập trung nghiên cứu kiến trúc các dịch vụ đám mây của AWS, lựa chọn giải pháp phần cứng mô phỏng, thiết kế luồng dữ liệu đầu-cuối (end-to-end) và chuẩn bị môi trường triển khai tuân thủ các giới hạn của  **AWS Academy Learner Lab** :

* Nghiên cứu nguyên lý hoạt động và cách tích hợp 5 dịch vụ AWS cốt lõi ( **IoT Core, DynamoDB, S3, Lambda, SNS** ) cùng các dịch vụ bổ trợ ( **API Gateway, CloudWatch, IAM LabRole** ).
* Thiết lập môi trường phát triển firmware trên **VS Code + PlatformIO** và xây dựng mô hình phần cứng mô phỏng **ESP32, DHT22, BMP180** trên  **Wokwi** .
* Nắm vững cơ chế bảo mật truyền tin **MQTT qua Mutual TLS (mTLS)** sử dụng chứng chỉ X.509.
* Hoàn thiện sơ đồ kiến trúc tổng thể, định dạng bản tin JSON và lược đồ lưu trữ dữ liệu.
* Khảo sát quy định tài nguyên, phân quyền và thiết lập quy chuẩn gắn thẻ ( **Tagging** ) trên AWS Learner Lab.

## 2. Khảo sát công nghệ và lựa chọn giải pháp

### 2.1. Phần cứng (mô phỏng) và môi trường phát triển

Do chưa có phần cứng vật lý triển khai thực tế trong giai đoạn này, nhóm sử dụng nền tảng mô phỏng **Wokwi** để kiểm thử mạch và firmware. Hệ thống sử dụng hai cảm biến nhằm thu thập đầy đủ các thông số môi trường cơ bản và đối chiếu chéo nhiệt độ:

| **Thành phần / Công cụ** | **Vai trò trong hệ thống**                                                                                                          |
| ---------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------- |
| **ESP32 (DevKit v1)**        | Vi điều khiển trung tâm tích hợp Wi-Fi, đảm nhiệm đọc dữ liệu cảm biến, đóng gói JSON và truyền tải qua MQTT/TLS.       |
| **Cảm biến DHT22**         | Thu thập dữ liệu nhiệt độ (°C) và độ ẩm tương đối của không khí (%).                                                       |
| **Cảm biến BMP180**        | Thu thập dữ liệu áp suất khí quyển (hPa) và nhiệt độ tham chiếu qua giao tiếp I2C.                                              |
| **VS Code & PlatformIO**     | Môi trường lập trình, quản lý thư viện (`PubSubClient`,`ArduinoJson`,`DHT`,`Adafruit BMP085`) và biên dịch firmware.     |
| **Wokwi Simulator**          | Nền tảng mô phỏng hoạt động của ESP32, cảm biến và kết nối mạng ra Internet để gửi dữ liệu trực tiếp lên AWS IoT Core. |

### 2.2. Phân tích chuyên sâu các dịch vụ AWS

Hệ thống được thiết kế theo kiến trúc phi máy chủ ( **Serverless** ) hoàn toàn để tối ưu chi phí và không chạm giới hạn tài nguyên EC2 của Learner Lab:

1. **AWS IoT Core (Cửa ngõ tiếp nhận dữ liệu):**
   * **IoT Thing:** Bản ghi logic đại diện cho trạm quan trắc trên đám mây (tên Thing: `Esp32_WeatherStation`, định danh thiết bị trong bản tin: `weather-station-01`).
   * **Message Broker & MQTT Topic:** Tiếp nhận bản tin nhẹ theo mô hình Publish/Subscribe qua đường dẫn phân cấp `weather/station-01/telemetry`.
   * **IoT Rules Engine (`WeatherTelemetryRule`):** Sử dụng cú pháp truy vấn dạng SQL (`SELECT * FROM 'weather/+/telemetry'`) để lọc dữ liệu ngay khi vừa đến và tự động điều hướng đồng thời sang DynamoDB (`WeatherStation`), S3 (`weather-station-aws-2026`) và Lambda (`WeatherAlertHandler`).
2. **Amazon DynamoDB (Lưu trữ dữ liệu nóng – Hot Storage, bảng `WeatherStation`):**
   * Cơ sở dữ liệu NoSQL dạng Key-Value/Document cho độ trễ truy vấn mức mili-giây, phục vụ việc vẽ biểu đồ thời gian thực trên Web Dashboard.
   * **Thiết kế khóa chính phức hợp (Composite Primary Key):**
     * *Partition Key:* `device_id` (String) — phân nhóm dữ liệu theo từng trạm đo.
     * *Sort Key:* `time` (Number, định dạng Unix Epoch) — sắp xếp các bản ghi của cùng một trạm theo trình tự thời gian, cho phép dùng phép toán `Query` để lấy nhanh **$N$** bản ghi mới nhất thay vì dùng `Scan` gây tốn chi phí và chậm.
   * **Chế độ dung lượng (Capacity Mode):** Chọn **On-Demand** để chỉ tính phí theo số lượng yêu cầu đọc/ghi thực tế.
3. **Amazon S3 (Lưu trữ dữ liệu lịch sử & Host Web Dashboard):**
   * Dịch vụ lưu trữ đối tượng (Object Storage) với độ bền 99.999999999% (11 số 9), được tổ chức thành 2 Bucket riêng biệt để đảm bảo an toàn bảo mật:
     * **Bucket 1 – Data Lake (`weather-station-aws-2026`):** Lưu trữ toàn bộ bản tin JSON lịch sử phục vụ phân tích và huấn luyện mô hình học máy ở Giai đoạn 3. Dữ liệu được phân vùng theo tiền tố (Prefix) thời gian, ví dụ: `raw/2026/12/11/weather-station-01_1765353600.json`. Bucket này bật nghiêm ngặt chế độ **Block all public access**.
     * **Bucket 2 – Static Website Hosting (`weather-station-dashboard`):** Lưu trữ mã nguồn giao diện Web Dashboard (HTML/CSS/JS), chỉ mở quyền đọc công khai có kiểm soát thông qua Bucket Policy (`s3:GetObject`).
4. **AWS Lambda (Xử lý logic phi máy chủ):**
   * Vận hành theo mô hình hướng sự kiện (Event-driven) với điểm vào `lambda_handler(event, context)`, sử dụng quyền thực thi từ `LabRole` có sẵn. Hệ thống triển khai 2 hàm độc lập:
     * **`WeatherAlertHandler` (Trigger từ IoT Rule):** Kiểm tra các ngưỡng an toàn (`temperature > 38` hoặc `humidity > 85`). Nếu vượt ngưỡng, định dạng nội dung cảnh báo và gọi sang Amazon SNS.
     * **`WeatherApiHandler` (Trigger từ API Gateway `WeatherStationAPI`):** Tiếp nhận yêu cầu HTTP `GET /telemetry` từ Web Dashboard, truy vấn dữ liệu mới nhất từ DynamoDB và trả về định dạng JSON.
5. **Amazon SNS (Hệ thống cảnh báo tức thời):**
   * Sử dụng **Standard Topic** (`WeatherAlerts`) theo mô hình Pub/Sub để phát tán thông báo cảnh báo từ Lambda đến Email của người quản trị (yêu cầu xác nhận *Confirm subscription* trên hộp thư trước khi nhận tin).
6. **Amazon CloudWatch (Giám sát & Ghi nhật ký):**
   * Tự động thu thập log thực thi (`print()`) từ AWS Lambda và theo dõi trạng thái kết nối/ngắt kết nối của thiết bị MQTT trên AWS IoT Core phục vụ kiểm thử và gỡ lỗi.

### 2.3. Cơ chế truyền tin và bảo mật (MQTT + mTLS)

Để đảm bảo tính toàn vẹn và xác thực hai chiều giữa thiết bị biên và đám mây, hệ thống áp dụng các lớp bảo mật sau:

* **Giao thức MQTT qua Mutual TLS (mTLS) – Cổng 8883:** Khác với TLS một chiều thông thường, mTLS yêu cầu cả máy chủ AWS và thiết bị ESP32 đều phải xác thực danh tính của nhau thông qua bộ 3 tệp tin nhúng trong firmware:
  1. `AmazonRootCA1.pem`: Xác thực máy chủ đích đúng là AWS IoT Core.
  2. `device-certificate.pem.crt`: Chứng chỉ X.509 định danh duy nhất cho Thing `Esp32_WeatherStation`.
  3. `private.pem.key`: Khóa bí mật dùng để ký phiên kết nối mã hóa.
* **Phân quyền tối thiểu (Least Privilege) với IoT Policy (`WeatherStation01Policy`):** Tài liệu JSON gắn liền với chứng chỉ X.509 cấp các quyền MQTT cần thiết (`iot:Connect`, `iot:Publish`, `iot:Subscribe`, `iot:Receive`) cho trạm quan trắc trên kênh `weather/station-01/telemetry`, ngăn chặn thiết bị truy cập trái phép sang các tài nguyên khác.

## 3. Thiết kế kiến trúc hệ thống

### 3.1. Luồng xử lý dữ liệu (Data Pipeline)

1. **Thu thập & Đóng gói:** ESP32 (mô phỏng trên Wokwi) đọc thông số từ DHT22 và BMP180 theo chu kỳ, đóng gói thành chuỗi JSON kèm dấu thời gian Unix Epoch (`time`).
2. **Truyền tải bảo mật:** ESP32 thiết lập kết nối Wi-Fi và gửi bản tin lên AWS IoT Core qua giao thức MQTT + mTLS (cổng 8883) tại Topic `weather/station-01/telemetry`.
3. **Định tuyến sự kiện:** AWS IoT Rules Engine bắt bản tin và kích hoạt đồng thời 3 hành động:
   * Ghi bản ghi vào bảng **DynamoDB** (lưu trữ dữ liệu nóng).
   * Đẩy tệp JSON thô vào **S3 Data Lake Bucket** theo cấu trúc thư mục ngày/tháng.
   * Gửi dữ liệu sang **AWS Lambda (Alert Handler)** để kiểm tra ngưỡng.
4. **Cảnh báo:** Khi thông số vượt ngưỡng cấu hình, Lambda đẩy thông báo qua **Amazon SNS** gửi email tức thời đến người vận hành.
5. **Hiển thị trực quan:** Người dùng truy cập Web Dashboard (host trên  **S3 Static Website** ); giao diện gọi **API Gateway** kích hoạt **Lambda (API Handler)** truy vấn DynamoDB và vẽ biểu đồ theo thời gian thực.

### 3.2. Sơ đồ kiến trúc tổng thể

```mermaid
flowchart LR
    subgraph EDGE["Môi trường Mô phỏng (Wokwi / PlatformIO)"]
        DHT22["DHT22\n(Nhiệt độ, Độ ẩm · GPIO 15)"]
        BMP180["BMP180\n(Áp suất · I2C GPIO 21/22)"]
        ESP32["ESP32 DevKit v1\n(X.509 mTLS Certs)"]
        DHT22 --> ESP32
        BMP180 --> ESP32
    end

    subgraph AWS["AWS Cloud (us-east-1 · Serverless · IAM LabRole)"]
        IOT["AWS IoT Core\n(Thing: Esp32_WeatherStation)"]
        RULES["IoT Rules Engine: WeatherTelemetryRule\nSELECT * FROM 'weather/+/telemetry'"]
        S3_RAW["Amazon S3 (Data Lake)\nweather-station-aws-2026\n(Block Public Access)"]
        DDB["Amazon DynamoDB: WeatherStation\nPK: device_id | SK: time"]
        L_ALERT["AWS Lambda: WeatherAlertHandler\nTemp > 38°C / Hum > 85%"]
        SNS["Amazon SNS\n(WeatherAlerts)"]
        S3_WEB["Amazon S3 (Static Website)\nweather-station-dashboard"]
        APIGW["Amazon API Gateway\nWeatherStationAPI (HTTP API)"]
        L_API["AWS Lambda: WeatherApiHandler\nQuery N bản ghi mới nhất"]
        CW["Amazon CloudWatch\n(Lambda Logs & IoT Metrics)"]

        IOT --> RULES
        RULES --> S3_RAW
        RULES --> DDB
        RULES --> L_ALERT
        L_ALERT -->|"Vượt ngưỡng"| SNS
        S3_WEB -->|"GET /telemetry"| APIGW
        APIGW --> L_API
        L_API -->|"Query"| DDB
        L_ALERT -.-> CW
        L_API -.-> CW
        IOT -.-> CW
    end

    USER["Trình duyệt Người dùng"]
    ADMIN["Email Quản trị viên"]

    ESP32 -->|"MQTT + mTLS (Port 8883)\nweather/station-01/telemetry"| IOT
    USER -->|"HTTPS"| S3_WEB
    SNS -.->|"Cảnh báo Email"| ADMIN
```

#### Sơ đồ tuần tự luồng dữ liệu & bảo mật (Sequence Diagram)

```mermaid
sequenceDiagram
    autonumber
    participant ESP as ESP32 (Wokwi)
    participant IOT as AWS IoT Core + Rules
    participant DDB as DynamoDB / S3
    participant L_AL as Lambda (Alert)
    participant SNS as Amazon SNS (Email)
    participant API as API GW + Lambda (API)
    participant WEB as Web Dashboard (S3)

    Note over ESP,IOT: Xác thực hai chiều mTLS (Port 8883) bằng RootCA + X.509 Cert + Private Key
    ESP->>IOT: MQTT PUBLISH weather/station-01/telemetry (JSON)
    par IoT Rules Fan-out
        IOT->>DDB: PutItem vào DynamoDB (Hot Storage)
        IOT->>DDB: PutObject vào S3 Data Lake (raw/YYYY/MM/DD/)
        IOT->>L_AL: Invoke Lambda kiểm tra ngưỡng
    end
    opt Nhiệt độ > 38°C hoặc Độ ẩm > 85%
        L_AL->>SNS: Publish cảnh báo (WeatherAlerts)
    end
    WEB->>API: HTTP GET /telemetry
    API->>DDB: DynamoDB Query (N bản ghi mới nhất)
    DDB-->>API: JSON Telemetry
    API-->>WEB: 200 OK (Vẽ biểu đồ thời gian thực)
```

### 3.3. Thiết kế lược đồ dữ liệu (Data Schema)

Bản tin JSON gửi từ ESP32 được chuẩn hóa để tương thích trực tiếp với khóa chính của bảng DynamoDB và cấu trúc lưu trữ trên S3:

**JSON**

```json
{
  "device_id": "weather-station-01",
  "time": 1765353600,
  "temperature": 28.5,
  "humidity": 72.0,
  "pressure": 1008.6
}
```

* **`device_id` (String – Partition Key):** Mã định danh duy nhất của trạm quan trắc.
* **`time` (Number – Sort Key):** Thời điểm ghi nhận dữ liệu tính theo giây (Unix Epoch), giúp sắp xếp và truy vấn khoảng thời gian chính xác trên bảng DynamoDB `WeatherStation`.
* **`temperature` (Float):** Nhiệt độ môi trường (°C).
* **`humidity` (Float):** Độ ẩm tương đối (%).
* **`pressure` (Float):** Áp suất khí quyển (hPa).

## 4. Thiết lập môi trường phát triển & Nền tảng AWS Learner Lab

### 4.1. Cấu hình môi trường lập trình nhúng

Nhóm đã hoàn tất việc cài đặt và kiểm thử cục bộ môi trường phát triển firmware:

* Khởi tạo dự án trên **Visual Studio Code** với extension **PlatformIO IDE** (board `esp32doit-devkit-v1`, framework `arduino`).
* Cấu hình tệp `platformio.ini` tích hợp các thư viện đọc cảm biến (`DHT sensor library`, `Adafruit BMP085 Library`), xử lý chuỗi JSON (`ArduinoJson`) và giao tiếp mạng bảo mật (`WiFiClientSecure`, `PubSubClient`).
* Thiết kế sơ đồ đấu nối chân (Pinout) trên **Wokwi** (`diagram.json`): kết nối DHT22 vào chân GPIO 15 và BMP180 qua giao tiếp I2C (SDA – GPIO 21, SCL – GPIO 22), biên dịch firmware thành công không phát sinh lỗi.

### 4.2. Chuẩn bị hạ tầng và tuân thủ quy định AWS Learner Lab

Nhóm đã rà soát toàn bộ các ràng buộc của môi trường AWS Academy Learner Lab trước khi khởi tạo tài nguyên:

* **Khu vực triển khai (Region):** Cố định toàn bộ dịch vụ tại **`us-east-1`** (N. Virginia) để đảm bảo tính đồng bộ và hỗ trợ đầy đủ tính năng của AWS IoT Core.
* **Quản lý định danh và phân quyền (IAM):** Không tạo mới IAM User hay IAM Role; sử dụng trực tiếp **`LabRole`** có sẵn để gán quyền thực thi cho Lambda và hành động của IoT Rules.
* **Thiết kế mạng (VPC):** Do ESP32 kết nối từ bên ngoài Internet thông qua endpoint công khai của AWS IoT Core và các dịch vụ sử dụng đều là Serverless (DynamoDB, S3, Lambda, SNS), hệ thống không cần khởi tạo VPC riêng hay NAT Gateway, giúp loại bỏ hoàn toàn chi phí mạng cố định.
* **Quy chuẩn gắn thẻ (Tagging Strategy):** Mọi tài nguyên khởi tạo đều bắt buộc gắn 2 cặp thẻ để quản lý và thống kê chi phí cuối đợt:
  * `Project`: `WeatherStation-IoT`
  * `Owner`: `BaoAndDuong`
