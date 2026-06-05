/*
 * ============================================================
 *  TRẠM GIÁM SÁT TIẾNG ỒN THÔNG MINH — TRẠM 02
 *  Firmware cho ESP32 DevKit V1
 *  Cảm biến: MAX4466 | OLED SSD1306 | Buzzer | Firebase
 * ============================================================
 *  Tác giả  : Dự án IoT Giám Sát Tiếng Ồn
 *  Phiên bản: 2.0.0
 *  Ngày     : 2025
 * ============================================================
 */

// ============================================================
// PHẦN 1: KHAI BÁO THƯ VIỆN
// ============================================================
#include <WiFi.h>                    // Kết nối WiFi cho ESP32
#include <FirebaseESP32.h>           // Giao tiếp với Firebase Realtime Database
#include <addons/TokenHelper.h>      // Hỗ trợ xác thực Token Firebase
#include <addons/RTDBHelper.h>       // Hỗ trợ Realtime Database Firebase
#include <Wire.h>                    // Giao tiếp I2C (dùng cho OLED)
#include <Adafruit_GFX.h>            // Thư viện đồ họa cơ sở cho OLED
#include <Adafruit_SSD1306.h>        // Driver màn hình OLED SSD1306
#include <ArduinoJson.h>             // Đóng gói dữ liệu dạng JSON
#include <time.h>                    // Lấy thời gian thực qua NTP

// ============================================================
// PHẦN 2: CẤU HÌNH HỆ THỐNG - CHỈNH SỬA Ở ĐÂY
// ============================================================

/*
 * ============================================================
 *  TRẠM GIÁM SÁT TIẾNG ỒN THÔNG MINH — TRẠM 02
 *  Firmware cho ESP32 DevKit V1
 *  Cảm biến: MAX4466 | OLED SSD1306 | Buzzer | Firebase
 * ============================================================
 *  Tác giả  : Dự án IoT Giám Sát Tiếng Ồn
 *  Phiên bản: 2.0.0
 *  Ngày     : 2025
 * ============================================================
 */

// ============================================================
// PHẦN 1: KHAI BÁO THƯ VIỆN
// ============================================================
#include <WiFi.h>                    // Kết nối WiFi cho ESP32
#include <FirebaseESP32.h>           // Giao tiếp với Firebase Realtime Database
#include <addons/TokenHelper.h>      // Hỗ trợ xác thực Token Firebase
#include <addons/RTDBHelper.h>       // Hỗ trợ Realtime Database Firebase
#include <Wire.h>                    // Giao tiếp I2C (dùng cho OLED)
#include <Adafruit_GFX.h>            // Thư viện đồ họa cơ sở cho OLED
#include <Adafruit_SSD1306.h>        // Driver màn hình OLED SSD1306
#include <ArduinoJson.h>             // Đóng gói dữ liệu dạng JSON
#include <time.h>                    // Lấy thời gian thực qua NTP

// ============================================================
// PHẦN 2: CẤU HÌNH HỆ THỐNG - CHỈNH SỬA Ở ĐÂY
// ============================================================

// --- Cấu hình WiFi --- (⚠ THAY BẰNG WIFI CỦA BẠN)
#define WIFI_SSID       "DIEN_TEN_WIFI_VAO_DAY"
#define WIFI_PASSWORD   "DIEN_MAT_KHAU_WIFI_VAO_DAY"

// --- Cấu hình Firebase ---
// Firebase Host: lấy từ Firebase Console > Realtime Database > URL
#define FIREBASE_HOST   "smart-noise-monitor-default-rtdb.asia-southeast1.firebasedatabase.app"
// Database Secret: lấy từ Firebase Console > Project Settings > Service accounts > Database secrets
#define FIREBASE_AUTH   "DIEN_DATABASE_SECRET_VAO_DAY"

// --- Cấu hình chân GPIO ---
#define PIN_MICROPHONE  34    // Chân Analog Input đọc MAX4466 (chỉ INPUT, không OUTPUT được)
#define PIN_BUZZER      26    // Chân điều khiển Buzzer
#define PIN_LED_STATUS  2     // LED tích hợp trên board (báo trạng thái WiFi)

// --- Cấu hình OLED ---
#define OLED_WIDTH      128   // Chiều rộng màn hình (pixel)
#define OLED_HEIGHT     64    // Chiều cao màn hình (pixel)
#define OLED_RESET      -1    // Không dùng chân Reset (-1 = dùng Reset của ESP32)
#define OLED_I2C_ADDR   0x3C  // Địa chỉ I2C của OLED (thường là 0x3C hoặc 0x3D)

// --- Cấu hình đo tiếng ồn ---
#define SAMPLE_WINDOW   50    // Cửa sổ lấy mẫu âm thanh: 50ms (đủ để bắt âm tần thấp 20Hz)
#define SAMPLE_COUNT    100   // Số lần lấy mẫu trong cửa sổ thời gian
#define DB_THRESHOLD    80.0  // Ngưỡng cảnh báo tiếng ồn (dB)
#define DB_CRITICAL     95.0  // Ngưỡng nguy hiểm (dB) - buzzer kêu nhanh hơn
#define SEND_INTERVAL   1000  // Gửi dữ liệu lên Firebase mỗi 1 giây (ms) - SIÊU REALTIME

// --- Hệ số hiệu chuẩn ---
// QUAN TRỌNG: Điều chỉnh giá trị này sau khi so sánh với máy đo chuẩn
// Nếu thiết bị đo thấp hơn máy chuẩn X dB → tăng CALIBRATION_OFFSET lên X
// Nếu thiết bị đo cao hơn máy chuẩn X dB  → giảm CALIBRATION_OFFSET xuống X
#define CALIBRATION_OFFSET  83.0  // Offset hiệu chuẩn (dB), giá trị dương = cộng thêm

