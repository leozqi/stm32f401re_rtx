/*
 * common.c
 *
 *  Created on: May 22, 2025
 *      Author: perig
 */

#include "common.h"
#include <stdio.h>

/* Description: this function initializes all global kernel-level data structures and other variables as required
 * by your design. This function must be called before any other RTX functions will work. Since this function
 * is used to set up your RTX, what it does and how it does it is largely up to your group. It is essential that
 * everyone in the group understands and agrees to how this function works before attempting to write
 * others
 *
 * Return value: none
 */
void osKernelInit(void)
{
    return;
}

/* Description: create a new task and register it with the RTX if possible. Once created, each task is given a
 * unique task id (TID). A TID is an integer between 0 and N-1, where N is the maximum number of tasks
 * that the kernel supports (including the null task), and is decided by the MAX_TASKS macro defined in
 * the common.h file.
 *
 * Expected that application code sets up the relevant TCB fields before calling this function
 *
 * Before returning, a successful call to osCreateTask updates the relevant kernel-level data structures
 * with the information stored in the given TCB. Please ensure the kernel-level data structures are
 * maintained by the kernel (i.e. the caller will not be keeping the task object indefinitely aŌer calling
 * osCreateTask).
 *
 * osCreateTask must also update the input parameter TCB with the unique TID that has been
 * allocated to that task, so the caller can know what TID was assigned to the task it created.
 * Please note that the caller of this function never blocks, but it could be pre-empted
 *
 * This function returns RTX_OK on success and RTX_ERR on failure. Failure happens when a new task
 * cannot be created because of invalid input(s) or the state of the RTX*/
int osCreateTask(TCB *task)
{
}

/* This function is called by application code after the kernel has been initialized to run the
 * first task. It is assumed that once the first task starts, subsequent tasks are run via various methods
 * including yielding and pre-emption. Therefore, if this function is called more than once, or is called
 * before the kernel is initialized, no action should be taken.
 *
 * Groups will likely use this function to initialize the scheduling algorithm given how tasks are stored
 *
 * This function returns RTX_ERR if the kernel is not initialized or if the kernel is already running.
Otherwise, it will not return.*/
int osKernelStart(void);

/* This function immediately halts the execution of one task, saves it contexts, runs the
 * scheduler, and loads the context of the next task to run.
 *
 * 1. The currently running task’s context is saved onto that task’s stack
 * 2. The scheduler is run and the next task is selected
 * 3. That thread’s context is loaded from that task’s stack
 * 4. The CPU resumes execution of the next task
 * Return value: none */
void osYield(void);

/* This funcƟon receives two arguments: a TID and a pointer to a TCB. The funcƟon will
 * retrieve the informaƟon from the TCB of the task with id TID, and fill the TCB pointed to by task_copy
 * with all of its fields, if a task with the given TID exists. The automaƟc evaluaƟon code will use this
 * funcƟon to copy TCB data into a new TCB so that any further manipulaƟons will not affect the exisƟng
 * TCBs in the OS. However, it should be noted that the applicaƟon code is expected to ensure that the TCB
 * pointed to by task exists and can be safely modified
 *
 * Return Value: RTX_OK if a task with the given TID exists, and RTX_ERR otherwise */
int osTaskInfo(task_t TID, TCB *task_copy);

/* This function enables a task to find out its own TID. It is intended to be used by the user
 * applicaƟon, so its behavior if called by a Kernel funcƟon can be up to the Kernel’s design. */
task_t osGetTID(void)
{
}

/* This funcƟon, when called by a running task, immediately causes the task to exit and the
 * scheduler to be called, much in the same way that osYield works. However, when this funcƟon is
 * called the calling task is removed from the scheduler and any resources it was using are returned to the
 * operaƟng system as per your design for future use, including re-using the same TID and/or stack for
 * subsequent tasks. For this deliverable this may be as simple as seƫng its status to DORMANT. However,
 * for subsequent deliverables you will need to carefully consider things like memory allocaƟon
 *
 * Return Value: does not return anything if it was successful. Otherwise, it should return RTX_ERR and do nothing*/
int osTaskExit(void)
{
}
