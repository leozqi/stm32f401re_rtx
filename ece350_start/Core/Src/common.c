/*
 * common.c
 *
 *  Created on: May 22, 2025
 *      Author: perig, leozqi
 */

#include "common.h"

// OS MEMORY MAP CONFIGURATION DETAILS
// -----------------------------------
// In the ARM Cortex architecture stacks grow downward, from high address to low.
// System Stack pointer (MSP) is used to manage the system stack.
// Process Stack pointer (PSP) is used to manage the process stack.
//
// We may have a maximum of MAX_TASKS, whose operating information will be
// stored in RAM underneath our stack.

extern void __osKernelInit(void);
extern int __osCreateTask(uint32_t ptask, uint32_t stack_size, task_t *ptid);
extern int __osKernelStart(void);
extern void __osYield(void);
extern void __osTaskExit(void);
extern task_t __osGetTID(void);

extern void *__k_mem_alloc(size_t size);
extern int __k_mem_dealloc(void *ptr);
extern int __k_mem_count_extfrag(size_t size);

void SVC_Handler_Main(unsigned int *svc_args)
{
  // Get SVC number from instruction
  unsigned int svc_number = ((char *)svc_args[6])[-2];

  /**
   * Stack frame contains:
   * - Stacked R0 = svc_args[0]
   * - Stacked R1 = svc_args[1]
   * - Stacked R2 = svc_args[2]
   * - Stacked R3 = svc_args[3]
   * - Stacked R12 = svc_args[4]
   * - Stacked LR = svc_args[5]
   * - Stacked PC = svc_args[6]
   * - Stacked xPSR = svc_args[7]
   */
  switch (svc_number)
  {
  case (0): // OS init
    __osKernelInit();
    break;
  case (1): // osCreateTask
    svc_args[0] = __osCreateTask(svc_args[0], svc_args[1], (task_t *)svc_args[2]);
    break;
  case (2): // osKernelStart
    svc_args[0] = __osKernelStart();
    break;
  case (3): // osYield
    __osYield();
    break;
  case (4):
    __osTaskExit();
    break;
  case (5):
    svc_args[0] = __osGetTID();
    break;
  case (6):
    svc_args[0] = (uint32_t)__k_mem_alloc(svc_args[0]);
    break;
  case (7):
    svc_args[0] = __k_mem_dealloc((void *)svc_args[0]);
    break;
  case (8):
    svc_args[0] = __k_mem_count_extfrag(svc_args[0]);
    break;
  case (9):
    __osSleep(svc_args[0]);
    break;
  default:
    printf("ERROR: Unknown SVC number '%u'\r\n", svc_number);
    STOP_CPU;
    break;
  } // END switch svc_number
}
