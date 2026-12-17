/*
 * fsm_automatic.c
 *
 *  Created on: Dec, 2025
 *      Author: Nguyễn Vĩ Nhân
 */

#include "fsm_automatic.h"
#include "lcd.h"
#include "dht20.h"
#include <stdio.h>

int count_set;
int seg1;
int seg2;

void set() {
	count_set = 0;
	seg1 = 0;
	seg2 = 0;
}

void updateCountSet() {
	if (timer_flag[1] == 1) {
		count_set++;
		setTimer(1, 1000);
		lcd_clear_display();
	}
}

void display_environment(void) {
	char buf[10];

	if (!dht20_is_valid()) {
		lcd_goto_XY(1, 9);
		lcd_send_string("T:--.-C");
		lcd_goto_XY(2, 9);
		lcd_send_string("H:--.-%");
		return;
	}

	int t = dht20_get_temp_x10();
	int h = dht20_get_humi_x10();

	snprintf(buf, sizeof(buf), "T:%s%d.%dC", (t < 0) ? "-" : "", (t < 0 ? -t : t) / 10, (t < 0 ? -t : t) % 10);
	lcd_goto_XY(1, 9);
	lcd_send_string(buf);
	snprintf(buf, sizeof(buf), "H:%d.%d%%", h / 10, h % 10);
	lcd_goto_XY(2, 9);
	lcd_send_string(buf);
}

void fsm_auto_run() {
	switch (status) {
	case INIT:
		Light1(RESET, RESET);
		Light2(RESET, RESET);
		Light3(RESET, RESET);
		Light4(RESET, RESET);
		setTimer(1, 1000);
		set();
		lcd_clear_display();
		status = AUTO_RED_GREEN;
		break;

	case AUTO_RED_GREEN:
		Light1(SET, SET);
		Light2(SET, RESET);
		Light3(SET, SET);
		Light4(SET, RESET);
		lcd_display_value(1, 0, seg1);
		lcd_display_value(2, 0, seg2);
		display_environment();
		seg1 = red_value - count_set;
		seg2 = green_value - count_set;
		updateCountSet();
		if (count_set >= red_value - yellow_value) {
			count_set = 0;
			status = AUTO_RED_YELLOW;
		}
		if (isButtonLongPressed(1) == 1) {
			status = MAN_RED_GREEN;
			clearButtonFlags();
			lcd_clear_display();
			set();
		}
		if (isButtonPressed(0) == 1) {
			set();
			status = SET_RED;
			clearButtonFlags();
			setTimer(2, 500);
		}
		break;

	case AUTO_RED_YELLOW:
		Light1(SET, SET);
		Light2(RESET, SET);
		Light3(SET, SET);
		Light4(RESET, SET);
		seg1 = yellow_value - count_set;
		seg2 = yellow_value - count_set;
		lcd_display_value(1, 0, seg1);
		lcd_display_value(2, 0, seg2);
		display_environment();
		updateCountSet();
		if (count_set >= red_value - green_value) {
			count_set = 0;
			status = AUTO_GREEN_RED;
		}

		if (isButtonLongPressed(1) == 1) {
			lcd_clear_display();
			status = MAN_RED_GREEN;
			clearButtonFlags();
			set();
		}
		if (isButtonPressed(0) == 1) {
			set();
			status = SET_RED;
			clearButtonFlags();
			setTimer(2, 500);
		}
		break;

	case AUTO_GREEN_RED:
		Light1(SET, RESET);
		Light2(SET, SET);
		Light3(SET, RESET);
		Light4(SET, SET);
		seg1 = green_value - count_set;
		seg2 = red_value - count_set;
		lcd_display_value(1, 0, seg1);
		lcd_display_value(2, 0, seg2);
		display_environment();

		updateCountSet();
		if (count_set >= red_value - yellow_value) {
			count_set = 0;
			status = AUTO_YELLOW_RED;
		}

		if (isButtonLongPressed(1) == 1) {
			lcd_clear_display();
			status = MAN_RED_GREEN;
			clearButtonFlags();
			set();
		}
		if (isButtonPressed(0) == 1) {
			set();
			status = SET_RED;
			clearButtonFlags();
			setTimer(2, 500);

		}
		break;

	case AUTO_YELLOW_RED:
		Light1(RESET, SET);
		Light2(SET, SET);
		Light3(RESET, SET);
		Light4(SET, SET);
		seg1 = yellow_value - count_set;
		seg2 = yellow_value - count_set;
		lcd_display_value(1, 0, seg1);
		lcd_display_value(2, 0, seg2);
		display_environment();

		updateCountSet();
		if (count_set >= red_value - green_value) {
			count_set = 0;
			status = AUTO_RED_GREEN;
			set();
		}
		if (isButtonLongPressed(1) == 1) {
			lcd_clear_display();
			status = MAN_RED_GREEN;
			clearButtonFlags();
			set();
		}
		if (isButtonPressed(0) == 1) {
			set();
			status = SET_RED;
			clearButtonFlags();
			setTimer(2, 500);
		}

		break;

	default:
		break;
	}
}
