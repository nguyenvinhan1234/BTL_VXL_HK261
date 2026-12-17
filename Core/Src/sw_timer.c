/*
 * sw_timer[.c
 *
 *  Created on: Nov 19, 2024
 *      Author: phanh
 */

#include "sw_timer.h"
#include "scheduler.h"

int timer_flag[NUM_SW_TIMERS];
int timer_counter[NUM_SW_TIMERS];

void setTimer(int index, int duration_ms)
{
	if (index < 0 || index >= NUM_SW_TIMERS) {
		return;
	}
	timer_flag[index] = 0;
	timer_counter[index] = (duration_ms + SCH_TICK_MS - 1) / SCH_TICK_MS;
}

void timerRun(void)
{
	for(int i = 0; i < NUM_SW_TIMERS; i++)
	{
		if (timer_counter[i] > 0)
		{
			timer_counter[i]--;
			if(timer_counter[i] <= 0)
			{
				timer_flag[i] = 1;
			}
		}
	}
}
