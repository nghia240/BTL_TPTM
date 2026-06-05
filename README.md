# 🔊 TRẠM GIÁM SÁT TIẾNG ỒN THÔNG MINH
### Smart Noise Monitoring Station — IoT Project

---

## 📁 CẤU TRÚC THƯ MỤC

```
noise-monitor/
├── README.md                    ← File này
├── firmware/
│   └── noise_monitor.ino        ← Code ESP32 (Arduino IDE)
├── docs/
│   ├── hardware_wiring.md       ← Sơ đồ đấu nối phần cứng
│   └── operation_guide.md       ← Hướng dẫn vận hành & hiệu chuẩn
└── web/
    └── index.html               ← Web Dashboard (Firebase + Chart.js)
```

---

## 🛠 THÀNH PHẦN HỆ THỐNG

| Thành phần | Chi tiết |
|------------|----------|
| Vi điều khiển | ESP32 DevKit V1 |
| Cảm biến âm thanh | MAX4466 (Analog, 2.4–5.5V) |
| Hiển thị | OLED 0.96" SSD1306 (I2C) |
| Cảnh báo | Buzzer 5V Active + Transistor NPN |
| Cloud | Firebase Realtime Database |
| Dashboard | HTML + Chart.js + Firebase JS SDK |

---

## ⚡ TÍNH NĂNG CHÍNH

- **Đo liên tục**: Lấy mẫu mỗi 50ms, gửi Firebase mỗi 5 giây
- **Hiển thị OLED**: Giá trị dB + thanh mức ồn + trạng thái WiFi
- **Cảnh báo thông minh**: Buzzer kêu nhịp khi vượt 80 dB
- **Dashboard Real-time**: Biểu đồ đường + thẻ trạm + lịch sử cảnh báo
- **Hiệu chuẩn dễ dàng**: Biến `CALIBRATION_OFFSET` điều chỉnh đơn giản
- **Đa trạm**: Hỗ trợ nhiều ESP32 cùng gửi lên 1 Firebase project

---

## 🚀 HƯỚNG DẪN NHANH

1. **Đấu nối phần cứng** → Xem `docs/hardware_wiring.md`
2. **Nạp firmware** → Mở `firmware/noise_monitor.ino` trong Arduino IDE
3. **Cập nhật WiFi & Firebase** → Chỉnh sửa PHẦN 2 trong file .ino
4. **Upload & kiểm tra** → Serial Monitor 115200 baud
5. **Mở Dashboard** → Mở `web/index.html` trong trình duyệt
6. **Hiệu chuẩn** → Theo hướng dẫn trong `docs/operation_guide.md`

---

## 📦 THƯ VIỆN CẦN CÀI (Arduino Library Manager)

```
1. Firebase ESP32 Client (by Mobizt) >= 4.3.0
2. Adafruit SSD1306                  >= 2.5.7
3. Adafruit GFX Library              >= 1.11.9
4. ArduinoJson (version 6.x)         >= 6.21.0
```

---

## 📐 CÔNG THỨC TÍNH dB

```
Biên độ Peak-to-Peak (PP) = ADC_Max - ADC_Min  [0 ~ 4095]
Điện áp (V)               = PP × 3.3 / 4095
dB                         = 20 × log₁₀(V) + CALIBRATION_OFFSET
```

---

## 🔗 TÀI LIỆU THAM KHẢO

- ESP32 Pinout: https://randomnerdtutorials.com/esp32-pinout-reference-gpios/
- Firebase ESP32: https://github.com/mobizt/Firebase-ESP32
- MAX4466 Datasheet: https://www.maximintegrated.com/en/products/analog/audio/MAX4466.html
- QCVN 26:2010/BTNMT: Quy chuẩn tiếng ồn Việt Nam

---

*Phiên bản: 1.0.0 | Năm: 2025*
