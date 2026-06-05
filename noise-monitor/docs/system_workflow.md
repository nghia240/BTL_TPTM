# 🔊 HỆ THỐNG GIÁM SÁT TIẾNG ỒN THÔNG MINH
## Tài liệu mô tả luồng hoạt động & giải thích chức năng

---

## 1. KIẾN TRÚC TỔNG QUAN

```mermaid
graph LR
    A["🎤 Cảm biến MAX4466"] -->|Analog Signal| B["⚡ ESP32"]
    B -->|Hiển thị| C["📺 OLED SSD1306"]
    B -->|Cảnh báo| D["🔔 Buzzer"]
    B -->|WiFi / JSON| E["☁️ Firebase RTDB"]
    E -->|Realtime Listener| F["🌐 Web Dashboard"]
    F -->|Biểu đồ + Thống kê| G["👤 Người dùng"]
```

Hệ thống gồm **3 tầng chính**:

| Tầng | Thành phần | Vai trò |
|------|-----------|---------|
| **Phần cứng** | ESP32 + MAX4466 + OLED + Buzzer | Thu thập, xử lý, cảnh báo tại chỗ |
| **Cloud** | Firebase Realtime Database | Lưu trữ và đồng bộ dữ liệu |
| **Giao diện** | Web Dashboard (HTML/JS) | Giám sát từ xa, thống kê, xuất báo cáo |

---

## 2. SƠ ĐỒ KẾT NỐI PHẦN CỨNG
```
ESP32 DevKit V1
┌──────────────────────┐
│                      │
│  GPIO 34 ◄───────── AO  (MAX4466 Microphone)
│  GPIO 26 ────────► (+)  Buzzer
│  GPIO 21 (SDA) ───► SDA (OLED SSD1306)
│  GPIO 22 (SCL) ───► SCL (OLED SSD1306)
│  GPIO 2  ────────► LED tích hợp (báo trạng thái)
│                      │
│  3V3 ────────────► VCC (MAX4466 + OLED)
│  GND ────────────► GND (tất cả linh kiện)
└──────────────────────┘
```

---

## 3. LUỒNG HOẠT ĐỘNG TỔNG THỂ

```mermaid
flowchart TD
    START["🔌 Bật nguồn ESP32"] --> INIT["Khởi tạo hệ thống"]
    INIT --> WIFI["Kết nối WiFi"]
    WIFI --> NTP["Đồng bộ thời gian NTP"]
    NTP --> FB_INIT["Khởi tạo Firebase"]
    FB_INIT --> LOOP["⟳ VÒNG LẶP CHÍNH - mỗi 100ms"]
    LOOP --> CHECK_WIFI{"WiFi mất?"}
    CHECK_WIFI -->|Có| RECONNECT["Kết nối lại WiFi"]
    CHECK_WIFI -->|Không| MEASURE["Đọc cảm biến âm thanh"]
    RECONNECT --> MEASURE
    MEASURE --> FILTER["Lọc Moving Average"]
    FILTER --> THRESHOLD{"dB >= 80?"}
    THRESHOLD -->|Có| BUZZ_ON["Buzzer kêu theo nhịp"]
    THRESHOLD -->|Không| BUZZ_OFF["Tắt Buzzer"]
    BUZZ_ON --> OLED["Cập nhật màn hình OLED"]
    BUZZ_OFF --> OLED
    OLED --> SEND_CHECK{"Đủ 5 giây?"}
    SEND_CHECK -->|Có| FIREBASE["Gửi JSON lên Firebase"]
    SEND_CHECK -->|Không| LOOP
    FIREBASE --> TRIM{"Đã gửi 50 lần?"}
    TRIM -->|Có| TRIM_HISTORY["Cắt bớt lịch sử cũ"]
    TRIM -->|Không| LOOP
    TRIM_HISTORY --> LOOP
```

---

## 4. FIRMWARE ESP32 — GIẢI THÍCH TỪNG PHẦN

### Phần 1-2: Thư viện & Cấu hình

