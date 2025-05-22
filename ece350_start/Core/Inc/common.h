/*
 * common.h
 *
 *  Created on: Jan 5, 2024
 *      Author: nexususer
 *
 *      NOTE: If you feel that there are common
 *      C functions corresponding to this
 *      header, then any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */

#ifndef INC_COMMON_H_
#define INC_COMMON_H_

#define TID_NULL 0       // predefined Task ID for the NULL task
#define MAX_TASKS 16     // maximum number of tasks in the system
#define STACK_SIZE 0x200 // min. size of each task’s stack
#define DORMANT 0        // state of terminated task
#define READY 1          // state of task that can be scheduled but is not running
#define RUNNING 2        // state of running task

// Our own defines:

typedef unsigned int U32;
typedef unsigned short U16;
typedef char U8;
typedef unsigned int task_t;

// Definition of TCB
typedef struct task_control_block
{
    void (*ptask)(void *args); // entry address
    U32 stack_high;            // starting address of stack (high address)
    task_t tid;                // task ID
    U8 state;                  // task's state
    U16 stack_size;            // stack size. Must be a multiple of 8
    // your own fields at the end
} TCB;

// Function  Skeletons
void osKernelInit(void); // P

int osCreateTask(TCB *task); // K

int osKernelStart(void); // P

void osYield(void);

int osTaskInfo(task_t TID, TCB *task_copy); // K

task_t osGetTID(void);

int osTaskExit(void);

#endif /* INC_COMMON_H_ */
