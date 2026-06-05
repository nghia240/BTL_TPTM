# QUY TRÌNH VẬN HÀNH & KIỂM THỬ
## Trạm Giám Sát Tiếng Ồn Thông Minh

---

## PHẦN D: QUY TRÌNH VẬN HÀNH VÀ HIỆU CHUẨN

---

## BƯỚC 1: CÀI ĐẶT MÔI TRƯỜNG LẬP TRÌNH

### 1.1. Cài đặt Arduino IDE
1. Tải Arduino IDE tại: https://www.arduino.cc/en/software (phiên bản 2.x khuyến nghị)
2. Mở Arduino IDE → `File` → `Preferences`
3. Trong ô "Additional boards manager URLs", thêm:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Vào `Tools` → `Board` → `Boards Manager`
5. Tìm kiếm **esp32** → Cài **esp32 by Espressif Systems** (phiên bản 2.x)

### 1.2. Cài đặt thư viện (Library Manager)
Vào `Sketch` → `Include Library` → `Manage Libraries`, cài lần lượt:

| Thư viện | Tác giả | Phiên bản khuyến nghị |
|----------|---------|----------------------|
| **Firebase ESP32 Client** | Mobizt | ≥ 4.3.0 |
| **Adafruit SSD1306** | Adafruit | ≥ 2.5.7 |
| **Adafruit GFX Library** | Adafruit | ≥ 1.11.9 |
| **ArduinoJson** | Benoit Blanchon | 6.x (KHÔNG dùng 7.x) |

### 1.3. Chọn Board và Port
- `Tools` → `Board` → `ESP32 Arduino` → **ESP32 Dev Module**
- `Tools` → `Upload Speed` → **115200**
- `Tools` → `Port` → Chọn COM port của ESP32 (ví dụ: COM3, /dev/ttyUSB0)

---

## BƯỚC 2: CẤU HÌNH FIREBASE

### 2.1. Tạo dự án Firebase
1. Truy cập: https://console.firebase.google.com/
2. Nhấn **"Add project"** → Đặt tên → Tắt Google Analytics (tùy chọn) → **Create project**

### 2.2. Bật Realtime Database
1. Menu bên trái → **Build** → **Realtime Database**
2. Nhấn **"Create Database"**
3. Chọn vị trí: **Singapore (asia-southeast1)**
4. Chọn **"Start in test mode"** (dùng thử, sau chuyển sang rules khóa)

### 2.3. Lấy thông tin kết nối
**Cho ESP32 (Database URL + Legacy Secret):**
- `Project Settings` → `Service accounts` → `Database secrets` → **Show** → Sao chép secret key
- Database URL: Nhìn trên trang Realtime Database (dạng `https://xxx.firebaseio.com`)

**Cho Web Dashboard (Firebase SDK config):**
- `Project Settings` → `General` → Cuộn xuống **"Your apps"**
- Nhấn biểu tượng `</>` (Web) → Đặt tên app → **Register app**
- Sao chép toàn bộ `firebaseConfig` object

### 2.4. Cấu hình Security Rules (Sau khi test xong)
Trong Realtime Database → Rules tab, thay thế bằng:
```json
{
  "rules": {
    "stations": {
      ".read":  true,
      ".write": "auth != null"
    }
  }
}
```

---

## BƯỚC 3: NẠP CODE VÀO ESP32

### 3.1. Chỉnh sửa thông số trong file .ino
Mở `noise_monitor.ino`, tìm **PHẦN 2** và cập nhật:
```cpp
#define WIFI_SSID       "Ten_WiFi_Nha_Ban"
#define WIFI_PASSWORD   "Mat_Khau_WiFi"
#define FIREBASE_HOST   "ten-du-an-default-rtdb.asia-southeast1.firebasedatabase.app"
#define FIREBASE_AUTH   "DATABASE_SECRET_KEY"
```

### 3.2. Nạp code
1. Nhấn nút **Boot** trên ESP32 (giữ trong khi nhấn Upload nếu cần)
2. Nhấn nút **Upload** trong Arduino IDE (Ctrl+U)
3. Chờ quá trình compile và upload hoàn tất
4. Khi thấy **"Hard resetting via RTS pin..."** → Nạp thành công