| Thư viện | Mục đích |
|----------|----------|
| `WiFi.h` | Kết nối mạng WiFi |
| `FirebaseESP32.h` | Giao tiếp Firebase Realtime Database |
| `Wire.h` | Giao tiếp I2C cho OLED |
| `Adafruit_SSD1306.h` | Điều khiển màn hình OLED |
| `ArduinoJson.h` | Đóng gói dữ liệu JSON |
| `time.h` | Lấy thời gian thực qua NTP |

| Hằng số cần chỉnh | Giá trị | Ý nghĩa |
|---------|---------|---------|
| `WIFI_SSID` | Tên WiFi | Mạng WiFi để ESP32 kết nối |
| `WIFI_PASSWORD` | Mật khẩu | Mật khẩu WiFi |
| `FIREBASE_AUTH` | Database Secret | Key xác thực Firebase |
| `DB_THRESHOLD` | 80.0 dB | Ngưỡng bắt đầu cảnh báo |
| `DB_CRITICAL` | 95.0 dB | Ngưỡng nguy hiểm |
| `CALIBRATION_OFFSET` | 15.0 dB | Hệ số hiệu chuẩn cảm biến |

---

### Phần 4: `setup()` — Khởi tạo (chạy 1 lần khi bật nguồn)

1. Cấu hình GPIO (buzzer, LED)
2. Cấu hình ADC 12-bit
3. Khởi tạo bộ lọc Moving Average
4. Khởi động OLED → hiện "Khoi dong..."
5. Kết nối WiFi → hiện IP lên OLED
6. Đồng bộ thời gian NTP (GMT+7)
7. Khởi tạo Firebase

---

### Phần 5: `loop()` — Vòng lặp chính (chạy liên tục mỗi ~100ms)

```
Kiểm tra WiFi → Đo dB → Lọc → Kiểm tra ngưỡng → Buzzer → OLED → Gửi Firebase
```

---

### Phần 6: `measureDecibelsRaw()` — Thuật toán đo tiếng ồn

```
1. Lấy mẫu ADC liên tục trong 50ms
2. Tìm giá trị Max và Min
3. Peak-to-Peak = Max - Min
4. Chuyển sang điện áp: V = (P2P × 3.3) / 4095
5. Công thức: dB = 20 × log10(V) + CALIBRATION_OFFSET
6. Giới hạn: 30 ~ 120 dB
```

---

### Phần 7: `applyMovingAverage()` — Bộ lọc trung bình trượt

Tính **trung bình 5 mẫu gần nhất** để loại bỏ nhiễu đột biến, giúp số dB ổn định.

---

### Phần 8: `handleBuzzer()` — Cảnh báo buzzer

| Mức dB | Nhịp buzzer | Ý nghĩa |
|--------|-------------|---------|
| < 80 dB | Tắt | An toàn |
| 80~95 dB | Chậm (300ms bật/tắt) | Cảnh báo |
| > 95 dB | Nhanh (100ms bật/tắt) | Nguy hiểm |

Sử dụng `millis()` thay vì `delay()` để không chặn vòng lặp.

---

### Phần 9: `updateOLED()` — Hiển thị OLED

- Dòng trên: Tiêu đề + trạng thái WiFi
- Giữa: Giá trị dB (font lớn)
- Dưới: Thanh mức ồn + chữ "CANH BAO" nhấp nháy

---

### Phần 10: `sendToFirebase()` — Gửi dữ liệu (mỗi 5 giây)

1. **Update** node hiện tại: `current_db`, `is_alert`, `timestamp`, `location`
2. **Push** vào lịch sử: `db`, `alert`, `time`, `unix`

### Phần 11: `trimHistory()` — Cắt lịch sử

Mỗi 50 lần gửi (~250 giây), xóa bản ghi cũ nếu vượt quá 288 bản ghi.

### Phần 12: Các hàm khởi tạo

