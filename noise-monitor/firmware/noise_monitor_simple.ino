/*
 * ============================================================
 *  HỆ THỐNG CẢNH BÁO TIẾNG ỒN ĐƠN GIẢN (STANDALONE)
 *  Chỉ sử dụng: ESP32 DevKit V1 | Cảm biến MAX4466 | Còi Buzzer
 *  (Không cần màn hình OLED - Không cần kết nối WiFi/Firebase)
 * ============================================================
 */

// --- Cấu hình chân GPIO ---
#define PIN_MICROPHONE  34    // Chân Analog đọc cảm biến MAX4466 (OUT/AO)
#define PIN_BUZZER      26    // Chân điều khiển còi Buzzer (+)
#define PIN_LED_STATUS  2     // LED tích hợp trên board (nháy báo trạng thái)

// --- Cấu hình đo tiếng ồn ---
#define SAMPLE_WINDOW   50    // Cửa sổ lấy mẫu âm thanh: 50ms
#define DB_THRESHOLD    80.0  // Ngưỡng cảnh báo tiếng ồn (dB)
#define DB_CRITICAL     95.0  // Ngưỡng nguy hiểm (dB) - còi kêu nhanh hơn

// --- Hệ số hiệu chuẩn ---
#define CALIBRATION_OFFSET  83.0  // Offset hiệu chuẩn (dB)
#define ADC_REF_VOLTAGE     3.3   // Điện áp tham chiếu ESP32 (3.3V)
#define ADC_RESOLUTION      4095  // Độ phân giải ADC 12-bit

// --- Bộ lọc trung bình trượt (Moving Average) ---
#define MA_FILTER_SIZE   5
float maBuffer[MA_FILTER_SIZE];
int maIndex = 0;
bool maFilled = false;

// Biến lưu trạng thái
float currentDB = 0.0;
float rawDB = 0.0;
bool isAlerting = false;
unsigned long lastBuzzTime = 0;
bool buzzState = false;

// Khai báo các hàm chức năng
float measureDecibelsRaw();
float applyMovingAverage(float newSample);
void handleBuzzer(unsigned long currentTime);

void setup() {
  // Khởi động cổng Serial để xem kết quả
  Serial.begin(115200);
  Serial.println("\n========================================");
  Serial.println("  HỆ THỐNG CẢNH BÁO TIẾNG ỒN ĐƠN GIẢN");
  Serial.println("  (MAX4466 + Buzzer + ESP32)");
  Serial.println("========================================");

  // Cấu hình chân I/O
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_STATUS, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED_STATUS, LOW);

  // Cấu hình ADC cho ESP32 để đọc chính xác điện áp cảm biến
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  // Khởi tạo bộ lọc trung bình trượt
  for (int i = 0; i < MA_FILTER_SIZE; i++) {
    maBuffer[i] = 0;
  }
  
  Serial.println("[READY] Hệ thống đã sẵn sàng đo đạc!");
}

void loop() {
  unsigned long currentTime = millis();

  // 1. Đo mức tiếng ồn thô từ cảm biến
  rawDB = measureDecibelsRaw();
  
  // 2. Đi qua bộ lọc làm mượt dữ liệu
  currentDB = applyMovingAverage(rawDB);

  // 3. Kiểm tra xem có vượt ngưỡng quy định không
  isAlerting = (currentDB >= DB_THRESHOLD);

  // 4. Kích hoạt còi báo động theo nhịp điệu tương ứng
  handleBuzzer(currentTime);

  // 5. In kết quả ra Serial Monitor để theo dõi
  Serial.printf("[TIẾNG ỒN] Thô: %.1f dB | Đã lọc: %.1f dB | Trạng thái: %s\n",
                rawDB, currentDB, isAlerting ? "⚠️ CẢNH BÁO!" : "Bình thường");

  // Nháy nhẹ LED trên board để báo hiệu mạch đang xử lý bình thường
  digitalWrite(PIN_LED_STATUS, !digitalRead(PIN_LED_STATUS));

  delay(100); // Nghỉ 100ms
}

// Hàm thu thập dữ liệu và tính toán Decibel thô
float measureDecibelsRaw() {
  unsigned long startMillis = millis();
  int signalMax = 0;
  int signalMin = ADC_RESOLUTION;
  int sample;

  // Lấy mẫu liên tục trong 50ms
  while (millis() - startMillis < SAMPLE_WINDOW) {
    sample = analogRead(PIN_MICROPHONE);
    if (sample > signalMax) signalMax = sample;
    if (sample < signalMin) signalMin = sample;
  }

  // Biên độ đỉnh - đỉnh
  int peakToPeak = signalMax - signalMin;

  // In thông số ADC thô ra Serial để debug phần cứng
  if (millis() % 2000 < 150) {
    Serial.printf("[DEBUG ADC] Cực tiểu: %d | Cực đại: %d | Biên độ PP: %d\n", signalMin, signalMax, peakToPeak);
  }

  // Chống nhiễu nền
  if (peakToPeak < 10) peakToPeak = 10;

  // Đổi sang điện áp
  float voltage = (peakToPeak * ADC_REF_VOLTAGE) / ADC_RESOLUTION;
  if (voltage < 0.001) voltage = 0.001;

  // Tính dB bằng công thức logarit
  float db = 20.0 * log10(voltage) + CALIBRATION_OFFSET;
  
  // Giới hạn dải đo hiển thị
  return constrain(db, 30.0, 120.0);
}

// Bộ lọc làm mượt số liệu tiếng ồn
float applyMovingAverage(float newSample) {
  maBuffer[maIndex] = newSample;
  maIndex = (maIndex + 1) % MA_FILTER_SIZE;
  if (maIndex == 0) maFilled = true;

  int count = maFilled ? MA_FILTER_SIZE : maIndex;
  if (count == 0) return newSample;

  float sum = 0;
  for (int i = 0; i < count; i++) {
    sum += maBuffer[i];
  }
  return sum / count;
}

// Hàm điều khiển nhịp còi cảnh báo
void handleBuzzer(unsigned long currentTime) {
  if (!isAlerting) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzState = false;
    return;
  }

  // Tốc độ kêu tít tít thay đổi dựa trên độ ồn khẩn cấp
  unsigned long interval = 300; // Cảnh báo thường: 300ms
  if (currentDB >= DB_CRITICAL) {
    interval = 100; // Cảnh báo nguy hiểm: 100ms
  }

  if (currentTime - lastBuzzTime >= interval) {
    buzzState = !buzzState;
    digitalWrite(PIN_BUZZER, buzzState ? HIGH : LOW);
    lastBuzzTime = currentTime;
  }
}
