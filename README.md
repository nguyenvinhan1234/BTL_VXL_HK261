# BTL CO3009 – Hệ thống đèn giao thông (STM32F103RB)

Bài tập lớn môn Vi xử lý – Vi điều khiển (CO3009), HK261.
Hai cột đèn giao thông cho ngã tư, 3 chế độ (tự động, thủ công, cài đặt thời gian),
LCD 16x2 hiển thị thời gian đếm ngược và nhiệt độ/độ ẩm đọc từ cảm biến DHT20.

- Board: NUCLEO-F103RB (STM32F103RBT6), HSI 64 MHz
- IDE: STM32CubeIDE (project `btl`, file cấu hình `btl.ioc`)
- Thành viên: Nguyễn Vĩ Nhân – 2212375 – L01

## Sơ đồ đấu nối

| Tín hiệu | Chân Arduino | Chân MCU |
|---|---|---|
| Đèn giao thông 1 (A, B) | D3, D4 | PB3, PB5 |
| Đèn giao thông 2 (A, B) | D5, D6 | PB4, PB10 |
| Đèn giao thông 3 (A, B) | D7, D8 | PA8, PA9 |
| Đèn giao thông 4 (A, B) | D9, D10 | PC7, PB6 |
| Nút 1 | A0 | PA0 |
| Nút 2 | A1 | PA1 |
| Nút 3 (USER) | – | PC13 |
| LCD 16x2 (PCF8574, 0x21) + DHT20 (0x38) | SCL/SDA | PB8 / PB9 (I2C1) |

Mã màu của một module đèn (A, B): `(1,1)` đỏ, `(1,0)` xanh, `(0,1)` vàng, `(0,0)` tắt.

## Cấu trúc mã nguồn (`Core/`)

| File | Chức năng |
|---|---|
| `main.c` | Khởi tạo ngoại vi, thêm các task vào scheduler, vòng lặp `SCH_Dispatch_Tasks()` |
| `scheduler.c/.h` | Scheduler O(1): danh sách liên kết đôi sắp theo thời điểm chạy, `Delay` tương đối; `SCH_Add_Task` trả về TaskID, `SCH_Delete_Task(id)`, task one-shot (`Period = 0`) |
| `sw_timer.c/.h` | 10 software timer, `setTimer(index, ms)`, `timerRun()` chạy mỗi tick |
| `button.c/.h` | Chống dội 3 mẫu, nhấn thường và nhấn giữ (1 s) |
| `traffic_light.c/.h` | Điều khiển 4 module đèn |
| `lcd.c/.h` | LCD 16x2 qua PCF8574 |
| `dht20.c/.h` | Đọc DHT20 không chặn: task kích đo mỗi 2 s, task one-shot đọc sau 100 ms, kiểm tra CRC |
| `fsm_automatic.c` | FSM chế độ tự động + hiển thị nhiệt độ/độ ẩm |
| `fsm_manual.c` | FSM chế độ thủ công |
| `fsm_setting.c` | FSM chế độ cài đặt thời gian |
| `global.c/.h` | Trạng thái và biến dùng chung |

Các file `fsm_*.c` không gọi trực tiếp hàm HAL; mọi truy cập phần cứng đi qua `traffic_light`, `lcd`, `button`, `dht20`.

## Scheduler và tick

TIM2: 64 MHz / (6399 + 1) / (99 + 1) = 100 Hz → **tick 10 ms**, ngắt gọi `SCH_Update()`.

| Task | Delay (tick) | Chu kỳ | Ghi chú |
|---|---|---|---|
| `timerRun` | 0 | 10 ms | software timer |
| `getKeyInput` | 0 | 10 ms | đọc nút |
| `fsm_auto_run` | 1 | 100 ms | |
| `fsm_manual` | 2 | 100 ms | |
| `fsm_setting` | 3 | 100 ms | |
| `dht20_trigger_task` | 5 | 2 s | thêm task one-shot `dht20_read_task` sau 100 ms |

## Cách sử dụng

- **Tự động**: hai hướng luân phiên Đỏ–Xanh–Vàng, LCD hiện số giây còn lại (cột trái) và nhiệt độ/độ ẩm (cột phải).
  - Giữ **Nút 2** (1 s) → chế độ thủ công.
  - Nhấn **Nút 1** → chế độ cài đặt.
- **Thủ công**: **Nút 2** chuyển sang trạng thái đèn kế tiếp; **Nút 1** về chế độ tự động.
- **Cài đặt**: lần lượt RED → GREEN → YELLOW, đèn đang chỉnh nhấp nháy 0,5 s.
  - **Nút 2** tăng giá trị (0–99).
  - **Nút 3** lưu và sang bước kế tiếp.
  - **Nút 1** sang bước kế tiếp không lưu.
  - Ở YELLOW, nếu `RED = GREEN + YELLOW` → DONE, quay về tự động với giá trị mới; ngược lại → FIX, làm lại từ RED.

## Build và nạp

1. STM32CubeIDE → *File › Import › Existing Projects into Workspace* → chọn thư mục này.
2. *Project › Build Project* (cấu hình Debug).
3. Cắm NUCLEO-F103RB, *Run › Debug As › STM32 C/C++ Application* (hoặc dùng `btl Debug.launch`).

## Tình trạng kiểm thử

- Đã biên dịch và link toàn bộ firmware bằng arm-none-eabi GCC 14 (Cortex-M3): không lỗi, khoảng 23,8 KB flash.
- Đã chạy unit test logic scheduler trên máy tính: đúng thời điểm, xoá theo ID, task one-shot.
- **Chưa** chạy thử trên kit thật sau các thay đổi ở phiên bản `v1.0-final`.