| Hàm | Chức năng |
|-----|----------|
| `initOLED()` | Khởi động OLED, hiện logo |
| `connectWiFi()` | Kết nối WiFi, hiện IP lên OLED |
| `checkWiFiReconnect()` | Tự kết nối lại khi mất WiFi |
| `syncNTP()` | Đồng bộ giờ Việt Nam (GMT+7) |
| `initFirebase()` | Cấu hình và khởi tạo Firebase |

---

## 5. WEB DASHBOARD — GIẢI THÍCH TỪNG PHẦN

### Luồng hoạt động Web

```mermaid
flowchart TD
    LOAD["Mở trang web"] --> CHECK["Kiểm tra localStorage"]
    CHECK -->|Có config cũ| FILL["Điền sẵn vào form"]
    CHECK -->|Không có| WAIT["Hiện form trống"]
    FILL --> WAIT_BTN["Chờ nhấn nút KẾT NỐI"]
    WAIT --> WAIT_BTN
    WAIT_BTN -->|Nhấn nút| CONNECT["Kết nối Firebase"]
    CONNECT --> LISTEN["Lắng nghe /stations realtime"]
    LISTEN -->|Dữ liệu mới| RENDER["Render thẻ trạm"]
    RENDER --> CHART["Cập nhật biểu đồ"]
    CHART --> STATS["Tính thống kê"]
    STATS --> ALERT_CHECK{"Có cảnh báo?"}
    ALERT_CHECK -->|Có| LOG["Ghi lịch sử cảnh báo"]
    ALERT_CHECK -->|Không| LISTEN
    LOG --> LISTEN
```

### Giải thích các hàm JavaScript

| # | Hàm | Chức năng |
|---|-----|----------|
| 1 | `connectFirebase()` | Đọc form config, lưu localStorage, khởi tạo Firebase |
| 2 | `initFirebase()` | Tạo Firebase app, lắng nghe node `/stations` |
| 3 | `onDataReceived()` | Xử lý khi có dữ liệu mới từ ESP32 |
| 4 | `renderStationCard()` | Tạo/cập nhật thẻ hiển thị trạm (dB, thanh mức, trạng thái) |
| 5 | `addChartPoint()` | Thêm điểm mới vào biểu đồ đường realtime |
| 6 | `updateStats()` | Tính hiện tại, trung bình, max, min |
| 7 | `logAlert()` | Ghi cảnh báo vào danh sách (chống trùng 10 giây) |
| 8 | `setStatus()` | Cập nhật trạng thái kết nối (xanh/đỏ/xám) |
| 9 | `saveConfig()` / `loadSavedConfig()` | Lưu/đọc config từ localStorage |
| 10 | `exportCSV()` | Xuất báo cáo CSV (trạm + biểu đồ + thống kê) |
| 11 | `clearFirebaseData()` | Xóa toàn bộ dữ liệu cũ trên Firebase |

---

## 6. CẤU TRÚC DỮ LIỆU FIREBASE

```
📦 Firebase Realtime Database
└── 📂 stations/
    └── 📂 station_01/
        ├── current_db: 65.3
        ├── is_alert: false
        ├── timestamp: "2025-05-15 13:30:00"
        ├── location: "Phòng Lab 1"
        └── 📂 history/
            ├── 📄 -NxABC123/
            │   ├── db: 65.3
            │   ├── alert: false
            │   ├── time: "2025-05-15 13:30:00"
            │   └── unix: 1747294200
            └── (tối đa 288 bản ghi ~ 24 giờ)
```

---

## 7. BẢNG PHÂN LOẠI MỨC TIẾNG ỒN

| Mức dB | Trạng thái | Màu | Buzzer | Ví dụ |
|--------|-----------|-----|--------|-------|
| < 60 dB | Yên tĩnh | 🟢 Xanh lá | Tắt | Thư viện |
| 60~80 dB | Bình thường | 🟠 Cam | Tắt | Văn phòng |
| 80~95 dB | Ồn ào | 🔴 Đỏ | Nhịp chậm | Công trường |
| > 95 dB | Nguy hiểm | 🔴 Nhấp nháy | Nhịp nhanh | Máy khoan |
