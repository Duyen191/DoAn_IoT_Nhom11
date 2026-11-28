#pragma once
#include <stdint.h>

/**
 * @brief Cấu trúc lưu trữ trạng thái điều khiển hệ thống làm mát máy CNC
 * @param pwm: Chu kỳ xung PWM điều khiển quạt (0, 30, 60, 85, 100%)
 * @param hot: Cảnh báo quá nhiệt (true nếu T >= 70°C hoặc đang quá nhiệt và T > 65°C - Hysteresis)
 * @param fault: Trạng thái lỗi cảm biến (true nếu cảm biến hỏng/mất kết nối hoặc tín hiệu FAULT kích hoạt)
 */
struct Control {
    int pwm;
    bool hot;
    bool fault;
};

/**
 * @brief Hàm quyết định logic điều tốc quạt và cảnh báo hệ thống (Thuật toán cốt lõi)
 * 
 * Bảng quy tắc điều khiển:
 *  - Lỗi cảm biến (!valid): PWM = 100%, fault = true (Fail-safe bảo vệ máy CNC)
 *  - Quá nhiệt (hot): PWM = 100%, hot = true (Cảnh báo đèn đỏ)
 *  - Chế độ Boost: PWM = 100% (cưỡng bức làm mát 30 giây)
 *  - Chế độ Tự động (Auto):
 *      + T < 35°C:        PWM = 0%   (Tắt quạt tiết kiệm điện)
 *      + 35°C <= T < 45°C: PWM = 30%  (Làm mát nhẹ)
 *      + 45°C <= T < 55°C: PWM = 60%  (Làm mát vừa)
 *      + 55°C <= T < 65°C: PWM = 85%  (Làm mát tích cực)
 *      + T >= 65°C:        PWM = 100% (Công suất tối đa)
 * 
 * Hysteresis quá nhiệt:
 *  - Bật cảnh báo hot khi T >= 70°C.
 *  - Chỉ tắt cảnh báo hot khi T <= 65°C (chống chập chờn relay/quạt khi nhiệt độ dao động quanh ngưỡng).
 * 
 * @param t Nhiệt độ đo được từ cảm biến DS18B20 (°C)
 * @param valid Tính hợp lệ của dữ liệu (true = cảm biến tốt, false = lỗi/đứt dây/chân FAULT nhấn)
 * @param wasHot Trạng thái quá nhiệt ở chu kỳ trước (phục vụ hysteresis)
 * @param boost Trạng thái kích hoạt làm mát cưỡng bức (true/false)
 * @return Control Cấu trúc trạng thái gồm {pwm, hot, fault}
 */
inline Control decide(float t, bool valid, bool wasHot, bool boost) {
    // 1. Xác định trạng thái quá nhiệt theo cơ chế trễ (Hysteresis 70°C / 65°C)
    bool hot = valid && (t >= 70.0f || (wasHot && t > 65.0f));

    // 2. Xác định công suất PWM theo độ ưu tiên:
    // Ưu tiên 1: Cảm biến lỗi -> Chạy 100% bảo vệ động cơ CNC
    // Ưu tiên 2: Máy quá nhiệt -> Chạy 100% khẩn cấp
    // Ưu tiên 3: Người dùng ra lệnh Boost -> Chạy 100% trong 30s
    // Ưu tiên 4: Điều tốc tự động theo dải nhiệt độ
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
