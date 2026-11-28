# HUIT · KHOA CNTT · NHÓM N11 · ĐỀ TÀI 34
## HỆ THỐNG GIÁM SÁT VÀ LÀM MÁT MÁY CNC (IIoT CNC THERMAL MONITOR)

- **Giảng viên hướng dẫn:** ThS. Võ Hoàng Hải
- **Sinh viên thực hiện:**
  1. **Trần Diệp Minh Trung** — MSSV: 2001231006
  2. **Nguyễn Kiều Như** — MSSV: 2001230627
  3. **Hồ Thị Mỹ Duyên** — MSSV: 2001230131

---

## 1. Giới thiệu và Phạm vi đề tài

Đề tài xây dựng mô hình **Industrial IoT (IIoT)** 4 tầng mô phỏng quy trình giám sát nhiệt độ đầu máy phay CNC và điều khiển quạt làm mát tự động theo nhiệt độ thời gian thực:
1. **Tầng Thiết bị (Perception / Device):** ESP32 DevKit V1 đọc cảm biến nhiệt độ Dallas OneWire **DS18B20**; phát xung **PWM** (chân D25) điều tốc quạt; đèn **LED Đỏ cảnh báo** (chân D26); nút bấm kích hoạt lỗi cảm biến **FAULT** (chân D27).
2. **Tầng Mạng & Truyền thông (Network / Transport):** Giao thức **MQTT** (HiveMQ Broker: `broker.hivemq.com:1883`) với cơ chế **LWT (Last Will and Testament)** và tự động phục hồi kết nối.
3. **Tầng Trung gian (Middleware / Processing):** **Node-RED** xác thực tính hợp lệ dữ liệu (Validation), tự động kích hoạt chế độ làm mát khẩn cấp khi máy quá nhiệt, ghi nhận nhật ký kiểm toán (Audit log) và phát hiện thiết bị mất kết nối quá 8 giây (Watchdog timeout).
4. **Tầng Ứng dụng (Application):** Web Dashboard tương tác thời gian thực, hiển thị đồng hồ đo, tốc độ quạt quay trực quan, biểu đồ lịch sử nhiệt độ 60 mẫu và điều khiển từ xa bằng nút bấm hoặc **giọng nói tiếng Việt** (Web Speech API).

> **Lưu ý phạm vi:** Dự án là mô hình mô phỏng học thuật (Simulation). Xung PWM điều khiển LED xanh và kênh D0 của Logic Analyzer để đo đạc dạng sóng và chu kỳ nhiệm vụ (Duty Cycle).

---

## 2. Bảng quy tắc điều khiển (Control Matrix & Hysteresis)

| Nhiệt độ $T$ (°C) | Công suất PWM | Đèn cảnh báo (D26) | Ghi chú vận hành |
|---|---|---|---|
| $T < 35$ | **0%** | TẮT | Nhiệt độ bình thường, tắt quạt tiết kiệm điện |
| $35 \le T < 45$ | **30%** | TẮT | Làm mát cấp 1 |
| $45 \le T < 55$ | **60%** | TẮT | Làm mát cấp 2 |
| $55 \le T < 65$ | **85%** | TẮT | Làm mát tích cực |
| $T \ge 65$ | **100%** | TẮT | Quạt làm mát tối đa công suất |
| **$T \ge 70$ (Quá nhiệt)** | **100%** | **SÁNG ĐỎ** | **Hysteresis:** Giữ trạng thái quá nhiệt cho đến khi $T \le 65^\circ\text{C}$ mới tắt cảnh báo |
| **Lỗi cảm biến (FAULT)** | **100%** | **SÁNG ĐỎ** | **Fail-safe:** Bảo vệ an toàn máy CNC, `temp = null` |
| **Lệnh BOOST** | **100%** | Theo nhiệt độ | Cưỡng bức quạt chạy 100% trong 30 giây |

---

## 3. Bản đồ MQTT Topics

Tiền tố gốc (Root Topic): `huit/iot/n11/cnc34-7a82d9`

| Topic đầy đủ | Hướng truyền | QoS | Retain | Payload mẫu / Mô tả |
|---|---|---|---|---|
| `.../telemetry` | ESP32 → Node-RED | 0 | false | `{"temp":52.50,"pwm":60,"hot":false,"fault":false,"boost":false,"uptime":24}` |
| `.../command` | Node-RED → ESP32 | 1 | false | `BOOST` (chạy 100% 30s) hoặc `AUTO` (trở về tự động) |
| `.../status` | ESP32 → Broker | 1 | true | `online` (khi kết nối) hoặc `offline` (LWT khi mất mạng) |

---

## 4. Hướng dẫn chạy thử nghiệm

### Cách 1: Chạy mô phỏng Offline nhanh (Không cần cài đặt thêm)
Mở trực tiếp file `offline/index.html` trong bất kỳ trình duyệt web nào (Chrome, Edge, Firefox).
- Kéo thanh trượt nhiệt độ từ $-40^\circ\text{C}$ đến $125^\circ\text{C}$ hoặc bấm các nút kịch bản nhanh (30°C, 38°C, 48°C, 58°C, 66°C, 72°C, 68°C, 64°C).
- Nhấn chọn checkbox **"Lỗi cảm biến"** để kiểm tra cơ chế Fail-safe (PWM nhảy lên 100%).
- Thử nghiệm nút **Boost 30s** và quan sát bộ đếm thời gian thực và dạng sóng xung PWM trên Canvas.

