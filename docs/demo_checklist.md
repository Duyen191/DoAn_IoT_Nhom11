# Kịch bản video 4 phút và checklist E2E

Video chưa quay. Nhóm quay màn hình thực tế sau khi chạy toàn bộ project.

| ID | Thao tác | Kỳ vọng | Thực tế/ảnh/video |
|---|---|---|---|
| E01 | 30 → 40 → 50 → 60 → 72°C | PWM 0 → 30 → 60 → 85 → 100%; hot tại 72 | Chưa chạy |
| E02 | 72 → 68 → 65°C | Hot giữ đến khi 65°C | Chưa chạy |
| E03 | 30°C, Auto, rồi Boost | PWM 100%, boost true, CMD Serial | Chưa chạy |
| E04 | Chờ Boost 30 giây hoặc Auto | PWM trở về 0% ở 30°C | Chưa chạy |
| E05 | Giữ FAULT qua chu kỳ lấy mẫu | temp null, fault true, PWM 100%, cảnh báo | Chưa chạy |
| E06 | Dừng Wokwi, chờ >8 giây | Offline, nút điều khiển khóa | Chưa chạy |
| E07 | Chạy lại | Telemetry trở lại | Chưa chạy |
| E08 | Voice “tăng quạt” nếu hỗ trợ | Nhận BOOST, telemetry xác nhận | Chưa chạy |

0:00–0:30: đề tài, thành viên, sơ đồ bốn tầng. 0:30–1:30: tăng nhiệt và waveform. 1:30–2:30: Boost/Auto, MQTT log. 2:30–3:30: hot, lỗi, timeout. 3:30–4:00: kết quả và hạn chế. Lưu link Wokwi, ảnh mạch, ảnh Node-RED, ảnh dashboard, VCD/Serial log và video thật. Không ghi kết quả đo chưa thực hiện.

Đo duty cycle bằng Ton/T × 100% trên waveform. Đo thời gian phản hồi từ thời điểm bấm Boost đến telemetry xác nhận; ghi rõ phương pháp. Không dùng đồ thị lý thuyết như số đo.
