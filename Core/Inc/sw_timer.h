/*
 * sw_timer.h
 *
 *  Created on: Nov 19, 2024
 *      Author: phanh
 */

#ifndef INC_SW_TIMER_H_
#define INC_SW_TIMER_H_

#define NUM_SW_TIMERS 10

extern int timer_flag[NUM_SW_TIMERS];

/* duration_ms is rounded up to whole scheduler ticks (SCH_TICK_MS) */
void setTimer(int index, int duration_ms);

/* Scheduler task, period = 1 tick */
void timerRun(void);

#endif /* INC_SW_TIMER_H_ */