// --- Điện áp tham chiếu ADC ---
#define ADC_REF_VOLTAGE  3.3   // Điện áp tham chiếu của ESP32 (3.3V)
#define ADC_RESOLUTION   4095  // Độ phân giải ADC 12-bit (2^12 - 1)

// --- Bộ lọc Moving Average ---
#define MA_FILTER_SIZE   5     // Số mẫu để tính trung bình trượt (ổn định giá trị)

// --- Giới hạn lịch sử Firebase ---
#define MAX_HISTORY_RECORDS  288  // Giữ tối đa 288 bản ghi (~24h với interval 5s * 12 = 1 phút)

// --- WiFi Reconnect ---
#define WIFI_RECONNECT_INTERVAL  10000  // Thử kết nối lại WiFi mỗi 10 giây

// ============================================================
// PHẦN 3: KHAI BÁO ĐỐI TƯỢNG TOÀN CỤC
// ============================================================

// Đối tượng màn hình OLED
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);

// Đối tượng Firebase
FirebaseData   firebaseData;    // Đối tượng chứa dữ liệu giao tiếp Firebase
FirebaseAuth   firebaseAuth;    // Đối tượng xác thực
FirebaseConfig firebaseConfig;  // Đối tượng cấu hình Firebase

// Biến trạng thái hệ thống
float    currentDB       = 0.0;   // Giá trị dB hiện tại (đã lọc)
float    rawDB           = 0.0;   // Giá trị dB thô (chưa lọc)
bool     isAlerting      = false;  // Trạng thái cảnh báo
unsigned long lastSendTime     = 0;   // Thời điểm gửi Firebase lần cuối
unsigned long lastBuzzTime     = 0;   // Thời điểm Buzzer kêu lần cuối
unsigned long lastWiFiCheck    = 0;   // Thời điểm kiểm tra WiFi lần cuối
bool     buzzState       = false;  // Trạng thái Buzzer (bật/tắt xen kẽ)
String   stationID       = "station_02";   // ID của trạm này
String   stationLocation = "Hành lang A";  // Địa điểm của trạm
int      sendCount       = 0;      // Đếm số lần gửi (để trim history)
int      historyIntervalCount = 0; // Bộ đếm gửi history để tránh quá tải database

// Bộ lọc Moving Average
float    maBuffer[MA_FILTER_SIZE]; // Mảng lưu các mẫu gần nhất
int      maIndex = 0;              // Chỉ số mẫu hiện tại
bool     maFilled = false;         // Đã đầy buffer chưa

// ============================================================
// PHẦN 4: HÀM THIẾT LẬP (SETUP)
// ============================================================
void setup() {
  // Khởi động Serial để debug
  Serial.begin(115200);
  Serial.println("\n========================================");
  Serial.println("  TRẠM GIÁM SÁT TIẾNG ỒN THÔNG MINH");
  Serial.println("  Firmware v2.0.0");
  Serial.println("========================================");

  // Cấu hình chân I/O
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_STATUS, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);   // Tắt buzzer ban đầu
  digitalWrite(PIN_LED_STATUS, LOW);

  // Cấu hình ADC: Độ phân giải 12-bit, suy giảm 11dB để đọc full range 0-3.3V
  analogReadResolution(12);           // 12-bit = giá trị 0~4095
  analogSetAttenuation(ADC_11db);     // Đọc được điện áp 0 ~ 3.3V

  // Khởi tạo bộ lọc Moving Average
  initMovingAverage();

  // Khởi động màn hình OLED
  initOLED();

  // Kết nối WiFi
  connectWiFi();

  // Đồng bộ thời gian NTP
  syncNTP();

  // Khởi động Firebase
  initFirebase();

  Serial.println("[READY] Hệ thống sẵn sàng hoạt động!");
}

// ============================================================
// PHẦN 5: VÒNG LẶP CHÍNH (LOOP)
// ============================================================
void loop() {
  unsigned long currentTime = millis();

  // --- Bước 0: Kiểm tra và kết nối lại WiFi nếu mất ---
  if (currentTime - lastWiFiCheck >= WIFI_RECONNECT_INTERVAL) {
    checkWiFiReconnect();
    lastWiFiCheck = currentTime;
  }

  // --- Bước 1: Đọc và tính toán mức dB ---
  rawDB = measureDecibelsRaw();
  currentDB = applyMovingAverage(rawDB);

  // --- Bước 2: Kiểm tra ngưỡng cảnh báo ---
  isAlerting = (currentDB >= DB_THRESHOLD);

  // --- Bước 3: Xử lý Buzzer nhịp điệu (thay đổi theo mức nghiêm trọng) ---
  handleBuzzer(currentTime);

  // --- Bước 4: Cập nhật màn hình OLED ---
  updateOLED();

  // --- Bước 5: Gửi dữ liệu lên Firebase mỗi SEND_INTERVAL ms ---
  if (currentTime - lastSendTime >= SEND_INTERVAL) {
    sendToFirebase();
    lastSendTime = currentTime;
  }

  // In log ra Serial Monitor
  Serial.printf("[MEASURE] Raw: %.1f dB | Filtered: %.1f dB | Alert: %s\n",
                rawDB, currentDB,
                isAlerting ? "CÓ" : "Không");

  delay(100); // Nghỉ 100ms trước vòng lặp tiếp theo
}

// ============================================================
// PHẦN 6: HÀM ĐO TIẾNG ỒN (THUẬT TOÁN CHÍNH)
// ============================================================
/*
 * Thuật toán:
 * 1. Lấy nhiều mẫu ADC trong khoảng thời gian SAMPLE_WINDOW
 * 2. Tìm giá trị Peak-to-Peak (biên độ dao động)
 * 3. Chuyển sang điện áp (V)
 * 4. Áp dụng công thức logarithm để ra dB
 *
 * Công thức dB:
 *   dB = 20 * log10(Vpeak / Vref) + offset
 *   Trong đó Vref là điện áp khi môi trường im lặng hoàn toàn
 */
