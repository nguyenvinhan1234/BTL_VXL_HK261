#include "fsm_setting.h"
#include "fsm_automatic.h"
#include "sw_timer.h" // Bắt buộc phải có thư viện này để dùng setTimer và timer_flag

int blink_status = 0;

void fsm_setting() {
	switch (status) {
	case SET_RED:
		// --- LOGIC NHẤP NHÁY 0.5s ---
		if (timer_flag[2] == 1) {
			blink_status = 1 - blink_status; // Đảo trạng thái 0 -> 1 hoặc 1 -> 0
			setTimer(2, 500); // Đặt lại timer 500ms (0.5s)
		}

		if (blink_status == 1) {
			// SÁNG: Bật đèn ĐỎ
			Light1(SET, SET);
			Light2(SET, SET);
			Light3(SET, SET);
			Light4(SET, SET);
		} else {
			// TỐI: Tắt hết đèn
			Light1(RESET, RESET);
			Light2(RESET, RESET);
			Light3(RESET, RESET);
			Light4(RESET, RESET);
		}
		// ----------------------------

		lcd_goto_XY(1, 0);
		lcd_send_string("SET RED TIME");
		lcd_goto_XY(2, 0);
		lcd_send_string(" RED TIME: ");
		lcd_display_value(2, 11, set_red);

		if (isButtonPressed(1) == 1) {
			set_red++;
			if (set_red > 99) {
				set_red = 0;
				lcd_clear_display();
			}
		}

		// Chuyển sang SET_GREEN
		if (isButtonPressed(2) == 1) {
			status = SET_GREEN;
			blink_status = 1; // Reset để đèn sáng ngay khi sang chế độ mới
			setTimer(2, 500); // Reset timer
			lcd_clear_display();
		}
		if (isButtonPressed(0) == 1) {
			set_red = red_value; // bỏ qua: giữ giá trị đang chạy
			status = SET_GREEN;
			blink_status = 1;
			setTimer(2, 500);
			lcd_clear_display();
		}
		break;

	case SET_GREEN:
		// --- LOGIC NHẤP NHÁY 0.5s ---
		if (timer_flag[2] == 1) {
			blink_status = 1 - blink_status;
			setTimer(2, 500);
		}

		if (blink_status == 1) {
			// SÁNG: Bật đèn XANH
			Light1(SET, RESET);
			Light2(SET, RESET);
			Light3(SET, RESET);
			Light4(SET, RESET);
		} else {
			// TỐI: Tắt hết đèn
			Light1(RESET, RESET);
			Light2(RESET, RESET);
			Light3(RESET, RESET);
			Light4(RESET, RESET);
		}
		// ----------------------------

		if (isButtonPressed(1) == 1) {
			set_green++;
			if (set_green > 99) {
				set_green = 0;
				lcd_clear_display();
			}
		}
		lcd_goto_XY(1, 0);
		lcd_send_string("SET GREEN TIME");
		lcd_goto_XY(2, 0);
		lcd_send_string(" GREEN TIME: ");
		lcd_display_value(2, 13, set_green);

		// Chuyển sang SET_YELLOW
		if (isButtonPressed(2) == 1) {
			status = SET_YELLOW;
			blink_status = 1;
			setTimer(2, 500);
			lcd_clear_display();
		}
		if (isButtonPressed(0) == 1) {
			set_green = green_value; // bỏ qua: giữ giá trị đang chạy
			status = SET_YELLOW;
			blink_status = 1;
			setTimer(2, 500);
			lcd_clear_display();
		}
		break;

	case SET_YELLOW:
		// --- LOGIC NHẤP NHÁY 0.5s ---
		if (timer_flag[2] == 1) {
			blink_status = 1 - blink_status;
			setTimer(2, 500);
		}

		if (blink_status == 1) {
			// SÁNG: Bật đèn VÀNG
			Light1(RESET, SET);
			Light2(RESET, SET);
			Light3(RESET, SET);
			Light4(RESET, SET);
		} else {
			// TỐI: Tắt hết đèn
			Light1(RESET, RESET);
			Light2(RESET, RESET);
			Light3(RESET, RESET);
			Light4(RESET, RESET);
		}
		// ----------------------------

		if (isButtonPressed(1) == 1) {
			set_yellow++;
			if (set_yellow > 99) {
				set_yellow = 0;
				lcd_clear_display();
			}
		}
		lcd_goto_XY(1, 0);
		lcd_send_string("SET YELLOW TIME");
		lcd_goto_XY(2, 0);
		lcd_send_string(" YELLOW TIME: ");
		lcd_display_value(2, 14, set_yellow);

		// Kiểm tra logic thời gian rồi chuyển trạng thái
		if (isButtonPressed(2) == 1) {
		    if (set_green + set_yellow != set_red) {
		        status = FIX;
		    } else {
		        status = DONE;
		        upvalue(); // áp dụng cả 3 giá trị cùng lúc, chỉ khi hợp lệ
		    }
		    count_set = 0;
		    setTimer(1, 1000); // FIX/DONE hiển thị 3 s
		    lcd_clear_display();
		    // Khi rời khỏi mode setting thì không cần reset timer nhấp nháy nữa
		}

		// Quay lại SET_RED
		if (isButtonPressed(0) == 1) {
			set_yellow = yellow_value; // bỏ qua: giữ giá trị đang chạy
			status = SET_RED;
			blink_status = 1;
			setTimer(2, 500);
			lcd_clear_display();
		}
		break;

	case FIX:
		// Ở chế độ lỗi thì tắt hết đèn hoặc hiển thị thông báo
		Light1(RESET, RESET);
		Light2(RESET, RESET);
		Light3(RESET, RESET);
		Light4(RESET, RESET);
		lcd_goto_XY(1, 0);
		lcd_send_string("ERROR TIME");
		lcd_goto_XY(2, 0);
		lcd_send_string(" ");
		updateCountSet(); // Hàm này dùng timer 1
		if (count_set >= 3) {
			count_set = 0;
			status = SET_RED;
			blink_status = 1;
			setTimer(2, 500); // Chuẩn bị timer nhấp nháy khi quay lại SET_RED
			lcd_clear_display();
		}
		break;

	case DONE:
		// Chế độ hoàn thành
		Light1(RESET, RESET);
		Light2(RESET, RESET);
		Light3(RESET, RESET);
		Light4(RESET, RESET);
		lcd_goto_XY(1, 0);
		lcd_send_string("PERFECT TIME");
		lcd_goto_XY(2, 0);
		lcd_send_string(" ");
		updateCountSet(); // Hàm này dùng timer 1
		if (count_set >= 3) {
			count_set = 0;
			status = INIT;
			clearButtonFlags();
			setTimer(1, 1000); // Timer cho INIT
			lcd_clear_display();
		}
		break;

	default:
		break;
	}
}
