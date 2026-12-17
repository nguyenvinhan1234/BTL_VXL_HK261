/*
 * button.h
 *
 *  Created on: Nov 19, 2024
 *      Author: phanh
 */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include "main.h"

#define NORMAL_STATE SET
#define PRESSED_STATE RESET

#define NUM_BUTTONS 3

/* getKeyInput runs every scheduler tick (10 ms): counts below are in reads */
#define DEBOUNCE_DURATION 0
#define LONG_PRESS_DURATION 100     /* 100 x 10 ms = 1 s */

extern int buttonState[NUM_BUTTONS];

int isButtonPressed(int index);
int isButtonLongPressed(int index);
/* Drop pending presses, e.g. when the mode changes */
void clearButtonFlags(void);
void getKeyInput(void);

#endif /* INC_BUTTON_H_ */