float measureDecibelsRaw() {
  unsigned long startMillis = millis();
  int signalMax = 0;
  int signalMin = ADC_RESOLUTION;
  int sample;

  // Lấy mẫu liên tục trong SAMPLE_WINDOW ms
  while (millis() - startMillis < SAMPLE_WINDOW) {
    sample = analogRead(PIN_MICROPHONE);  // Đọc giá trị ADC (0 ~ 4095)

    if (sample > signalMax) signalMax = sample;  // Cập nhật giá trị cực đại
    if (sample < signalMin) signalMin = sample;  // Cập nhật giá trị cực tiểu
  }

  // Tính biên độ Peak-to-Peak (PP)
  int peakToPeak = signalMax - signalMin;

  // In thông tin ADC thô để debug phần cứng
  if (millis() % 2000 < 150) { // Chỉ in mỗi ~2 giây để không spam Serial Monitor
    Serial.printf("[DEBUG ADC] Min: %d | Max: %d | Peak-to-Peak: %d\n", signalMin, signalMax, peakToPeak);
  }

  // Chống nhiễu: Nếu biên độ quá nhỏ (nhiễu nền), coi là im lặng
  if (peakToPeak < 10) peakToPeak = 10;

  // Chuyển đổi sang điện áp (V)
  float voltage = (peakToPeak * ADC_REF_VOLTAGE) / ADC_RESOLUTION;

  // Đảm bảo điện áp tối thiểu để tránh log(0)
  if (voltage < 0.001) voltage = 0.001;

  /*
   * Công thức chuyển đổi sang dB:
   *   dB = 20 * log10(voltage / V_ref_silence)
   * Trong thực tế, V_ref_silence ≈ 0.00631 V (tương đương ~0 dBSPL tham chiếu)
   * Giá trị này được tích hợp vào CALIBRATION_OFFSET
   *
   * Công thức đơn giản hóa:
   *   dB = 20 * log10(voltage) + CALIBRATION_OFFSET
   */
  float db = 20.0 * log10(voltage) + CALIBRATION_OFFSET;

  // Giới hạn phạm vi hợp lệ (30 ~ 120 dB)
  db = constrain(db, 30.0, 120.0);

  return db;
}

// ============================================================
// PHẦN 7: BỘ LỌC TRUNG BÌNH TRƯỢT (MOVING AVERAGE)
// ============================================================
/*
 * Moving Average Filter giúp:
 * - Loại bỏ nhiễu đột biến từ cảm biến
 * - Cho giá trị dB ổn định và mượt hơn
 * - Giảm "nhảy số" trên OLED và dashboard
 */
void initMovingAverage() {
  for (int i = 0; i < MA_FILTER_SIZE; i++) {
    maBuffer[i] = 0.0;
  }
  maIndex = 0;
  maFilled = false;
}

float applyMovingAverage(float newValue) {
  maBuffer[maIndex] = newValue;
  maIndex++;

  if (maIndex >= MA_FILTER_SIZE) {
    maIndex = 0;
    maFilled = true;
  }

  // Tính trung bình
  int count = maFilled ? MA_FILTER_SIZE : maIndex;
  if (count == 0) return newValue;

  float sum = 0.0;
  for (int i = 0; i < count; i++) {
    sum += maBuffer[i];
  }

  return sum / count;
}

// ============================================================
// PHẦN 8: XỬ LÝ BUZZER CẢNH BÁO THÔNG MINH
// ============================================================
/*
 * Buzzer kêu theo nhịp thay đổi tùy mức nghiêm trọng:
 * - 80~95 dB: Nhịp chậm (kêu 300ms, tắt 300ms)
 * - >95 dB:   Nhịp nhanh (kêu 100ms, tắt 100ms) → khẩn cấp
 * Sử dụng millis() thay vì delay() để không chặn vòng lặp chính
 */
void handleBuzzer(unsigned long currentTime) {
  if (isAlerting) {
    // Xác định nhịp kêu dựa trên mức dB
    unsigned long buzzInterval;
    if (currentDB >= DB_CRITICAL) {
      buzzInterval = 100;  // Nhịp nhanh - nguy hiểm cao
    } else {
      buzzInterval = 300;  // Nhịp chậm - cảnh báo thường
    }

    // Đổi trạng thái Buzzer theo nhịp
    if (currentTime - lastBuzzTime >= buzzInterval) {
      buzzState = !buzzState;
      digitalWrite(PIN_BUZZER, buzzState ? HIGH : LOW);
      lastBuzzTime = currentTime;
    }
  } else {
    // Tắt Buzzer khi không cảnh báo
    digitalWrite(PIN_BUZZER, LOW);
    buzzState = false;
  }
}

// ============================================================
// PHẦN 9: HIỂN THỊ OLED
// ============================================================
void updateOLED() {
  display.clearDisplay();

  // --- Tiêu đề ---
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("NOISE MONITOR");

  // Hiển thị trạng thái WiFi
  display.setCursor(90, 0);
  display.print(WiFi.status() == WL_CONNECTED ? "WiFi:OK" : "WiFi:X");

  // Đường kẻ ngang
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  // --- Hiển thị giá trị dB lớn ở giữa ---
  display.setTextSize(3);  // Font size lớn
  display.setCursor(10, 18);
  display.printf("%.0f", currentDB);

  display.setTextSize(1);
  display.setCursor(85, 25);
  display.print("dB");

  // --- Thanh mức ồn (Sound Bar) ---
  display.setCursor(0, 50);
  display.print("Min");
  display.setCursor(100, 50);
  display.print("Max");

  // Vẽ khung thanh
  display.drawRect(0, 58, 128, 6, SSD1306_WHITE);
  // Vẽ mức đầy (map từ 30-120dB sang 0-126 pixel)
  int barWidth = map((int)currentDB, 30, 120, 0, 126);
  barWidth = constrain(barWidth, 0, 126);
  display.fillRect(1, 59, barWidth, 4, SSD1306_WHITE);

  // --- Cảnh báo ---
  if (isAlerting) {
    display.setTextSize(1);
    display.setCursor(30, 50);
    // Nhấp nháy chữ ALERT
    if ((millis() / 500) % 2 == 0) {
      display.print("! CANH BAO !");
    }
  }

  display.display();  // Xuất buffer ra màn hình
}

