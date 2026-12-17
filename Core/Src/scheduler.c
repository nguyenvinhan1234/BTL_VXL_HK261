/*
 * scheduler.c
 *
 * O(1) scheduler on a doubly linked list sorted by run time.
 * Each node stores Delay relative to the node before it, so:
 *   - SCH_Update (timer interrupt) only decrements the head: O(1)
 *   - SCH_Add_Task walks the list to find the insert position: O(n)
 *   - SCH_Delete_Task finds the node by ID and gives its Delay to the next node: O(n)
 * Periodic nodes are re-inserted after running (no new malloc);
 * one-shot nodes (Period = 0) are freed after running.
 */

#include "scheduler.h"
#include "main.h"           /* CMSIS: __get_PRIMASK, __disable_irq */

struct node {
	sTasks task;
	struct node *next;
	struct node *prev;
};
typedef struct node node;

typedef struct {
	node *head;
	node *tail;
	uint32_t count;
} LIST;

static LIST SCH_Tasks_G = { NULL, NULL, 0 };
static uint32_t SCH_next_id = 1;

/* Task currently being executed by SCH_Dispatch_Tasks (already detached from the list) */
static node *SCH_running = NULL;
static uint8_t SCH_running_deleted = 0;

/* The list is shared with SCH_Update (TIM2 interrupt): edit it with interrupts masked */
static uint32_t SCH_Lock(void) {
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	return primask;
}

static void SCH_Unlock(uint32_t primask) {
	if (primask == 0) {
		__enable_irq();
	}
}

/* A head with Delay 0 is due now */
static void SCH_Mark_Head_Ready(void) {
	if (SCH_Tasks_G.head != NULL && SCH_Tasks_G.head->task.Delay == 0) {
		SCH_Tasks_G.head->task.RunMe = 1;
	}
}

/* Insert a node sorted by run time; newNode->task.Delay is absolute on entry. Lock held. */
static void SCH_Insert_Node(node *newNode) {
	newNode->next = NULL;
	newNode->prev = NULL;

	node *curr = SCH_Tasks_G.head;
	while (curr != NULL && newNode->task.Delay >= curr->task.Delay) {
		newNode->task.Delay -= curr->task.Delay;
		curr = curr->next;
	}

	if (curr == NULL) {
		/* append at the tail */
		newNode->prev = SCH_Tasks_G.tail;
		if (SCH_Tasks_G.tail != NULL) {
			SCH_Tasks_G.tail->next = newNode;
		} else {
			SCH_Tasks_G.head = newNode;
		}
		SCH_Tasks_G.tail = newNode;
	} else {
		/* insert before curr, curr keeps its run time */
		curr->task.Delay -= newNode->task.Delay;
		newNode->next = curr;
		newNode->prev = curr->prev;
		if (curr->prev != NULL) {
			curr->prev->next = newNode;
		} else {
			SCH_Tasks_G.head = newNode;
		}
		curr->prev = newNode;
	}
	SCH_Tasks_G.count++;
	SCH_Mark_Head_Ready();
}

/* Unlink a node; the next node inherits its Delay so later run times do not move. Lock held. */
static void SCH_Unlink_Node(node *n) {
	if (n->next != NULL) {
		n->next->task.Delay += n->task.Delay;
		n->next->prev = n->prev;
	} else {
		SCH_Tasks_G.tail = n->prev;
	}
	if (n->prev != NULL) {
		n->prev->next = n->next;
	} else {
		SCH_Tasks_G.head = n->next;
	}
	n->next = NULL;
	n->prev = NULL;
	SCH_Tasks_G.count--;
	SCH_Mark_Head_Ready();
}

void SCH_Init(void) {
	uint32_t pm = SCH_Lock();
	node *n = SCH_Tasks_G.head;
	while (n != NULL) {
		node *next = n->next;
		free(n);
		n = next;
	}
	SCH_Tasks_G.head = NULL;
	SCH_Tasks_G.tail = NULL;
	SCH_Tasks_G.count = 0;
	SCH_Unlock(pm);
}

uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY, uint32_t PERIOD) {
	if (pFunction == NULL || SCH_Tasks_G.count >= SCH_MAX_TASKS) {
		return SCH_NO_TASK_ID;
	}
	node *newNode = (node*) malloc(sizeof(node));
	if (newNode == NULL) {
		return SCH_NO_TASK_ID;
	}
	newNode->task.pTask = pFunction;
	newNode->task.Delay = DELAY;
	newNode->task.Period = PERIOD;
	newNode->task.RunMe = 0;

	uint32_t pm = SCH_Lock();
	uint32_t id = SCH_next_id++;
	if (SCH_next_id == SCH_NO_TASK_ID) {
		SCH_next_id = 1;
	}
	newNode->task.TaskID = id;
	SCH_Insert_Node(newNode);
	SCH_Unlock(pm);

	return id;
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
	uint32_t pm = SCH_Lock();

	/* The running task deleting itself: do not re-insert it after it returns */
	if (SCH_running != NULL && SCH_running->task.TaskID == taskID) {
		SCH_running_deleted = 1;
		SCH_Unlock(pm);
		return 1;
	}

	node *n = SCH_Tasks_G.head;
	while (n != NULL && n->task.TaskID != taskID) {
		n = n->next;
	}
	if (n == NULL) {
		SCH_Unlock(pm);
		return 0;
	}
	SCH_Unlink_Node(n);
	SCH_Unlock(pm);

	free(n);
	return 1;
}

void SCH_Update(void) {
	node *head = SCH_Tasks_G.head;

	if (head == NULL) {
		return;
	}
	if (head->task.Delay > 0) {
		head->task.Delay--;
	}
	if (head->task.Delay == 0) {
		head->task.RunMe = 1;
	}
}

void SCH_Dispatch_Tasks(void) {
	for (;;) {
		uint32_t pm = SCH_Lock();
		node *n = SCH_Tasks_G.head;

		if (n == NULL || n->task.RunMe == 0) {
			SCH_Unlock(pm);
			return;
		}
		/* Detach the due task (its Delay is 0, so the next run times do not change) */
		SCH_Unlink_Node(n);
		n->task.RunMe = 0;
		SCH_running = n;
		SCH_running_deleted = 0;
		SCH_Unlock(pm);

		(*n->task.pTask)();

		pm = SCH_Lock();
		SCH_running = NULL;
		if (n->task.Period > 0 && !SCH_running_deleted) {
			n->task.Delay = n->task.Period;    /* periodic: re-use the node */
			SCH_Insert_Node(n);
			n = NULL;
		}
		SCH_Unlock(pm);

		if (n != NULL) {
			free(n);                            /* one-shot or deleted task */
		}
	}
}