### Cách 2: Chạy mô phỏng trực tuyến trên Wokwi
1. Mở trang tạo dự án ESP32 trên Wokwi: https://wokwi.com/projects/new/esp32
2. Sao chép nội dung:
   - `wokwi/sketch.ino` dán vào tab code chính.
   - `wokwi/diagram.json` dán vào tab `diagram.json`.
   - Tạo thêm file `control.h` và dán mã từ `wokwi/control.h`.
   - Mở tab `libraries.txt` và thêm 3 thư viện: `OneWire`, `DallasTemperature`, `PubSubClient`.
3. Bấm nút **Start Simulation**:
   - Nhấp vào cảm biến nhiệt độ DS18B20 trên sơ đồ để kéo đổi nhiệt độ và quan sát Serial Monitor.
   - Nhấn giữ nút **FAULT** qua 1 chu kỳ lấy mẫu (2 giây) để giả lập lỗi đứt dây cảm biến.
   - Quan sát LED xanh (PWM quạt) thay đổi độ sáng và LED đỏ (cảnh báo).

### Cách 3: Chạy Node-RED & Dashboard tương tác
1. Khởi động Node-RED trên máy tính:
   ```bash
   node-red
   ```
2. Mở trình duyệt tại địa chỉ: `http://localhost:1880`
3. Chọn Menu góc phải $\to$ **Import** $\to$ Chọn file `node-red/flows.json` $\to$ Bấm **Deploy**.
4. Truy cập giao diện giám sát máy CNC tại:
   ```
   http://localhost:1880/cnc
   ```
5. Trên Dashboard, có thể bấm các nút:
   - **Boost 30 giây:** Ép quạt chạy tối đa ngay lập tức.
   - **Chế độ tự động:** Trả quyền điều khiển lại cho thuật toán cảm biến.
   - **Giọng nói (Voice):** Bấm nút và nói câu *"Tăng quạt"* hoặc *"Tự động"*.

---

## 5. Chạy kiểm thử tự động (Unit Tests)

Trong thư mục `tests/` đã xây dựng sẵn các kịch bản kiểm thử tự động:

1. **Kiểm thử thuật toán điều khiển (15/15 ca kiểm thử):**
   ```bash
   # Chạy bằng Node.js:
   node tests/control_test.js

   # Hoặc chạy bằng Python:
   python tests/control_test.py

   # Hoặc biên dịch C++ (nếu có g++):
   g++ -std=c++11 tests/control_test.cpp -o control_test && ./control_test
   ```
2. **Kiểm thử Middleware Node-RED (8 assertions):**
   ```bash
   node tests/middleware_test.js
   ```

---

## 6. Cấu trúc thư mục mã nguồn

```
IoT_N11_Code/
├── wokwi/                     # Mã nguồn tầng thiết bị & vi điều khiển
│   ├── sketch.ino            # Mã nguồn chính ESP32 DevKit V1
│   ├── control.h             # Thuật toán cốt lõi decide() và Hysteresis
│   ├── diagram.json          # Sơ đồ kết nối phần cứng Wokwi
│   └── libraries.txt         # Khai báo các thư viện phụ thuộc
├── node-red/                  # Mã nguồn tầng Middleware & Dashboard
│   ├── flows.json            # Toàn bộ cấu hình luồng xử lý Node-RED
│   └── dashboard.html        # Giao diện Web Dashboard thời gian thực
├── offline/                   # Mô phỏng kiểm thử Offline
│   └── index.html            # Ứng dụng mô phỏng độc lập trên trình duyệt
├── tests/                     # Bộ kiểm thử tự động (Test Suites)
│   ├── control_test.js       # Kiểm thử thuật toán điều tốc (JavaScript)
│   ├── control_test.py       # Kiểm thử thuật toán điều tốc (Python)
│   ├── control_test.cpp      # Kiểm thử thuật toán điều tốc (C++)
│   ├── middleware_test.js    # Kiểm thử logic tầng trung gian Node-RED
│   ├── results.txt           # Nhật ký kết quả kiểm thử thuật toán
│   └── middleware_results.txt# Nhật ký kết quả kiểm thử middleware
├── docs/                      # Tài liệu, sơ đồ kiến trúc & kế hoạch
│   ├── architecture.png      # Sơ đồ kiến trúc hệ thống 4 tầng
│   ├── wiring.png            # Sơ đồ nối chân vi điều khiển ESP32
│   ├── algorithm.png         # Lưu đồ thuật toán điều tốc và trễ quá nhiệt
│   ├── pwm.png               # Dạng sóng xung điều khiển quạt PWM
│   ├── wave.png              # Minh họa đo chu kỳ nhiệm vụ
│   ├── ke_hoach_10_tuan.csv  # Bảng phân công tiến độ 10 tuần (60h/SV)
│   └── demo_checklist.md     # Kịch bản quay video demo và nghiệm thu E2E
└── README.md                  # Hướng dẫn tổng quan đề tài
```