// ============================================================
// PHẦN 10: GỬI DỮ LIỆU LÊN FIREBASE (JSON TỐI ƯU)
// ============================================================
void sendToFirebase() {
  if (!Firebase.ready()) {
    Serial.println("[FIREBASE] Chưa sẵn sàng, bỏ qua lần gửi này.");
    return;
  }

  // Lấy thời gian hiện tại
  time_t now;
  time(&now);
  char timeStr[25];
  strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", localtime(&now));

  // --- Đóng gói toàn bộ dữ liệu hiện tại vào 1 JSON duy nhất ---
  // Thay vì gọi 4 lần Firebase.set riêng lẻ, gửi 1 lần duy nhất = nhanh hơn
  String basePath = "/stations/" + stationID;

  FirebaseJson currentJson;
  currentJson.set("current_db", currentDB);
  currentJson.set("is_alert", isAlerting);
  currentJson.set("timestamp", String(timeStr));
  currentJson.set("location", stationLocation);

  if (Firebase.updateNode(firebaseData, basePath, currentJson)) {
    Serial.printf("[FIREBASE] Cập nhật trạm OK: %.1f dB\n", currentDB);
  } else {
    Serial.println("[FIREBASE] Lỗi cập nhật: " + firebaseData.errorReason());
  }

  // --- Thêm vào lịch sử (chỉ gửi mỗi 10 giây = 10 lần chạy khi SEND_INTERVAL = 1000ms) ---
  historyIntervalCount++;
  if (historyIntervalCount >= 10) {
    FirebaseJson historyJson;
    historyJson.set("db", currentDB);
    historyJson.set("alert", isAlerting);
    historyJson.set("time", String(timeStr));
    historyJson.set("unix", (int)now);

    if (Firebase.pushJSON(firebaseData, basePath + "/history", historyJson)) {
      Serial.printf("[FIREBASE] Gửi history OK: %.1f dB | %s\n", currentDB, timeStr);
      // Nhấp nháy LED báo gửi thành công
      digitalWrite(PIN_LED_STATUS, HIGH);
      delay(50);
      digitalWrite(PIN_LED_STATUS, LOW);
    } else {
      Serial.println("[FIREBASE] Gửi history thất bại: " + firebaseData.errorReason());
    }
    historyIntervalCount = 0;

    // --- Tự cắt lịch sử nếu quá nhiều (mỗi 50 lần gửi history kiểm tra 1 lần) ---
    sendCount++;
    if (sendCount >= 50) {
      trimHistory(basePath + "/history");
      sendCount = 0;
    }
  }
}

// ============================================================
// PHẦN 11: CẮT LỊCH SỬ FIREBASE (TRIM HISTORY)
// ============================================================
/*
 * Giữ tối đa MAX_HISTORY_RECORDS bản ghi trong Firebase
 * Xóa các bản ghi cũ nhất nếu vượt quá giới hạn
 * Chạy định kỳ mỗi 50 lần gửi (~250 giây) để giảm tải
 */
void trimHistory(String historyPath) {
  Serial.println("[TRIM] Kiểm tra kích thước lịch sử...");

  // Đếm số bản ghi hiện có bằng cách query orderByKey limitToFirst
  FirebaseData countData;
  if (Firebase.getJSON(countData, historyPath)) {
    FirebaseJson &json = countData.jsonObject();
    size_t numKeys = json.iteratorBegin();

    if (numKeys > MAX_HISTORY_RECORDS) {
      int toDelete = numKeys - MAX_HISTORY_RECORDS;
      Serial.printf("[TRIM] Cần xóa %d bản ghi cũ (hiện có %d)\n", toDelete, numKeys);

      // Lấy các key cũ nhất để xóa
      String key, value;
      int type;
      int deleted = 0;
      json.iteratorBegin();
      for (size_t i = 0; i < numKeys && deleted < toDelete; i++) {
        json.iteratorGet(i, type, key, value);
        Firebase.deleteNode(firebaseData, historyPath + "/" + key);
        deleted++;
      }
      Serial.printf("[TRIM] Đã xóa %d bản ghi cũ.\n", deleted);
    } else {
      Serial.printf("[TRIM] OK - %d bản ghi (tối đa %d)\n", numKeys, MAX_HISTORY_RECORDS);
    }
    json.iteratorEnd();
  }
}

// ============================================================
// PHẦN 12: CÁC HÀM KHỞI TẠO
// ============================================================

// --- Khởi động màn hình OLED ---
void initOLED() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    Serial.println("[OLED] Không tìm thấy OLED! Kiểm tra kết nối I2C.");
  } else {
    Serial.println("[OLED] Khởi động thành công.");
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(15, 20);
    display.println("NOISE MONITOR");
    display.setCursor(20, 35);
    display.println("Khoi dong...");
    display.display();
    delay(1500);
  }
}

// --- Kết nối WiFi ---
void connectWiFi() {
  Serial.printf("[WiFi] Đang kết nối đến: %s\n", WIFI_SSID);
  display.clearDisplay();
  display.setCursor(0, 20);
  display.print("Ket noi WiFi...");
  display.display();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 30) {
    delay(500);
    Serial.print(".");
    digitalWrite(PIN_LED_STATUS, !digitalRead(PIN_LED_STATUS)); // Nhấp nháy LED
    attempt++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WiFi] Kết nối thành công! IP: %s\n",
                  WiFi.localIP().toString().c_str());
    digitalWrite(PIN_LED_STATUS, HIGH);

    display.clearDisplay();
    display.setCursor(0, 10);
    display.println("WiFi: Thanh cong!");
    display.setCursor(0, 25);
    display.print("IP: ");
    display.println(WiFi.localIP().toString());
    display.display();
    delay(2000);
  } else {
    Serial.println("\n[WiFi] Kết nối thất bại! Kiểm tra SSID/Password.");
  }
}

