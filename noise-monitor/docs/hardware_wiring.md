# HƯỚNG DẪN KẾT NỐI PHẦN CỨNG
## Trạm Giám Sát Tiếng Ồn Thông Minh

---

## 1. DANH SÁCH LINH KIỆN

| STT | Linh kiện          | Mô tả                          | Số lượng |
|-----|--------------------|--------------------------------|----------|
| 1   | ESP32 DevKit V1    | Vi điều khiển chính            | 1        |
| 2   | MAX4466            | Module khuếch đại microphone   | 1        |
| 3   | OLED 0.96" SSD1306 | Màn hình hiển thị I2C          | 1        |
| 4   | Buzzer 5V Active   | Còi báo động                   | 1        |
| 5   | Transistor NPN S8050 | Điều khiển Buzzer            | 1        |
| 6   | Điện trở 1kΩ       | Hạn dòng Base transistor       | 1        |
| 7   | Tụ 100µF/10V       | Lọc nguồn cho MAX4466          | 1        |
| 8   | Tụ 100nF ceramic   | Bypass capacitor               | 2        |
| 9   | Dây dupont          | Kết nối                        | 20       |
| 10  | Breadboard          | Bo mạch thử nghiệm             | 1        |

---

## 2. SƠ ĐỒ ĐẤU NỐI CHI TIẾT

### 2.1. MAX4466 → ESP32

```
MAX4466 Module          ESP32 DevKit V1
┌──────────────┐        ┌─────────────────┐
│              │        │                 │
│  VCC  ───────┼────────┼─── 3.3V        │
│              │        │                 │
│  GND  ───────┼────────┼─── GND         │
│              │        │                 │
│  OUT  ───────┼────────┼─── GPIO34 (ADC)│
│              │        │                 │
└──────────────┘        └─────────────────┘

⚠️  QUAN TRỌNG:
- Dùng 3.3V cho MAX4466 (KHÔNG dùng 5V vì ESP32 ADC tối đa 3.3V)
- GPIO34 trên ESP32 là INPUT ONLY (chỉ đọc, không ghi được)
- Thêm tụ 100µF song song với VCC-GND của MAX4466
- Thêm tụ 100nF ceramic gần chân VCC của MAX4466
```

**Bảng nối MAX4466:**

| MAX4466 Pin | ESP32 Pin | Ghi chú |
|-------------|-----------|---------|
| VCC | 3.3V | Cấp nguồn 3.3V |
| GND | GND | Nối đất chung |
| OUT | GPIO34 | Tín hiệu analog âm thanh |

---

### 2.2. OLED SSD1306 → ESP32 (Giao tiếp I2C)

```
OLED SSD1306            ESP32 DevKit V1
┌──────────────┐        ┌─────────────────┐
│              │        │                 │
│  VCC  ───────┼────────┼─── 3.3V        │
│              │        │                 │
│  GND  ───────┼────────┼─── GND         │
│              │        │                 │
│  SCL  ───────┼────────┼─── GPIO22 (SCL)│
│              │        │                 │
│  SDA  ───────┼────────┼─── GPIO21 (SDA)│
│              │        │                 │
└──────────────┘        └─────────────────┘

ℹ️  I2C mặc định của ESP32:
    SDA = GPIO21
    SCL = GPIO22
    Tốc độ: 400kHz (Fast Mode)
```

**Bảng nối OLED:**

| OLED Pin | ESP32 Pin | Ghi chú |
|----------|-----------|---------|
| VCC | 3.3V | Cấp nguồn |
| GND | GND | Nối đất |
| SCL | GPIO22 | Clock I2C |
| SDA | GPIO21 | Data I2C |

---

### 2.3. Buzzer → ESP32 (Qua Transistor)

```
⚠️  KHÔNG nối Buzzer 5V trực tiếp vào GPIO!
    GPIO ESP32 chỉ cung cấp 3.3V / 12mA tối đa
    Dùng transistor NPN để khuếch đại dòng điện

ESP32 GPIO26          Transistor S8050        Buzzer 5V
    │                 ┌────────────┐
    │   Điện trở 1kΩ  │            │
    ├───[===1kΩ===]───┤ B (Base)   │
    │                 │            │
    │                 │ C (Collector)──────────┤ (+) Buzzer
    │                 │            │           │
    │                 │ E (Emitter)─────┐      │ (-) Buzzer ──── GND
    │                 └────────────┘   │
    │                                  │
    └──────────────────────────────────┴──── GND ESP32

    Nguồn 5V (từ VIN của ESP32) nối vào (+) Buzzer
```

**Bảng nối Buzzer:**

| Kết nối | Điểm đầu | Điểm cuối | Ghi chú |
|---------|----------|-----------|---------|
| GPIO26 → Base | ESP32 GPIO26 | Chân B qua điện trở 1kΩ | Tín hiệu điều khiển |
| Collector → Buzzer+ | Chân C S8050 | Chân (+) Buzzer | Dẫn dòng buzzer |
| Emitter → GND | Chân E S8050 | GND | Nối đất |
| VIN → Buzzer+ | VIN ESP32 (5V từ USB) | Chân (+) Buzzer | Nguồn 5V cho buzzer |
| Buzzer- → GND | Chân (-) Buzzer | GND | Nối đất |

