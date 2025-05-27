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

#include <stdint.h>
#include <stdio.h>

#define TID_NULL 0       // predefined Task ID for the NULL task
#define MAX_TASKS 16     // maximum number of tasks in the system
#define STACK_SIZE 0x200 // min. size of each task's stack
#define KERNEL_STACK_SIZE 0x200 // min. size of the kernel's stack
#define RTX_OK 0
#define RTX_ERR -1

#define PKLL_RTX_DEBUG 1

#define stop_cpu __asm volatile("BKPT #0\n")

enum task_state {
    DORMANT = 0,
    READY,
    RUNNING,
};

typedef unsigned int U32;
typedef unsigned short U16;
typedef char U8;
typedef unsigned int task_t;

typedef struct task_control_block {
    void (*ptask)(void *args); // entry address
    U32 stack_high;            // starting address of stack
    task_t tid;                // task ID
    U8 state;                  // task's state
    U16 stack_size;            // Must be a multiple of 8
    // your own fields at the end
    U32 r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, lr, pc, xpsr;
} TCB;

void osKernelInit(void); // P
int osCreateTask(TCB *task); // K
int osKernelStart(void); // P
void osYield(void);
int osTaskInfo(task_t TID, TCB *task_copy); // K
task_t osGetTID(void);
int osTaskExit(void);

#endif /* INC_COMMON_H_ */
