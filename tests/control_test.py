"""
HUIT - N11 - Đề tài 34: Giám sát và làm mát máy CNC
Unit Test Thuật toán điều khiển PWM và Hysteresis (15 ca kiểm thử chuẩn)
"""

def decide(t: float, valid: bool, was_hot: bool, boost: bool):
    hot = valid and (t >= 70.0 or (was_hot and t > 65.0))
    if not valid or hot or boost:
        pwm = 100
    elif t < 35.0:
        pwm = 0
    elif t < 45.0:
        pwm = 30
    elif t < 55.0:
        pwm = 60
    elif t < 65.0:
        pwm = 85
    else:
        pwm = 100
    return {"pwm": pwm, "hot": hot, "fault": not valid}

test_cases = [
    (30.0, True,  False, False, 0,   False, False),
    (35.0, True,  False, False, 30,  False, False),
    (45.0, True,  False, False, 60,  False, False),
    (55.0, True,  False, False, 85,  False, False),
    (65.0, True,  False, False, 100, False, False),
    (70.0, True,  False, False, 100, True,  False),
    (68.0, True,  True,  False, 100, True,  False),
    (65.0, True,  True,  False, 100, False, False),
    (30.0, True,  False, True,  100, False, False),
    (30.0, False, False, False, 100, False, True),
    (70.0, True,  False, True,  100, True,  False),
    (34.9, True,  False, False, 0,   False, False),
    (44.9, True,  False, False, 30,  False, False),
    (54.9, True,  False, False, 60,  False, False),
    (64.9, True,  False, False, 85,  False, False),
]

if __name__ == "__main__":
    print("=== BẮT ĐẦU KIỂM THỬ THUẬT TOÁN ĐIỀU KHIỂN (15 CA) ===")
    passed = 0
    for idx, (t, valid, hot, boost, exp_pwm, exp_hot, exp_fault) in enumerate(test_cases, 1):
        res = decide(t, valid, hot, boost)
        assert res["pwm"] == exp_pwm, f"Lỗi PWM tại T{idx}"
        assert res["hot"] == exp_hot, f"Lỗi cờ HOT tại T{idx}"
        assert res["fault"] == exp_fault, f"Lỗi cờ FAULT tại T{idx}"
        passed += 1
        print(f"T{idx} PASS: {t}°C -> PWM {res['pwm']}%, hot={int(res['hot'])}, fault={int(res['fault'])}")
    print(f"\n=> KẾT QUẢ: {passed}/15 ca kiểm thử ĐẠT (PASS 100%).")
