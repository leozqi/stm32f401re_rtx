/*
 * common.c
 *
 *  Created on: May 22, 2025
 *      Author: perig, leozqi
 */

#include "common.h"

/**
 * As current_task and next_task can be R/W by PendSV and osYield, disable
 * PendSV temporarily to prevent race conditions from the handler interrupting
 * osYield. Methods provided by ARM CMSIS.
 */
#define ENTER_CRITICAL_PENDSV() NVIC_DisableIRQ(PendSV_IRQn)
#define EXIT_CRITICAL_PENDSV() NVIC_EnableIRQ(PendSV_IRQn)

// OS MEMORY MAP CONFIGURATION DETAILS
// -----------------------------------
// In the ARM Cortex architecture stacks grow downward, from high address to low.
// System Stack pointer (MSP) is used to manage the system stack.
// Process Stack pointer (PSP) is used to manage the process stack.
//
// We may have a maximum of MAX_TASKS, whose operating information will be
// stored in RAM underneath our stack.

static volatile TCB tasks[MAX_TASKS];

// For context switch
volatile TCB *current_task = NULL;
volatile TCB *next_task = NULL;

static kernel_state_t gKernelState = KERNEL_UNINITIALIZED;
static uint32_t gNextStackTop;

void osKernelInit(void)
{
  __asm volatile("SVC #0");
}; // All it does is call SVC 0

// Initialize the kernel
void __osKernelInit(void)
{
  // Get MSP initial value
  uint32_t *msp_init_val = *(uint32_t **)0x0;
  uint32_t kernel_stack = ((uint32_t)msp_init_val) - KERNEL_STACK_SIZE;

  current_task = NULL;

  // Null task
  tasks[0].tid = 0;
  tasks[0].state = DORMANT;
  tasks[0].stack_size = STACK_SIZE;
  tasks[0].stack_high = ((uint32_t)kernel_stack) - STACK_SIZE;
  tasks[0].ptask = NULL;

  // Initialize task array
  for (int i = 1; i < MAX_TASKS; i++)
  {
    tasks[i].tid = i;
    tasks[i].state = DORMANT;
    tasks[i].stack_size = 0x00; // set stack size to 0 for now
    tasks[i].stack_high = 0;
    tasks[i].ptask = NULL;
  }

  gKernelState = KERNEL_INITIALIZED;
  gNextStackTop = tasks[0].stack_high;
}

/**
 * @brief Checks if a ptask address is valid.
 * @param ptask_addr A raw numeric address of a ptask.
 * @return RTX_OK on valid address, else RTX_ERR.
 */
static inline int is_valid_ptask(uint32_t ptask_addr)
{
  int ret = (ptask_addr >= FLASH_START_ADDR && ptask_addr <= FLASH_END_ADDR) ? RTX_OK : RTX_ERR;
  return ret;
}

/**
 * @brief Gets the next free PID in the list.
 * @param pid A pointer to store the PID in, if any.
 * @param stack_size used to determine if stack space required of TCB
 * @return RTX_OK on PID found, else RTX_ERR.
 */
static int get_free_pid(task_t *pid, uint32_t stack_size)
{
  int ret = RTX_ERR;

  if (pid == NULL)
  {
    return ret;
  }

  for (uint8_t i = 1; i < MAX_TASKS; i++)
  {
    if (tasks[i].state != DORMANT)
    {
      continue;
    }
    // If TCB's stack space was previously allocated, check if it is enough for new task
    if (tasks[i].stack_size != 0 && tasks[i].stack_size < stack_size)
    {
      continue;
    }

    ret = RTX_OK;
    *pid = i;
    break;
  }

  return ret;
}

/**
 * @brief Verifies that the stack_size of input TCB is valid, larger than min stack size and will fit within allocatable memory
 * @param pid The tid value of the TCB being used for stack allocation/reuse
 * @param stack_size The stack_size from the input TCB
 * @param is_allocated Whether this task has been allocated space already.
 * @return RTX_OK on valid stack_size, RTX_ERR otherwise
 */
// static int is_valid_stack_size(task_t pid, uint32_t stack_size, uint8_t is_allocated)
// {
//   uint32_t *msp_init_val = *(uint32_t **)0x0;

//   int ret = RTX_ERR;

//   if (stack_size < STACK_SIZE)
//   {
//     return ret;
//   }

//   uint8_t is_overflowing = (gNextStackTop - stack_size) < ((uint32_t)msp_init_val - MAX_STACK_SIZE);
//   if (is_allocated && is_overflowing) {
//     return ret;
//   }

//   ret = RTX_OK;
//   return ret;
// }

