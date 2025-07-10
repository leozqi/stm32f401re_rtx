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

void osKernelInit(void);     // P
int osCreateTask(TCB *task); // K
int osKernelStart(void);     // P
void osYield(void);
int osTaskInfo(task_t TID, TCB *task_copy); // K
task_t osGetTID(void);
int osTaskExit(void);

void osSleep(int timeInMs); // P
void osPeriodYield();

#endif /* INC_K_TASK_H_ */