// --- Kiểm tra và kết nối lại WiFi ---
void checkWiFiReconnect() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Mất kết nối! Đang thử kết nối lại...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempt = 0;
    while (WiFi.status() != WL_CONNECTED && attempt < 10) {
      delay(500);
      attempt++;
    }

    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("[WiFi] Kết nối lại thành công!");
    } else {
      Serial.println("[WiFi] Kết nối lại thất bại, sẽ thử lại sau.");
    }
  }
}

// --- Đồng bộ thời gian NTP ---
void syncNTP() {
  // Múi giờ Việt Nam: GMT+7
  configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov");
  Serial.print("[NTP] Đồng bộ thời gian");
  int attempt = 0;
  time_t now = time(nullptr);
  while (now < 1000000000 && attempt < 20) {
    delay(500);
    Serial.print(".");
    now = time(nullptr);
    attempt++;
  }
  Serial.println(now > 1000000000 ? " OK!" : " Thất bại!");
}

// --- Khởi động Firebase ---
void initFirebase() {
  firebaseConfig.host = FIREBASE_HOST;
  firebaseConfig.signer.tokens.legacy_token = FIREBASE_AUTH;

  // Callback thông báo trạng thái token
  firebaseConfig.token_status_callback = tokenStatusCallback;

  Firebase.begin(&firebaseConfig, &firebaseAuth);
  Firebase.reconnectWiFi(true);

  Serial.println("[FIREBASE] Khởi động Firebase xong.");
}

// --- Cấu hình chân GPIO ---
#define PIN_MICROPHONE  34    // Chân Analog Input đọc MAX4466 (chỉ INPUT, không OUTPUT được)
#define PIN_BUZZER      26    // Chân điều khiển Buzzer
#define PIN_LED_STATUS  2     // LED tích hợp trên board (báo trạng thái WiFi)

// --- Cấu hình OLED ---
#define OLED_WIDTH      128   // Chiều rộng màn hình (pixel)
#define OLED_HEIGHT     64    // Chiều cao màn hình (pixel)
#define OLED_RESET      -1    // Không dùng chân Reset (-1 = dùng Reset của ESP32)
#define OLED_I2C_ADDR   0x3C  // Địa chỉ I2C của OLED (thường là 0x3C hoặc 0x3D)

// --- Cấu hình đo tiếng ồn ---
#define SAMPLE_WINDOW   50    // Cửa sổ lấy mẫu âm thanh: 50ms (đủ để bắt âm tần thấp 20Hz)
#define SAMPLE_COUNT    100   // Số lần lấy mẫu trong cửa sổ thời gian
#define DB_THRESHOLD    80.0  // Ngưỡng cảnh báo tiếng ồn (dB)
#define DB_CRITICAL     95.0  // Ngưỡng nguy hiểm (dB) - buzzer kêu nhanh hơn
#define SEND_INTERVAL   1000  // Gửi dữ liệu lên Firebase mỗi 1 giây (ms) - SIÊU REALTIME

// --- Hệ số hiệu chuẩn ---
// QUAN TRỌNG: Điều chỉnh giá trị này sau khi so sánh với máy đo chuẩn
// Nếu thiết bị đo thấp hơn máy chuẩn X dB → tăng CALIBRATION_OFFSET lên X
// Nếu thiết bị đo cao hơn máy chuẩn X dB  → giảm CALIBRATION_OFFSET xuống X
#define CALIBRATION_OFFSET  83.0  // Offset hiệu chuẩn (dB), giá trị dương = cộng thêm

// --- Điện áp tham chiếu ADC ---
#define ADC_REF_VOLTAGE  3.3   // Điện áp tham chiếu của ESP32 (3.3V)
#define ADC_RESOLUTION   4095  // Độ phân giải ADC 12-bit (2^12 - 1)

// --- Bộ lọc Moving Average ---
#define MA_FILTER_SIZE   5     // Số mẫu để tính trung bình trượt (ổn định giá trị)

// --- Giới hạn lịch sử Firebase ---
#define MAX_HISTORY_RECORDS  288  // Giữ tối đa 288 bản ghi (~24h với interval 5s * 12 = 1 phút)

// --- WiFi Reconnect ---
#define WIFI_RECONNECT_INTERVAL  10000  // Thử kết nối lại WiFi mỗi 10 giây

// ============================================================
// PHẦN 3: KHAI BÁO ĐỐI TƯỢNG TOÀN CỤC
// ============================================================

// Đối tượng màn hình OLED
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);

// Đối tượng Firebase
FirebaseData   firebaseData;    // Đối tượng chứa dữ liệu giao tiếp Firebase
FirebaseAuth   firebaseAuth;    // Đối tượng xác thực
FirebaseConfig firebaseConfig;  // Đối tượng cấu hình Firebase

// Biến trạng thái hệ thống
float    currentDB       = 0.0;   // Giá trị dB hiện tại (đã lọc)
float    rawDB           = 0.0;   // Giá trị dB thô (chưa lọc)
bool     isAlerting      = false;  // Trạng thái cảnh báo
unsigned long lastSendTime     = 0;   // Thời điểm gửi Firebase lần cuối
unsigned long lastBuzzTime     = 0;   // Thời điểm Buzzer kêu lần cuối
unsigned long lastWiFiCheck    = 0;   // Thời điểm kiểm tra WiFi lần cuối
bool     buzzState       = false;  // Trạng thái Buzzer (bật/tắt xen kẽ)
String   stationID       = "station_02";   // ID của trạm này
String   stationLocation = "Hành lang A";  // Địa điểm của trạm
int      sendCount       = 0;      // Đếm số lần gửi (để trim history)
int      historyIntervalCount = 0; // Bộ đếm gửi history để tránh quá tải database