static int is_valid_stack_size(task_t pid, uint32_t stack_size)
{
  uint32_t *msp_init_val = *(uint32_t **)0x0;

  int ret = RTX_ERR;

  if (stack_size < STACK_SIZE)
  {
    return ret;
  }

  uint8_t is_overflowing = (tasks[pid - 1].stack_high - stack_size) < ((uint32_t)msp_init_val - MAX_STACK_SIZE);
  if (is_overflowing) {
    return ret;
  }

  ret = RTX_OK;
  return ret;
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
// Only parameter that should be set is the ptask entry address.
/**
 * @brief If input TCB is valid, extracts the ptask, stack_size and pointer
 */

int osCreateTask(TCB *task)
{
  if (gKernelState == KERNEL_UNINITIALIZED)
  {
    return RTX_ERR;
  }

  if (task == NULL || task->ptask == NULL || task->stack_size < STACK_SIZE)
  {
    return RTX_ERR;
  }

  int rt_status = 0;

  uint32_t ptask = (uint32_t)(task->ptask);
  uint32_t stack_size = (uint32_t)(task->stack_size);
  task_t *tid = &(task->tid);

  // Call SVC #1 with ptask as argument in R0
  __asm volatile(
      "MOV r0, %1\n" // ptask
      "MOV r1, %2\n" // stack_size
      "MOV r2, %3\n" // ptid
      "SVC #1\n"
      "MOV %0, r0\n"
      : "=r"(rt_status)
      : "r"(ptask), "r"(stack_size), "r"(tid)
      : "r0", "r1", "r2");

  return rt_status;
}

int __osCreateTask(uint32_t ptask, uint32_t stack_size, task_t *ptid)
{
  int ret = RTX_ERR;

  ret = is_valid_ptask(ptask);
  if (ret < 0)
  {
    return ret;
  }

  task_t pid;
  ret = get_free_pid(&pid, stack_size);
  if (ret < 0)
  {
    return ret;
  }

  ret = is_valid_stack_size(pid, stack_size);

  // uint8_t is_allocated = (tasks[pid].stack_size == 0);
  // ret = is_valid_stack_size(pid, stack_size, is_allocated);
  if (ret < 0)
  {
    return ret;
  }

  // if (is_allocated) {
  //   gNextStackTop -= stack_size;

  //   tasks[pid].stack_high = gNextStackTop;
  // }
  tasks[pid].stack_high = tasks[pid - 1].stack_high - stack_size;
  uint32_t *task_stack = (uint32_t *)tasks[pid].stack_high;

  *(--task_stack) = 1 << 24; // xPSR to Thumb
  *(--task_stack) = ptask;   // Set PC to ptask

  for (int i = 0; i < 14; ++i)
  {
    *(--task_stack) = 0xA;
  }

  tasks[pid].ptask = (void (*)(void *))ptask;
  tasks[pid].state = READY;
  tasks[pid].psp = (uint32_t)task_stack;
  tasks[pid].stack_size = stack_size;

  *ptid = tasks[pid].tid;

  ret = RTX_OK;
  return ret;
}

void osYield(void)
{
  __asm volatile("SVC #3\n");
}

static void set_pendsv(void)
{
  // Trigger PendSV by setting PENDSVSET bit (bit 28) in ICSR (0xE000ED04)
  __asm volatile(             // See architecture manual b3.2.2.
      "LDR r0, =0xE000ED04\n" // Load address of ICSR
      "LDR r1, [r0]\n"        // Read current ICSR value
      "MOV r2, (1 << 28)\n"   // Prepare bit to set
      "ORR r1, r2\n"          // Set the bit
      "STR r1, [r0]\n"        // Store back to ICSR
      "ISB\n"                 // Instruction barrier
      : : : "r0", "r1", "r2"  // Clobbers
  );
}

// Takes current_task and next_task and runs the scheduler.
// If there is a suitable candidate, updates next_task to be a different task than current_task.
// Otherwise next_task will be the same as current_task.
// Returns 1 if a context switch is needed, 0 otherwise.
static uint8_t run_scheduler(void)
{
  next_task = current_task;
  for (int i = current_task->tid + 1; i < MAX_TASKS; i++)
  {
    if (tasks[i].state == READY)
    {
      next_task = &tasks[i];
      return 1;
    }
  }

  // If we haven't found any tasks with greater TID, look for ones with smaller.
  if (next_task == current_task)
  {
    for (int i = 0; i < current_task->tid; i++)
    {
      if (tasks[i].state == READY)
      {
        next_task = &tasks[i];
        return 1;
      }
    }
  }
  return 0;
}

void __osYield(void)
{
  ENTER_CRITICAL_PENDSV();
  current_task->state = READY;

  if (run_scheduler())
  {
    // Need to context switch
    set_pendsv();
  }

  EXIT_CRITICAL_PENDSV();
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
int osKernelStart(void)
{
  unsigned int rt_status = 0;
  __asm volatile(
      "SVC #2\n"
      "MOV %0, r0\n"
      : "=r"(rt_status));
  return rt_status;
}

// Helper function to load and start a user task with default registers.
static void start_user_task(task_t tid)
{
  current_task = &tasks[tid];
  current_task->state = RUNNING;
  __asm volatile(
      "LDR r0, %0\n"           // Load stack pointer into r0
      "LDMIA r0!, {r4-r11}\n"  // Load r4-r11 from stack
      "MSR PSP, r0\n"          // Set PSP to new stack pointer
      "MOV r1, #0x2\n"         // Load 2 into r1 (switch to unprivileged thread mode, PSP)
      "MSR CONTROL, r1\n"      // Set CONTROL register
      "ISB\n"                  // Instruction barrier after changing CONTROL
      "MOV lr, #0xFFFFFFFD\n"  // Set up LR for return to Thread mode using PSP
      "BX lr\n"                // Return
      :                        // No outputs
      : "m"(current_task->psp) // Input: stack pointer
      : "r0", "r1"             // Clobbers
  );
}

int __osKernelStart(void)
{
  int ret = RTX_ERR;

  if (gKernelState != KERNEL_INITIALIZED)
  {
    return ret;
  }

  ret = RTX_OK;
  if (tasks[1].state == DORMANT)
  {
    // No tasks to run, so we're done
  }
  else
  {
    // Else, start the task with load_task... osKernelStart will not return.
    gKernelState = KERNEL_RUNNING;

    start_user_task(1);
  }

  return ret;
}

/* This function enables a task to find out its own TID. It is intended to be used by the user
 * application, so its behavior if called by a Kernel function can be up to the Kernel's design. */
task_t osGetTID(void)
{
  task_t tid = 0;
  __asm volatile(
      "SVC #5\n" // Trigger SVC #5 to get TID
      "MOV %0, r0\n"
      : "=r"(tid));
  return tid;
}

void __osGetTID(void)
{
  if (current_task != NULL && gKernelState == KERNEL_RUNNING)
  {
    __asm volatile(
        "MOV r0, %0\n"
        : : "r"(current_task->tid));
  }
  else
  {
    __asm volatile("MOV r0, #0\n"); // Return 0 if no task running
  }
}

/**
 * @brief
 * This function receives two arguments: a TID and a pointer to a TCB. The
 * function will retrieve the information from the TCB of the task with id TID,
 * and fill the TCB pointed to by task_copy with all of its fields, if a task
 * with the given TID exists. The automatic evaluation code will use this
 * function to copy TCB data into a new TCB so that any further manipulations
 * will not affect the existing TCBs in the OS. However, it should be noted
 * that the application code is expected to ensure that the TCB pointed to by
 * task exists and can be safely modified.
 *
 * @param TID The TID of the task to copy from.
 * @param task_copy A pointer to the TCB to copy into.
 * @return RTX_OK if a task with the given TID exists, else RTX_ERR.
 */
int osTaskInfo(task_t TID, TCB *task_copy)
{
  int ret = RTX_ERR;

  if (TID >= MAX_TASKS || task_copy == NULL)
  {
    return ret;
  }

  if (tasks[TID].state == DORMANT)
  {
    return ret;
  }

  // Copy over fields (so TCB in tasks cannot be modified later)
  task_copy->psp = tasks[TID].psp;
  task_copy->ptask = tasks[TID].ptask;
  task_copy->stack_high = tasks[TID].stack_high;
  task_copy->stack_size = tasks[TID].stack_size;
  task_copy->state = tasks[TID].state;
  task_copy->tid = tasks[TID].tid;

  ret = RTX_OK;
  return ret;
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
  if (current_task == NULL || gKernelState != KERNEL_RUNNING)
  {
    return RTX_ERR;
  }
  __asm volatile("SVC #4\n"); // trigger kernel Sys call tp exit task
  return RTX_ERR;             // won't reach if sucessful, but return error code if it does return
}

void __osTaskExit(void)
{
  ENTER_CRITICAL_PENDSV();

  task_t tid = current_task->tid;

  // mark current task to DORMANT
  //  current_task->state = DORMANT;

  // clean task TCB for reuse
  tasks[tid].ptask = NULL;
  tasks[tid].psp = 0;
  tasks[tid].state = DORMANT;

  EXIT_CRITICAL_PENDSV();

  if (run_scheduler())
  {
    // Need to context switch
    set_pendsv(); // PendSV switched to next_task
  }
  else
  {
    printf("No Ready tasks. Stopping.\r\n");
  }

  WAIT();
}

void SVC_Handler_Main(unsigned int *svc_args)
{
  // Get SVC number from instruction
  unsigned int svc_number = ((char *)svc_args[6])[-2];

  // Stack frame contains:
  // Stacked R0 = svc_args[0]
  // Stacked R1 = svc_args[1]
  // Stacked R2 = svc_args[2]
  // Stacked R3 = svc_args[3]
  // Stacked R12 = svc_args[4]
  // Stacked LR = svc_args[5]
  // Stacked PC = svc_args[6]
  // Stacked xPSR = svc_args[7]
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
    __osGetTID();
    break;
  default:
    printf("ERROR: Unknown SVC number '%u'\r\n", svc_number);
    STOP_CPU;
    break;
  } // END switch svc_number
}