### 3.3. Kiểm tra qua Serial Monitor
- `Tools` → `Serial Monitor` → Chọn baud **115200**
- Quan sát log:

```
========================================
  TRẠM GIÁM SÁT TIẾNG ỒN THÔNG MINH
========================================
[OLED] Khởi động thành công.
[WiFi] Đang kết nối đến: TenWifi...
[WiFi] Kết nối thành công! IP: 192.168.1.105
[NTP] Đồng bộ thời gian... OK!
[FIREBASE] Khởi động Firebase xong.
[READY] Hệ thống sẵn sàng hoạt động!
[MEASURE] dB: 52.3 | Alert: Không
[FIREBASE] Gửi thành công: 52.3 dB | 2025-01-15 10:30:00
```

---

## BƯỚC 4: KIỂM TRA KẾT NỐI WIFI

### Các trường hợp lỗi thường gặp:

| Hiện tượng | Nguyên nhân | Giải pháp |
|------------|-------------|-----------|
| `WiFi: Kết nối thất bại` | Sai SSID/Password | Kiểm tra lại, chú ý chữ HOA/thường |
| ESP32 liên tục restart | Nguồn điện yếu | Dùng cáp USB chất lượng tốt, adapter ≥ 1A |
| WiFi kết nối nhưng Firebase thất bại | Sai Database URL hoặc Secret Key | Kiểm tra lại console.firebase.google.com |
| OLED không sáng | Sai địa chỉ I2C | Chạy I2C Scanner sketch để tìm địa chỉ đúng |
| Giá trị dB nhảy loạn | Nhiễu nguồn | Thêm tụ lọc, xem mục "Chống nhiễu" trong wiring guide |

### Kiểm tra ping Firebase:
```cpp
// Thêm vào loop() để test:
if (Firebase.getString(firebaseData, "/test")) {
    Serial.println("Firebase READ: OK");
} else {
    Serial.println("Firebase READ FAIL: " + firebaseData.errorReason());
}
```

---

## BƯỚC 5: HIỆU CHUẨN THIẾT BỊ (CALIBRATION)

### 5.1. Dụng cụ cần thiết
- **Máy đo âm thanh chuẩn** (Sound Level Meter): Loại IEC 61672 Class 2 trở lên
  - Ví dụ: UNI-T UT353, Benetech GM1357, Trotec SL400
- **Nguồn âm thanh chuẩn** (Sound Calibrator): Tùy chọn, nếu có dùng loại 94 dB / 1 kHz

### 5.2. Quy trình hiệu chuẩn (3 điểm)

#### Bước 5.2.1: Chuẩn bị môi trường
- Chọn 3 môi trường có mức ồn khác nhau:
  - **Yên tĩnh**: Phòng kín, không có tiếng động (~40-50 dB)
  - **Trung bình**: Phòng có tiếng máy điều hòa (~55-65 dB)
  - **Ồn ào**: Gần máy quạt hoặc nơi có tiếng nói chuyện (~70-80 dB)

#### Bước 5.2.2: Đo song song
1. Đặt MAX4466 và máy đo chuẩn cách nhau **< 10 cm** và hướng về cùng nguồn âm
2. Đọc giá trị từ **Serial Monitor** (giá trị `currentDB`)
3. Đọc giá trị từ **máy đo chuẩn** (đặt chế độ A-weighted, Fast response)
4. Ghi lại bảng:

| Môi trường | ESP32 đo (dB) | Máy chuẩn (dB) | Chênh lệch |
|------------|---------------|-----------------|------------|
| Yên tĩnh   | 45.2          | 48.5            | -3.3       |
| Trung bình | 60.1          | 63.8            | -3.7       |
| Ồn ào      | 72.4          | 76.0            | -3.6       |

#### Bước 5.2.3: Tính Offset
- **Chênh lệch trung bình** = (-3.3 + -3.7 + -3.6) / 3 = **-3.5 dB**
- Nghĩa là ESP32 đo thấp hơn máy chuẩn 3.5 dB → Cần **tăng CALIBRATION_OFFSET lên 3.5**