// Bộ lọc Moving Average
float    maBuffer[MA_FILTER_SIZE]; // Mảng lưu các mẫu gần nhất
int      maIndex = 0;              // Chỉ số mẫu hiện tại
bool     maFilled = false;         // Đã đầy buffer chưa

// ============================================================
// PHẦN 4: HÀM THIẾT LẬP (SETUP)
// ============================================================
void setup() {
  // Khởi động Serial để debug
  Serial.begin(115200);
  Serial.println("\n========================================");
  Serial.println("  TRẠM GIÁM SÁT TIẾNG ỒN THÔNG MINH");
  Serial.println("  Firmware v2.0.0");
  Serial.println("========================================");

  // Cấu hình chân I/O
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_STATUS, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);   // Tắt buzzer ban đầu
  digitalWrite(PIN_LED_STATUS, LOW);

  // Cấu hình ADC: Độ phân giải 12-bit, suy giảm 11dB để đọc full range 0-3.3V
  analogReadResolution(12);           // 12-bit = giá trị 0~4095
  analogSetAttenuation(ADC_11db);     // Đọc được điện áp 0 ~ 3.3V

  // Khởi tạo bộ lọc Moving Average
  initMovingAverage();

  // Khởi động màn hình OLED
  initOLED();

  // Kết nối WiFi
  connectWiFi();

  // Đồng bộ thời gian NTP
  syncNTP();

  // Khởi động Firebase
  initFirebase();

  Serial.println("[READY] Hệ thống sẵn sàng hoạt động!");
}

// ============================================================
// PHẦN 5: VÒNG LẶP CHÍNH (LOOP)
// ============================================================
void loop() {
  unsigned long currentTime = millis();

  // --- Bước 0: Kiểm tra và kết nối lại WiFi nếu mất ---
  if (currentTime - lastWiFiCheck >= WIFI_RECONNECT_INTERVAL) {
    checkWiFiReconnect();
    lastWiFiCheck = currentTime;
  }

  // --- Bước 1: Đọc và tính toán mức dB ---
  rawDB = measureDecibelsRaw();
  currentDB = applyMovingAverage(rawDB);

  // --- Bước 2: Kiểm tra ngưỡng cảnh báo ---
  isAlerting = (currentDB >= DB_THRESHOLD);

  // --- Bước 3: Xử lý Buzzer nhịp điệu (thay đổi theo mức nghiêm trọng) ---
  handleBuzzer(currentTime);

  // --- Bước 4: Cập nhật màn hình OLED ---
  updateOLED();

  // --- Bước 5: Gửi dữ liệu lên Firebase mỗi SEND_INTERVAL ms ---
  if (currentTime - lastSendTime >= SEND_INTERVAL) {
    sendToFirebase();
    lastSendTime = currentTime;
  }

  // In log ra Serial Monitor
  Serial.printf("[MEASURE] Raw: %.1f dB | Filtered: %.1f dB | Alert: %s\n",
                rawDB, currentDB,
                isAlerting ? "CÓ" : "Không");

  delay(100); // Nghỉ 100ms trước vòng lặp tiếp theo
}

// ============================================================
// PHẦN 6: HÀM ĐO TIẾNG ỒN (THUẬT TOÁN CHÍNH)
// ============================================================
/*
 * Thuật toán:
 * 1. Lấy nhiều mẫu ADC trong khoảng thời gian SAMPLE_WINDOW
 * 2. Tìm giá trị Peak-to-Peak (biên độ dao động)
 * 3. Chuyển sang điện áp (V)
 * 4. Áp dụng công thức logarithm để ra dB
 *
 * Công thức dB:
 *   dB = 20 * log10(Vpeak / Vref) + offset
 *   Trong đó Vref là điện áp khi môi trường im lặng hoàn toàn
 */
float measureDecibelsRaw() {
  unsigned long startMillis = millis();
  int signalMax = 0;
  int signalMin = ADC_RESOLUTION;
  int sample;

  // Lấy mẫu liên tục trong SAMPLE_WINDOW ms
  while (millis() - startMillis < SAMPLE_WINDOW) {
    sample = analogRead(PIN_MICROPHONE);  // Đọc giá trị ADC (0 ~ 4095)

    if (sample > signalMax) signalMax = sample;  // Cập nhật giá trị cực đại
    if (sample < signalMin) signalMin = sample;  // Cập nhật giá trị cực tiểu
  }

  // Tính biên độ Peak-to-Peak (PP)
  int peakToPeak = signalMax - signalMin;

  // In thông tin ADC thô để debug phần cứng
  if (millis() % 2000 < 150) { // Chỉ in mỗi ~2 giây để không spam Serial Monitor
    Serial.printf("[DEBUG ADC] Min: %d | Max: %d | Peak-to-Peak: %d\n", signalMin, signalMax, peakToPeak);
  }

  // Chống nhiễu: Nếu biên độ quá nhỏ (nhiễu nền), coi là im lặng
  if (peakToPeak < 10) peakToPeak = 10;

  // Chuyển đổi sang điện áp (V)
  float voltage = (peakToPeak * ADC_REF_VOLTAGE) / ADC_RESOLUTION;

  // Đảm bảo điện áp tối thiểu để tránh log(0)
  if (voltage < 0.001) voltage = 0.001;

  /*
   * Công thức chuyển đổi sang dB:
   *   dB = 20 * log10(voltage / V_ref_silence)
   * Trong thực tế, V_ref_silence ≈ 0.00631 V (tương đương ~0 dBSPL tham chiếu)
   * Giá trị này được tích hợp vào CALIBRATION_OFFSET
   *
   * Công thức đơn giản hóa:
   *   dB = 20 * log10(voltage) + CALIBRATION_OFFSET
   */
  float db = 20.0 * log10(voltage) + CALIBRATION_OFFSET;

  // Giới hạn phạm vi hợp lệ (30 ~ 120 dB)
  db = constrain(db, 30.0, 120.0);

  return db;
}