---

## 3. SƠ ĐỒ TỔNG THỂ (ASCII Art)

```
                    ┌─────────────────────────────────┐
                    │        ESP32 DevKit V1           │
                    │                                  │
        MAX4466     │  3.3V ──────────────────── 3.3V │
       ┌────────┐   │  GND ───────────────────── GND  │
 Micro │VCC─────┼───┤  GPIO34 ←── OUT               │
   │   │GND─────┼───┤                                  │
   │   │OUT─────┼───┘  GPIO21 (SDA) ─────────── SDA   │
       └────────┘   │  GPIO22 (SCL) ─────────── SCL   │
                    │                         ┌──────┐ │
      [100µF]       │                         │ OLED │ │
      [100nF]       │  GPIO26 ──[1kΩ]──┐     │SSD   │ │
   (lọc nguồn)     │                   │B    │1306  │ │
                    │  VIN (5V) ────────┤C S8050    │ │
                    │                   │E    └──────┘ │
                    │  GND ─────────────┘             │
                    │              │                   │
                    │           (+)Buzzer(-)            │
                    │           Active 5V              │
                    └─────────────────────────────────┘
```

---

## 4. LƯU Ý CHỐNG NHIỄU NGUỒN CHO CẢM BIẾN ÂM THANH

### Vấn đề thường gặp:
Giá trị dB nhảy loạn dù môi trường im lặng → nguyên nhân do **nhiễu nguồn điện**.

### Giải pháp:

#### 4.1. Tụ lọc nguồn (BẮT BUỘC)
```
3.3V ───┬────── VCC (MAX4466)
        │
       [100µF]  ← Tụ điện phân (lọc nhiễu tần số thấp)
        │
       [100nF]  ← Tụ ceramic (lọc nhiễu tần số cao, đặt CỰC GẦN chân VCC)
        │
GND  ───┴────── GND (MAX4466)
```

#### 4.2. Đi dây đúng cách
- **Dây GND**: Dùng dây ngắn nhất có thể, tất cả GND nối chung 1 điểm (Star Grounding)
- **Dây tín hiệu OUT**: Không đi gần dây nguồn, không đi vòng dài
- **Bọc màn (Shield)**: Nếu môi trường nhiều nhiễu, dùng dây coaxial cho tín hiệu

#### 4.3. Cài đặt ADC Averaging trong code
```cpp
// Thay vì đọc 1 lần, đọc nhiều lần lấy trung bình
int readAveragedADC(int pin, int samples = 10) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delayMicroseconds(100);
  }
  return sum / samples;
}
```

#### 4.4. Tránh nhiễu WiFi
ESP32 phát WiFi gây nhiễu ADC! Giải pháp:
```cpp
// Đọc ADC khi WiFi không transmit (trong khoảng nghỉ giữa các lần gửi)
// Hoặc dùng ADC1 (GPIO32-39) thay vì ADC2 (ADC2 bị ảnh hưởng bởi WiFi)
// GPIO34 thuộc ADC1 → ĐÃ ĐÚNG ✓
```

---

## 5. KIỂM TRA ĐẤU NỐI

### Checklist trước khi cấp điện:
- [ ] Đo điện trở giữa 3.3V và GND: phải > 100Ω (nếu < 10Ω → bị chập)
- [ ] Kiểm tra địa chỉ I2C bằng I2C Scanner sketch
- [ ] Đảm bảo MAX4466 dùng 3.3V (không phải 5V)
- [ ] Transistor S8050: B=Base, C=Collector, E=Emitter (kiểm tra datasheet)

### I2C Scanner (chạy để tìm địa chỉ OLED):
```cpp
#include <Wire.h>
void setup() {
  Wire.begin();
  Serial.begin(115200);
  byte addr;
  Wire.beginTransmission(addr=0x3C);
  Serial.println(Wire.endTransmission()==0 ? "OLED tại 0x3C" : "Thử 0x3D");
}
void loop(){}
```

---

## 6. THÔNG SỐ KỸ THUẬT MAX4466

| Thông số | Giá trị |
|----------|---------|
| Điện áp hoạt động | 2.4V – 5.5V |
| Dòng tiêu thụ | ~100µA |
| Gain có thể điều chỉnh | 25x đến 125x |
| Dải tần | 20Hz – 20kHz |
| Đầu ra | Analog (điện áp xoay chiều trên nền DC) |
| Điện áp đầu ra (tĩnh) | VCC/2 ≈ 1.65V (khi dùng 3.3V) |

### Điều chỉnh Gain (độ nhạy):
- Trên module MAX4466 có **biến trở (trimmer)** nhỏ
- Vặn theo chiều kim đồng hồ → tăng gain → nhạy hơn
- Vặn ngược chiều kim đồng hồ → giảm gain → kém nhạy hơn
- **Khuyến nghị**: Đặt gain ở mức giữa, hiệu chuẩn bằng `CALIBRATION_OFFSET` trong code