```cpp
// Giả sử CALIBRATION_OFFSET hiện tại = 15.0
// Điều chỉnh thành:
#define CALIBRATION_OFFSET  18.5   // 15.0 + 3.5 = 18.5
```

#### Bước 5.2.4: Xác nhận hiệu chuẩn
- Nạp lại code với offset mới
- Đo lại ở cả 3 môi trường
- Sai số chấp nhận được: **±2 dB**

### 5.3. Điều chỉnh Gain phần cứng
Nếu sau khi điều chỉnh offset mà sai số vẫn lớn, điều chỉnh **biến trở** trên module MAX4466:
- Dùng tua vít dẹt nhỏ
- Vặn nhẹ và kiểm tra lại sau mỗi lần điều chỉnh
- Mục tiêu: Đưa giá trị ESP32 về gần máy chuẩn trước khi chỉnh offset

---

## BƯỚC 6: TRIỂN KHAI WEB DASHBOARD

### 6.1. Mở trực tiếp (Không cần server)
- Mở file `web/index.html` bằng trình duyệt (Google Chrome khuyến nghị)
- Nhập thông tin Firebase vào form cấu hình → Nhấn **Kết nối Firebase**

### 6.2. Deploy lên Firebase Hosting (Tùy chọn)
```bash
# Cài Firebase CLI
npm install -g firebase-tools

# Đăng nhập
firebase login

# Khởi tạo hosting trong thư mục web/
cd web/
firebase init hosting

# Deploy
firebase deploy --only hosting
```

### 6.3. Tính năng Dashboard
| Tính năng | Mô tả |
|-----------|-------|
| **Real-time updates** | Cập nhật dữ liệu tức thì khi ESP32 gửi lên |
| **Station cards** | Hiển thị từng trạm với màu sắc theo mức ồn |
| **Line chart** | Biểu đồ đường theo dõi lịch sử 20/50/100 điểm |
| **Alert history** | Lịch sử các lần cảnh báo vượt ngưỡng |
| **Statistics** | Min, Max, Trung bình, Số lần cảnh báo |
| **Demo mode** | Dữ liệu mẫu khi chưa kết nối Firebase |

---

## PHỤ LỤC: THANG MỨC ỒN THAM KHẢO

| Mức (dB) | Môi trường tương đương | Tác động |
|----------|------------------------|---------|
| 0 – 30   | Im lặng hoàn toàn, thư viện đêm | An toàn |
| 30 – 50  | Thì thầm, vùng ngoại ô đêm | An toàn |
| 50 – 60  | Hội thoại bình thường | An toàn |
| 60 – 70  | Tiếng máy điều hòa, TV bình thường | Chú ý |
| 70 – 80  | Tiếng ồn văn phòng, nơi công cộng | Cần quản lý |
| **80 – 90** | **Xe máy, nhà máy** | **⚠ NGƯỠNG CẢNH BÁO** |
| 90 – 100 | Xe tải, máy cưa | Nguy hiểm nếu tiếp xúc lâu |
| 100+     | Loa concert, máy khoan | Rất nguy hiểm |

**Tiêu chuẩn Việt Nam (QCVN 26:2010/BTNMT):**
- Khu dân cư ban ngày: ≤ 70 dB
- Khu dân cư ban đêm: ≤ 55 dB
- Khu vực thương mại, dịch vụ: ≤ 75 dB (ngày) / ≤ 55 dB (đêm)

---

## PHỤ LỤC: CẤU TRÚC DỮ LIỆU FIREBASE

```
Firebase Realtime Database
└── stations/
    ├── station_01/
    │   ├── current_db: 62.5           (float - mức dB hiện tại)
    │   ├── is_alert: false            (boolean - trạng thái cảnh báo)
    │   ├── timestamp: "2025-01-15 10:30:00"  (string - thời gian)
    │   ├── location: "Phòng Lab 1"   (string - địa điểm)
    │   └── history/
    │       ├── -NxAbC...: { db: 62.5, alert: false, time: "..." }
    │       └── -NxDeF...: { db: 65.2, alert: false, time: "..." }
    └── station_02/
        └── ...
```
