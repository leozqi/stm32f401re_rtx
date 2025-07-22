/*
 * k_task.h
 *
 *  Created on: Jan 5, 2024
 *      Author: nexususer
 *
 *      NOTE: any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */

#ifndef INC_K_TASK_H_
#define INC_K_TASK_H_

#include "common.h"

void osKernelInit(void);
int osCreateTask(TCB *task);
int osKernelStart(void);
void osYield(void);
int osTaskInfo(task_t TID, TCB *task_copy);
task_t osGetTID(void);
int osTaskExit(void);

void osSleep(int timeInMs);
void osPeriodYield();
int osCreateDeadlineTask(int deadline, TCB* task);

bool find_earlier(void);
void set_pendsv(void);

extern void __osKernelInit(void);
extern int __osCreateTask(TCB *ref_t);
extern int __osKernelStart(void);
extern void __osYield(void);
extern void __osTaskExit(void);
extern task_t __osGetTID(void);
extern void __osSleep(int timeInMs);

#endif /* INC_K_TASK_H_ */
