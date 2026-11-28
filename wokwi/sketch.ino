/**
 * ============================================================================
 * TRƯỜNG ĐẠI HỌC CÔNG THƯƠNG TP. HỒ CHÍ MINH (HUIT)
 * KHOA CÔNG NGHỆ THÔNG TIN - BỘ MÔN MẠNG & HỆ THỐNG
 * ĐỒ ÁN MÔN HỌC: INTERNET OF THINGS (IoT)
 * 
 * ĐỀ TÀI 34: GIÁM SÁT VÀ LÀM MÁT MÁY CNC (IIoT CNC THERMAL MONITOR)
 * NHÓM THỰC HIỆN: N11
 * Sinh viên:
 *  1. Trần Diệp Minh Trung - 2001231006
 *  2. Nguyễn Kiều Như     - 2001230627
 *  3. Hồ Thị Mỹ Duyên     - 2001230131
 * GVHD: ThS. Võ Hoàng Hải
 * ============================================================================
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ============================================================================
// THUẬT TOÁN ĐIỀU TỐC & HYSTERESIS (TÍCH HỢP TRỰC TIẾP)
// ============================================================================
struct Control {
    int pwm;
    bool hot;
    bool fault;
};

inline Control decide(float t, bool valid, bool wasHot, bool boost) {
    bool hot = valid && (t >= 70.0f || (wasHot && t > 65.0f));
    int pwm;
    if (!valid || hot || boost) {
        pwm = 100;
    } else if (t < 35.0f) {
        pwm = 0;
    } else if (t < 45.0f) {
        pwm = 30;
    } else if (t < 55.0f) {
        pwm = 60;
    } else if (t < 65.0f) {
        pwm = 85;
    } else {
        pwm = 100;
    }
    return { pwm, hot, !valid };
}

// ============================================================================
// CẤU HÌNH KẾT NỐI & CHÂN PHẦN CỨNG (PIN DEFINITIONS)
// ============================================================================
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASS     = "";
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;

// Định danh MQTT Topic chuẩn của nhóm N11 (Đề tài 34)
const char* MQTT_ROOT     = "huit/iot/n11/cnc34-7a82d9";

// Cấu hình chân GPIO trên ESP32 DevKit V1
const int PIN_DATA_DS18B20 = 4;   // Chân DQ cảm biến Dallas DS18B20 (OneWire)
const int PIN_PWM_FAN      = 25;  // Đầu ra xung PWM điều tốc quạt (LED Xanh)
const int PIN_LED_ALERT    = 26;  // Đèn LED Đỏ cảnh báo (Quá nhiệt hoặc Lỗi)
const int PIN_BTN_FAULT    = 27;  // Nút nhấn tạo lỗi cảm biến (INPUT_PULLUP)

// ============================================================================
// KHỞI TẠO ĐỐI TƯỢNG VÀ BIẾN TOÀN CỤC
// ============================================================================
WiFiClient espClient;
PubSubClient mqttClient(espClient);
OneWire oneWire(PIN_DATA_DS18B20);
DallasTemperature sensors(&oneWire);

Control systemState = { 100, false, true };
float currentTemp = 0.0f;
bool isSensorValid = false;
bool isBoostActive = false;
unsigned long boostStartTime = 0;

// Cờ kích hoạt gửi telemetry ngay sau khi loop() kết thúc lệnh
bool needImmediatePublish = false;

unsigned long lastSensorRequestTime = 0;
bool isSensorConversionPending = false;
unsigned long lastTelemetryPublishTime = 0;
unsigned long lastWifiCheckTime = 0;
unsigned long lastMqttRetryTime = 0;

String getTopic(const char* suffix) {
    return String(MQTT_ROOT) + suffix;
}

// ============================================================================
// HÀM XUẤT TELEMETRY (GỬI DỮ LIỆU ĐẾN BROKER & SERIAL)
// ============================================================================
void publishTelemetry(unsigned long now) {
    lastTelemetryPublishTime = now;
    
    char tempStr[24];
    if (isSensorValid) {
        snprintf(tempStr, sizeof(tempStr), "%.2f", currentTemp);
    } else {
        snprintf(tempStr, sizeof(tempStr), "null");
    }

    char payload[256];
    snprintf(payload, sizeof(payload),
             "{\"temp\":%s,\"pwm\":%d,\"hot\":%s,\"fault\":%s,\"boost\":%s,\"uptime\":%lu}",
             tempStr,
             systemState.pwm,
             systemState.hot ? "true" : "false",
             systemState.fault ? "true" : "false",
             isBoostActive ? "true" : "false",
             now / 1000);

    Serial.printf("[TELEMETRY] %s\n", payload);

    if (mqttClient.connected()) {
        mqttClient.publish(getTopic("/telemetry").c_str(), payload, false);
    }
}

// ============================================================================
// CẬP NHẬT CƠ CẤU CHẤP HÀNH (PWM VÀ ĐÈN BÁO ĐỎ)
// ============================================================================
void updateActuators() {
    int dutyCycle = (systemState.pwm * 255 + 50) / 100;
    analogWrite(PIN_PWM_FAN, dutyCycle);

    bool alertActive = systemState.hot || systemState.fault;
    digitalWrite(PIN_LED_ALERT, alertActive ? HIGH : LOW);
}

// ============================================================================
// HÀM CALLBACK NHẬN LỆNH TỪ NODE-RED (DOWNLINK)
// ============================================================================
void onMqttMessage(char* topic, byte* payload, unsigned int length) {
    String topicStr = String(topic);
    if (topicStr != getTopic("/command")) {
        return;
    }

    String command = "";
    for (unsigned int i = 0; i < length && i < 64; i++) {
        command += (char)payload[i];
    }
    command.trim();

    if (command.indexOf("BOOST") >= 0) {
        isBoostActive = true;
        boostStartTime = millis();
        Serial.println("[COMMAND] >> NHẬN LỆNH: BOOST");
    } else if (command.indexOf("AUTO") >= 0) {
        isBoostActive = false;
        Serial.println("[COMMAND] >> NHẬN LỆNH: AUTO");
    } else {
        return;
    }

    systemState = decide(currentTemp, isSensorValid, systemState.hot, isBoostActive);
    updateActuators();
    
    // Đặt cờ để loop() gửi telemetry ngay lập tức (KHÔNG gửi trực tiếp trong callback để tránh tràn buffer)
    needImmediatePublish = true;
}

// ============================================================================
// QUẢN LÝ KẾT NỐI WI-FI & MQTT VỚI LWT
// ============================================================================
void maintainConnections(unsigned long now) {
    if (WiFi.status() != WL_CONNECTED) {
        if (now - lastWifiCheckTime >= 10000) {
            lastWifiCheckTime = now;
            WiFi.reconnect();
        }
        return;
    }

    if (!mqttClient.connected()) {
        if (now - lastMqttRetryTime >= 5000) {
            lastMqttRetryTime = now;
            String clientId = "n11-cnc34-" + String((uint32_t)ESP.getEfuseMac(), HEX);

            String statusTopic = getTopic("/status");
            String commandTopic = getTopic("/command");

            if (mqttClient.connect(clientId.c_str(), statusTopic.c_str(), 1, true, "offline")) {
                Serial.println("[MQTT] Kết nối thành công!");
                mqttClient.publish(statusTopic.c_str(), "online", true);
                mqttClient.subscribe(commandTopic.c_str(), 1);
            }
        }
    }
}

// ============================================================================
// HÀM KHỞI TẠO (SETUP)
// ============================================================================
void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\n========================================================");
    Serial.println("  HUIT - DO AN IOT NHOM N11 (DE TAI 34)");
    Serial.println("========================================================");

    pinMode(PIN_LED_ALERT, OUTPUT);
    digitalWrite(PIN_LED_ALERT, LOW);

    pinMode(PIN_BTN_FAULT, INPUT_PULLUP);
    pinMode(PIN_PWM_FAN, OUTPUT);
    analogWrite(PIN_PWM_FAN, 0);

    sensors.begin();
    sensors.setResolution(12);
    sensors.setWaitForConversion(false);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS, 6);

    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setCallback(onMqttMessage);
    mqttClient.setBufferSize(512);
    mqttClient.setSocketTimeout(1);

    sensors.requestTemperatures();
    lastSensorRequestTime = millis();
    isSensorConversionPending = true;
}

// ============================================================================
// VÒNG LẶP CHÍNH (LOOP)
// ============================================================================
void loop() {
    unsigned long now = millis();

    // 1. Quản lý thời gian Boost (Tự động tắt sau 30 giây)
    if (isBoostActive && (now - boostStartTime >= 30000)) {
        isBoostActive = false;
        systemState = decide(currentTemp, isSensorValid, systemState.hot, isBoostActive);
        updateActuators();
        needImmediatePublish = true;
    }

    // 2. Đọc cảm biến DS18B20 không chặn (Non-blocking conversion)
    if (isSensorConversionPending && (now - lastSensorRequestTime >= 800)) {
        float rawTemp = sensors.getTempCByIndex(0);
        
        bool isFaultBtnPressed = (digitalRead(PIN_BTN_FAULT) == LOW);
        bool isTempValid = (rawTemp >= -40.0f && rawTemp <= 125.0f && rawTemp != DEVICE_DISCONNECTED_C);

        isSensorValid = (!isFaultBtnPressed) && isTempValid;
        if (isSensorValid) {
            currentTemp = rawTemp;
        }

        isSensorConversionPending = false;
    }

    // Chu kỳ 2000ms gửi yêu cầu đo nhiệt độ mới cho DS18B20
    if (!isSensorConversionPending && (now - lastSensorRequestTime >= 2000)) {
        sensors.requestTemperatures();
        lastSensorRequestTime = now;
        isSensorConversionPending = true;
    }

    // 3. Thực thi thuật toán quyết định điều tốc và cảnh báo
    systemState = decide(currentTemp, isSensorValid, systemState.hot, isBoostActive);
    updateActuators();

    // 4. Duy trì kết nối mạng Wi-Fi và MQTT
    maintainConnections(now);
    if (mqttClient.connected()) {
        mqttClient.loop();
    }

    // 5. Gửi telemetry (khi có cờ lệnh mới HOẶC định kỳ 2000ms)
    if (needImmediatePublish || (now - lastTelemetryPublishTime >= 2000)) {
        needImmediatePublish = false;
        publishTelemetry(now);
    }

    delay(10);
}