// ============================================================
// PHẦN 7: BỘ LỌC TRUNG BÌNH TRƯỢT (MOVING AVERAGE)
// ============================================================
/*
 * Moving Average Filter giúp:
 * - Loại bỏ nhiễu đột biến từ cảm biến
 * - Cho giá trị dB ổn định và mượt hơn
 * - Giảm "nhảy số" trên OLED và dashboard
 */
void initMovingAverage() {
  for (int i = 0; i < MA_FILTER_SIZE; i++) {
    maBuffer[i] = 0.0;
  }
  maIndex = 0;
  maFilled = false;
}

float applyMovingAverage(float newValue) {
  maBuffer[maIndex] = newValue;
  maIndex++;

  if (maIndex >= MA_FILTER_SIZE) {
    maIndex = 0;
    maFilled = true;
  }

  // Tính trung bình
  int count = maFilled ? MA_FILTER_SIZE : maIndex;
  if (count == 0) return newValue;

  float sum = 0.0;
  for (int i = 0; i < count; i++) {
    sum += maBuffer[i];
  }

  return sum / count;
}

// ============================================================
// PHẦN 8: XỬ LÝ BUZZER CẢNH BÁO THÔNG MINH
// ============================================================
/*
 * Buzzer kêu theo nhịp thay đổi tùy mức nghiêm trọng:
 * - 80~95 dB: Nhịp chậm (kêu 300ms, tắt 300ms)
 * - >95 dB:   Nhịp nhanh (kêu 100ms, tắt 100ms) → khẩn cấp
 * Sử dụng millis() thay vì delay() để không chặn vòng lặp chính
 */
void handleBuzzer(unsigned long currentTime) {
  if (isAlerting) {
    // Xác định nhịp kêu dựa trên mức dB
    unsigned long buzzInterval;
    if (currentDB >= DB_CRITICAL) {
      buzzInterval = 100;  // Nhịp nhanh - nguy hiểm cao
    } else {
      buzzInterval = 300;  // Nhịp chậm - cảnh báo thường
    }

    // Đổi trạng thái Buzzer theo nhịp
    if (currentTime - lastBuzzTime >= buzzInterval) {
      buzzState = !buzzState;
      digitalWrite(PIN_BUZZER, buzzState ? HIGH : LOW);
      lastBuzzTime = currentTime;
    }
  } else {
    // Tắt Buzzer khi không cảnh báo
    digitalWrite(PIN_BUZZER, LOW);
    buzzState = false;
  }
}

// ============================================================
// PHẦN 9: HIỂN THỊ OLED
// ============================================================
void updateOLED() {
  display.clearDisplay();

  // --- Tiêu đề ---
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("NOISE MONITOR");

  // Hiển thị trạng thái WiFi
  display.setCursor(90, 0);
  display.print(WiFi.status() == WL_CONNECTED ? "WiFi:OK" : "WiFi:X");

  // Đường kẻ ngang
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  // --- Hiển thị giá trị dB lớn ở giữa ---
  display.setTextSize(3);  // Font size lớn
  display.setCursor(10, 18);
  display.printf("%.0f", currentDB);

  display.setTextSize(1);
  display.setCursor(85, 25);
  display.print("dB");

  // --- Thanh mức ồn (Sound Bar) ---
  display.setCursor(0, 50);
  display.print("Min");
  display.setCursor(100, 50);
  display.print("Max");

  // Vẽ khung thanh
  display.drawRect(0, 58, 128, 6, SSD1306_WHITE);
  // Vẽ mức đầy (map từ 30-120dB sang 0-126 pixel)
  int barWidth = map((int)currentDB, 30, 120, 0, 126);
  barWidth = constrain(barWidth, 0, 126);
  display.fillRect(1, 59, barWidth, 4, SSD1306_WHITE);

  // --- Cảnh báo ---
  if (isAlerting) {
    display.setTextSize(1);
    display.setCursor(30, 50);
    // Nhấp nháy chữ ALERT
    if ((millis() / 500) % 2 == 0) {
      display.print("! CANH BAO !");
    }
  }

  display.display();  // Xuất buffer ra màn hình
}

// ============================================================
// PHẦN 10: GỬI DỮ LIỆU LÊN FIREBASE (JSON TỐI ƯU)
// ============================================================
void sendToFirebase() {
  if (!Firebase.ready()) {
    Serial.println("[FIREBASE] Chưa sẵn sàng, bỏ qua lần gửi này.");
    return;
  }

  // Lấy thời gian hiện tại
  time_t now;
  time(&now);
  char timeStr[25];
  strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", localtime(&now));

  // --- Đóng gói toàn bộ dữ liệu hiện tại vào 1 JSON duy nhất ---
  // Thay vì gọi 4 lần Firebase.set riêng lẻ, gửi 1 lần duy nhất = nhanh hơn
  String basePath = "/stations/" + stationID;

  FirebaseJson currentJson;
  currentJson.set("current_db", currentDB);
  currentJson.set("is_alert", isAlerting);
  currentJson.set("timestamp", String(timeStr));
  currentJson.set("location", stationLocation);

  if (Firebase.updateNode(firebaseData, basePath, currentJson)) {
    Serial.printf("[FIREBASE] Cập nhật trạm OK: %.1f dB\n", currentDB);
  } else {
    Serial.println("[FIREBASE] Lỗi cập nhật: " + firebaseData.errorReason());
  }

  // --- Thêm vào lịch sử (chỉ gửi mỗi 10 giây = 10 lần chạy khi SEND_INTERVAL = 1000ms) ---
  historyIntervalCount++;
  if (historyIntervalCount >= 10) {
    FirebaseJson historyJson;
    historyJson.set("db", currentDB);
    historyJson.set("alert", isAlerting);
    historyJson.set("time", String(timeStr));
    historyJson.set("unix", (int)now);

    if (Firebase.pushJSON(firebaseData, basePath + "/history", historyJson)) {
      Serial.printf("[FIREBASE] Gửi history OK: %.1f dB | %s\n", currentDB, timeStr);
      // Nhấp nháy LED báo gửi thành công
      digitalWrite(PIN_LED_STATUS, HIGH);
      delay(50);
      digitalWrite(PIN_LED_STATUS, LOW);
    } else {
      Serial.println("[FIREBASE] Gửi history thất bại: " + firebaseData.errorReason());
    }
    historyIntervalCount = 0;

    // --- Tự cắt lịch sử nếu quá nhiều (mỗi 50 lần gửi history kiểm tra 1 lần) ---
    sendCount++;
    if (sendCount >= 50) {
      trimHistory(basePath + "/history");
      sendCount = 0;
    }
  }
}

