/**
 * HUIT - N11 - Đề tài 34: Giám sát và làm mát máy CNC
 * Unit Test Thuật toán điều khiển PWM và Hysteresis (15 ca kiểm thử chuẩn)
 */
const assert = require('node:assert/strict');

function decide(t, valid, wasHot, boost) {
    const hot = valid && (t >= 70 || (wasHot && t > 65));
    let pwm;
    if (!valid || hot || boost) {
        pwm = 100;
    } else if (t < 35) {
        pwm = 0;
    } else if (t < 45) {
        pwm = 30;
    } else if (t < 55) {
        pwm = 60;
    } else if (t < 65) {
        pwm = 85;
    } else {
        pwm = 100;
    }
    return { pwm, hot, fault: !valid };
}

// 15 ca kiểm thử chuẩn tương ứng với ma trận bảng quy tắc và tests/control_test.cpp
const testCases = [
    { t: 30,   valid: true,  hot: false, boost: false, expectedPwm: 0,   expectedHot: false, expectedFault: false },
    { t: 35,   valid: true,  hot: false, boost: false, expectedPwm: 30,  expectedHot: false, expectedFault: false },
    { t: 45,   valid: true,  hot: false, boost: false, expectedPwm: 60,  expectedHot: false, expectedFault: false },
    { t: 55,   valid: true,  hot: false, boost: false, expectedPwm: 85,  expectedHot: false, expectedFault: false },
    { t: 65,   valid: true,  hot: false, boost: false, expectedPwm: 100, expectedHot: false, expectedFault: false },
    { t: 70,   valid: true,  hot: false, boost: false, expectedPwm: 100, expectedHot: true,  expectedFault: false },
    { t: 68,   valid: true,  hot: true,  boost: false, expectedPwm: 100, expectedHot: true,  expectedFault: false },
    { t: 65,   valid: true,  hot: true,  boost: false, expectedPwm: 100, expectedHot: false, expectedFault: false },
    { t: 30,   valid: true,  hot: false, boost: true,  expectedPwm: 100, expectedHot: false, expectedFault: false },
    { t: 30,   valid: false, hot: false, boost: false, expectedPwm: 100, expectedHot: false, expectedFault: true  },
    { t: 70,   valid: true,  hot: false, boost: true,  expectedPwm: 100, expectedHot: true,  expectedFault: false },
    { t: 34.9, valid: true,  hot: false, boost: false, expectedPwm: 0,   expectedHot: false, expectedFault: false },
    { t: 44.9, valid: true,  hot: false, boost: false, expectedPwm: 30,  expectedHot: false, expectedFault: false },
    { t: 54.9, valid: true,  hot: false, boost: false, expectedPwm: 60,  expectedHot: false, expectedFault: false },
    { t: 64.9, valid: true,  hot: false, boost: false, expectedPwm: 85,  expectedHot: false, expectedFault: false }
];

let passCount = 0;
console.log("=== BẮT ĐẦU KIỂM THỬ THUẬT TOÁN ĐIỀU KHIỂN (15 CA) ===");
testCases.forEach((tc, idx) => {
    const res = decide(tc.t, tc.valid, tc.hot, tc.boost);
    assert.equal(res.pwm, tc.expectedPwm, `Lỗi PWM tại ca T${idx + 1}`);
    assert.equal(res.hot, tc.expectedHot, `Lỗi cờ HOT tại ca T${idx + 1}`);
    assert.equal(res.fault, tc.expectedFault, `Lỗi cờ FAULT tại ca T${idx + 1}`);
    passCount++;
    console.log(`T${idx + 1} PASS: ${tc.t}°C (valid=${tc.valid}, wasHot=${tc.hot}, boost=${tc.boost}) -> PWM ${res.pwm}%, hot=${res.hot ? 1 : 0}, fault=${res.fault ? 1 : 0}`);
});

console.log(`\n=> KẾT QUẢ: ${passCount}/15 ca kiểm thử ĐẠT (PASS 100%).`);
