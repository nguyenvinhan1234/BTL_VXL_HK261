/*
 * scheduler.h
 *
 * O(1) cooperative scheduler.
 * Tasks are kept in a doubly linked list sorted by run time; each node stores
 * its Delay RELATIVE to the node before it, so SCH_Update only touches the head.
 */

#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>

/* Tick of SCH_Update (TIM2 interrupt period), in ms */
#define SCH_TICK_MS     10

#define SCH_MAX_TASKS   10

/* Returned by SCH_Add_Task when the task could not be added */
#define SCH_NO_TASK_ID  0

typedef struct {
	void (*pTask)(void);
	uint32_t Delay;     /* ticks left, relative to the previous task in the list */
	uint32_t Period;    /* ticks, 0 = one-shot task */
	uint32_t RunMe;     /* set by SCH_Update when the task is due */
	uint32_t TaskID;
} sTasks;

void     SCH_Init(void);

/* DELAY and PERIOD are in ticks (SCH_TICK_MS). Returns the task ID, or SCH_NO_TASK_ID. */
uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY, uint32_t PERIOD);

/* Removes any task by ID. Returns 1 if removed, 0 if no such task. */
uint8_t  SCH_Delete_Task(uint32_t taskID);

/* Called from the TIM2 interrupt every SCH_TICK_MS. O(1). */
void     SCH_Update(void);

/* Called from the main loop: runs every task that is due. */
void     SCH_Dispatch_Tasks(void);

#endif /* INC_SCHEDULER_H_ */