// ============================================================
// PHẦN 11: CẮT LỊCH SỬ FIREBASE (TRIM HISTORY)
// ============================================================
/*
 * Giữ tối đa MAX_HISTORY_RECORDS bản ghi trong Firebase
 * Xóa các bản ghi cũ nhất nếu vượt quá giới hạn
 * Chạy định kỳ mỗi 50 lần gửi (~250 giây) để giảm tải
 */
void trimHistory(String historyPath) {
  Serial.println("[TRIM] Kiểm tra kích thước lịch sử...");

  // Đếm số bản ghi hiện có bằng cách query orderByKey limitToFirst
  FirebaseData countData;
  if (Firebase.getJSON(countData, historyPath)) {
    FirebaseJson &json = countData.jsonObject();
    size_t numKeys = json.iteratorBegin();

    if (numKeys > MAX_HISTORY_RECORDS) {
      int toDelete = numKeys - MAX_HISTORY_RECORDS;
      Serial.printf("[TRIM] Cần xóa %d bản ghi cũ (hiện có %d)\n", toDelete, numKeys);

      // Lấy các key cũ nhất để xóa
      String key, value;
      int type;
      int deleted = 0;
      json.iteratorBegin();
      for (size_t i = 0; i < numKeys && deleted < toDelete; i++) {
        json.iteratorGet(i, type, key, value);
        Firebase.deleteNode(firebaseData, historyPath + "/" + key);
        deleted++;
      }
      Serial.printf("[TRIM] Đã xóa %d bản ghi cũ.\n", deleted);
    } else {
      Serial.printf("[TRIM] OK - %d bản ghi (tối đa %d)\n", numKeys, MAX_HISTORY_RECORDS);
    }
    json.iteratorEnd();
  }
}

// ============================================================
// PHẦN 12: CÁC HÀM KHỞI TẠO
// ============================================================

// --- Khởi động màn hình OLED ---
void initOLED() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    Serial.println("[OLED] Không tìm thấy OLED! Kiểm tra kết nối I2C.");
  } else {
    Serial.println("[OLED] Khởi động thành công.");
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(15, 20);
    display.println("NOISE MONITOR");
    display.setCursor(20, 35);
    display.println("Khoi dong...");
    display.display();
    delay(1500);
  }
}

// --- Kết nối WiFi ---
void connectWiFi() {
  Serial.printf("[WiFi] Đang kết nối đến: %s\n", WIFI_SSID);
  display.clearDisplay();
  display.setCursor(0, 20);
  display.print("Ket noi WiFi...");
  display.display();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 30) {
    delay(500);
    Serial.print(".");
    digitalWrite(PIN_LED_STATUS, !digitalRead(PIN_LED_STATUS)); // Nhấp nháy LED
    attempt++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WiFi] Kết nối thành công! IP: %s\n",
                  WiFi.localIP().toString().c_str());
    digitalWrite(PIN_LED_STATUS, HIGH);

    display.clearDisplay();
    display.setCursor(0, 10);
    display.println("WiFi: Thanh cong!");
    display.setCursor(0, 25);
    display.print("IP: ");
    display.println(WiFi.localIP().toString());
    display.display();
    delay(2000);
  } else {
    Serial.println("\n[WiFi] Kết nối thất bại! Kiểm tra SSID/Password.");
  }
}

// --- Kiểm tra và kết nối lại WiFi ---
void checkWiFiReconnect() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Mất kết nối! Đang thử kết nối lại...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempt = 0;
    while (WiFi.status() != WL_CONNECTED && attempt < 10) {
      delay(500);
      attempt++;
    }

    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("[WiFi] Kết nối lại thành công!");
    } else {
      Serial.println("[WiFi] Kết nối lại thất bại, sẽ thử lại sau.");
    }
  }
}

// --- Đồng bộ thời gian NTP ---
void syncNTP() {
  // Múi giờ Việt Nam: GMT+7
  configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov");
  Serial.print("[NTP] Đồng bộ thời gian");
  int attempt = 0;
  time_t now = time(nullptr);
  while (now < 1000000000 && attempt < 20) {
    delay(500);
    Serial.print(".");
    now = time(nullptr);
    attempt++;
  }
  Serial.println(now > 1000000000 ? " OK!" : " Thất bại!");
}

// --- Khởi động Firebase ---
void initFirebase() {
  firebaseConfig.host = FIREBASE_HOST;
  firebaseConfig.signer.tokens.legacy_token = FIREBASE_AUTH;

  // Callback thông báo trạng thái token
  firebaseConfig.token_status_callback = tokenStatusCallback;

  Firebase.begin(&firebaseConfig, &firebaseAuth);
  Firebase.reconnectWiFi(true);

  Serial.println("[FIREBASE] Khởi động Firebase xong.");
}
