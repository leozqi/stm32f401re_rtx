#include "common.h"
#include "k_task.h"
#include "k_mem.h"
#include "heap.h"

static kernel_state_t gKernelState = KERNEL_UNINITIALIZED;
static TCB tasks[MAX_TASKS];

TCB *g_current_task = NULL; // used to context switch in stm32f4xx_it.c
TCB *g_next_task = NULL;


/**
 * Ready queue implementation using heap.
 * Minimum deadline is on top.
 */
static TCB *ready[MAX_TASKS+1]; // index 0 unused.
static U32 rq_size = 0;


static inline bool longer_deadline(TCB *a, TCB *b)
{
  if (a->deadline_abs == b->deadline_abs) {
    return (a->tid > b->tid);
  }
  return (a->deadline_abs > b->deadline_abs);
}


static inline void ready_queue_insert(TCB *task)
{
  heap_insert(ready, &rq_size, task, &longer_deadline);
}


static inline TCB *ready_queue_pop()
{
  return heap_pop(ready, &rq_size, &longer_deadline);
}


/**
 * Sleep queue implementation using heap.
 * Almost awake is on top.
 */
static TCB *sleeping[MAX_TASKS+1];
static U32 sleep_size = 0;


static inline bool longer_sleep(TCB *a, TCB *b)
{
  if (a->deadline_wakeup == b->deadline_wakeup) {
    return (a->tid > b->tid);
  }
  return (a->deadline_wakeup > b->deadline_wakeup);
}


static inline void sleeping_insert(TCB *task)
{
  heap_insert(sleeping, &sleep_size, task, &longer_sleep);
}


static inline TCB *sleeping_pop()
{
  return heap_pop(sleeping, &sleep_size, &longer_sleep);
}


void osKernelInit(void)
{
  __asm volatile("SVC #0");
}


void null_task(void)
{
  while (1);
}


/**
 * Kernel stack and heap
 * =====================
 *
 * +---------------------------+--------------+
 * | 0x20018000 = MSP_INIT_VAL |              |
 * |                           | KERNEL STACK |
 * | -KERNEL_STACK_SIZE        |              |
 * +---------------------------+--------------+
 * |                             FREE SPACE   |
 * +---------------------------+--------------+
 * | 0x20014000 = g_heap_end   |              |
 * |                           | HEAP SPACE   |
 * | 0x20008480 = g_heap_start |              |
 * +---------------------------+--------------+
 *
 * There is ONE kernel stack that grows downwards from 0x20018000.
 * The heap grows upwards from 0x20008480 to 0x20014000.
 * Both are located in SRAM: https://stm32world.com/wiki/STM32_Memory_Map
 */
void __osKernelInit(void)
{
  // Get MSP initial value
  uint32_t *msp_init_val = *(uint32_t**) 0x0;

#ifdef KDEBUG
  printf("__osKernelInit:\tMSP_INIT_VAL %#010lx\r\n", (uint32_t) msp_init_val);
#endif

  uint32_t kernel_stack = ((uint32_t) msp_init_val) - KERNEL_STACK_SIZE;
  g_current_task = NULL;

  // Create the null task (not using heap)
  tasks[0].tid = 0;
  tasks[0].state = READY;
  tasks[0].stack_size = STACK_SIZE;
  tasks[0].stack_high = ((uint32_t) kernel_stack) - STACK_SIZE;
  tasks[0].ptask = (void (*)(void *))&null_task;

  // Initialize task array
  for (int i = 1; i < MAX_TASKS; i++) {
    tasks[i].tid = i;
    tasks[i].state = DORMANT;
    tasks[i].stack_size = 0x00; // set stack size to 0 for now
    tasks[i].stack_high = 0x00;
    tasks[i].ptask = NULL;
  }

  gKernelState = KERNEL_INITIALIZED;
}


int osCreateTask(TCB *task)
{
  if (gKernelState == KERNEL_UNINITIALIZED) {
    return RTX_ERR;
  } else if (task == NULL) {
    return RTX_ERR;
  } else if (task->ptask == NULL || task->stack_size < STACK_SIZE) {
    return RTX_ERR;
  }

  task->deadline_initial = 5000;

  int rt_status = 0;
  __asm volatile(
    "MOV r0, %1\n"
    "SVC #1\n"
    "MOV %0, r0\n"
    : "=r"(rt_status)
    : "r"(task)
    : "r0"
  );
  return rt_status;
}


/**
 * Create a new OS task using a reference TCB named ref_t.
 */
int __osCreateTask(TCB *ref_t)
{
  if ((uint32_t)(ref_t->ptask) < FLASH_START_ADDR
      || (uint32_t)(ref_t->ptask) > FLASH_END_ADDR) {
    return RTX_ERR;
  }

  // Get a free TID
  task_t tid = 0;
  uint8_t is_alloc_needed = 1;

  for (uint32_t i = MAX_TASKS-1; i != 0; --i) { // Do not search the null task.
    if (tasks[i].state == DORMANT) {
      tid = i;
      if (tasks[i].stack_size >= ref_t->stack_size) {
        is_alloc_needed = 0; // We also don't need to run k_malloc.
        break;
      }
    }
  }

  if (is_alloc_needed) {
    uint32_t stack_low;

    // If stack_high is not default value, destroy old stack.
    if (tasks[tid].stack_high != 0x00) {
      stack_low = tasks[tid].stack_high - tasks[tid].stack_size;

      if (k_mem_dealloc((void *)stack_low) != RTX_OK) {
        STOP_CPU; // No point doing more in testing
      }
    }
    // Either way, allocate new space fitting stack size.
    stack_low = (uint32_t)__k_mem_alloc(ref_t->stack_size);
    if (stack_low == 0) {
      return RTX_ERR;
    }
    tasks[tid].stack_high = stack_low + ref_t->stack_size;
  }

  tasks[tid].ptask = ref_t->ptask;
  tasks[tid].stack_size = ref_t->stack_size;
  tasks[tid].deadline_initial = ref_t->deadline_initial;
  tasks[tid].deadline_wakeup = 0;
  tasks[tid].deadline_abs = g_system_time + ref_t->deadline_initial; // Because not started yet.
  tasks[tid].state = READY;

  // Construct new frame
  uint32_t *new_psp = (uint32_t*)tasks[tid].stack_high;
  *(--new_psp) = 1 << 24; // xPSR to thumb mode
  *(--new_psp) = (uint32_t)tasks[tid].ptask;
  for (uint8_t i = 0; i < 14; ++i) {
    *(--new_psp) = 0xA; // dummy values.
  }
  tasks[tid].psp = (uint32_t)new_psp;

  ready_queue_insert(&tasks[tid]);

  return RTX_OK;
}


// Helper function to load and start a user task with default registers.
static void start_user_task(task_t tid)
{
  g_current_task = &tasks[tid];
  g_current_task->state = RUNNING;
  g_current_task->deadline_abs = g_system_time + g_current_task->deadline_initial;
  __asm volatile(
      "LDR r0, %0\n"
      "LDMIA r0!, {r4-r11}\n"
      "MSR PSP, r0\n"          // Set PSP to new stack pointer
      "MOV r1, #0x2\n"
      "MSR CONTROL, r1\n"      // Set CONTROL reg to switch to unprivileged thread mode, PSP
      "ISB\n"
      "MOV lr, #0xFFFFFFFD\n"  // Set up LR for return to Thread mode using PSP
      "BX lr\n"
      :                        // No outputs
      : "m"(g_current_task->psp) // Input: stack pointer
      : "r0", "r1"             // What registers does it clobber
  );
}


int osKernelStart(void)
{
  unsigned int rt_status = 0;
  __asm volatile(
      "SVC #2\n"
      "MOV %0, r0\n"
      : "=r"(rt_status));
  return rt_status;
}


int __osKernelStart(void)
{
  if (gKernelState != KERNEL_INITIALIZED) {
    return RTX_ERR;
  }
  if (rq_size == 0) {
    return RTX_OK; // Done
  }

  gKernelState = KERNEL_RUNNING;
  start_user_task(ready_queue_pop()->tid);

  return RTX_OK; // is pre-empted by actual triggered task.
}


static bool find_earlier(void)
{
  // Peek in priority queue
  if (ready[1]->deadline_abs < g_current_task->deadline_abs) {
    g_current_task->state = READY;
    ready_queue_insert(g_current_task);

    g_next_task = ready_queue_pop();
    assert(g_current_task->tid != g_next_task->tid);
    return 1;
  }
  return 0;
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


void osYield(void)
{
#ifdef KDEBUG
  printf("Task %d is yielding\r\n", g_current_task->tid);
  printf("Task %d stack_high: 0x%08x\r\n", g_current_task->tid, g_current_task->stack_high);
#endif
  __asm volatile("SVC #3\n");
}


void __osYield(void)
{
  ENTER_CRITICAL_PENDSV();
  g_current_task->state = READY;
  g_current_task->deadline_abs = g_system_time + g_current_task->deadline_initial;

  if (find_earlier()) {
    set_pendsv();
  }

  EXIT_CRITICAL_PENDSV();
}


/* This function enables a task to find out its own TID. It is intended to be used by the user
 * application, so its behavior if called by a Kernel function can be up to the Kernel's design.
 */
task_t osGetTID(void)
{
  task_t tid = 0;
  __asm volatile(
      "SVC #5\n" // Trigger SVC #5 to get TID
      "MOV %0, r0\n"
      : "=r"(tid)
  );
  return tid;
}


task_t __osGetTID(void)
{
  if (g_current_task != NULL && gKernelState == KERNEL_RUNNING) {
    return (g_current_task->tid);
  } else {
    return 0;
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
  task_copy->deadline_initial = tasks[TID].deadline_initial;
  task_copy->deadline_abs = tasks[TID].deadline_abs;
  task_copy->deadline_wakeup = tasks[TID].deadline_wakeup;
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
  if (g_current_task == NULL || gKernelState != KERNEL_RUNNING)
  {
    return RTX_ERR;
  }
  __asm volatile("SVC #4\n"); // trigger kernel Sys call tp exit task
  return RTX_ERR;             // won't reach if sucessful, but return error code if it does return
}

void __osTaskExit(void)
{
  ENTER_CRITICAL_PENDSV();

  task_t tid = g_current_task->tid;

  // mark current task to DORMANT
  //  current_task->state = DORMANT;

  // clean task TCB for reuse
  tasks[tid].ptask = NULL;
  tasks[tid].psp = 0;
  tasks[tid].state = DORMANT;

  if (find_earlier()) {
    set_pendsv();
  }
  else
  {
    printf("No Ready tasks. Stopping.\r\n");
  }
  EXIT_CRITICAL_PENDSV();
}


/**
 * @brief Calls the kernel function to pause task execution for a specified time frame
 * @param timeInMs The number of milliseconds to sleep (halt execution)
 */
void osSleep(int timeInMs)
{
  __asm volatile(
      "MOV r0, %0\n" // timeInMs
      "SVC #9\n"
      :              // no return values
      : "r"(timeInMs)
      : "r0");
}

/**
 * @brief Switch task state to SLEEPING and set its sleep time, run the scheduler
 * @param timeInMs The number of milliseconds to sleep (halt execution)
 */
void __osSleep(int timeInMs)
{
  ENTER_CRITICAL_PENDSV();
  g_current_task->state = SLEEPING;
  g_current_task->deadline_wakeup = g_system_time + timeInMs;

  g_next_task = ready_queue_pop();
  if (g_next_task == NULL) {
    g_next_task = &tasks[TID_NULL];
  }
  set_pendsv();

  EXIT_CRITICAL_PENDSV();
}
void osPeriodYield(){
  __asm volatile("SVC #10\n");
}

void __osPeriodYield(){

  ENTER_CRITICAL_PENDSV();


  //set task to sleeping until next period
  g_current_task->state = SLEEPING; 

  //new abs deadline for next period

  g_current_task ->deadline_abs = g_system_time +g_current_task->deadline_initial;

  //find sleep time until next period
  uint32_t sleep_time = g_current_task ->deadline_abs;

  g_current_task->deadline_wakeup = sleep_time; //update deadline for next period

  sleeping_insert(g_current_task); //add to sleep queue


  //get next task to run
  g_next_task = ready_queue_pop();
  if(g_next_task == NULL){
    g_next_task = &tasks[TID_NULL];
  }
  set_pendsv(); //for context switch
  EXIT_CRITICAL_PENDSV();
}

/**
 * @brief Switch task state back to READY and reset its deadline, run the schedular
 */
void osWakeUpTask(task_t pid)
{
  ENTER_CRITICAL_PENDSV();

  tasks[pid].state = READY;
  tasks[pid].deadline_wakeup = 0;
  tasks[pid].deadline_abs = g_system_time + tasks[pid].deadline_initial;

  if (find_earlier()) {
    set_pendsv();
  }

  EXIT_CRITICAL_PENDSV();
}


int osCreateDeadlineTask(int deadline, TCB* task){
  if(gKernelState !=KERNEL_INITIALIZED || task == NULL ){
    return RTX_ERR;
  }
  if(task->ptask == NULL||deadline <= 0 || task ->stack_size < STACK_SIZE){
    return RTX_ERR;
  }
   
  uint32_t ptask = (uint32_t)(task->ptask);
  //uint32_t stack_size = task->stack_size;

  if(ptask <FLASH_START_ADDR || ptask > FLASH_END_ADDR){ //checks if valid task function address
    return RTX_ERR;
  }
  
  ENTER_CRITICAL_PENDSV();

  //find free task slot
  task_t tid = 0;
  uint8_t need_alloc = 1;

  for(uint32_t i= MAX_TASKS-1; i != 0; --i){
    if(tasks[i].state == DORMANT){
      tid = i;
      if(tasks[i].stack_size >= task->stack_size){
      need_alloc = 0;
      break;
    }
  }
  }

  if(tid == 0){ //no free task slot
    EXIT_CRITICAL_PENDSV();
    return RTX_ERR;
  }

  //stack allocation
  if(need_alloc){
    uint32_t stack_low;

    //destroy old stack if stack_high isn't default
    if (tasks[tid].stack_high != 0x00){
      stack_low = tasks[tid].stack_high -tasks[tid].stack_size;
      if(k_mem_dealloc((void*)stack_low)!= RTX_OK){
        EXIT_CRITICAL_PENDSV();
        return RTX_ERR;
      }
    }
    //Allocate new stack space
    stack_low = (uint32_t)__k_mem_alloc(task->stack_size);
    if(stack_low ==0){
      EXIT_CRITICAL_PENDSV();
      return RTX_ERR;
    }
    tasks[tid].stack_high = stack_low +task->stack_size;

  }

  //Setup stack (top-down) with dummy frame

  uint32_t *sp = (uint32_t*)tasks[tid].stack_high;
  *(--sp) = 1<< 24; //xPSR
  *(--sp) = ptask; //pc
  for (int i = 0; i < 14; i++){
    *(--sp) = 0xA; //dummy values
  }

  //intitalize TCB

  tasks[tid].ptask = task->ptask;
  tasks[tid].psp = (uint32_t) sp;
  tasks[tid].stack_size = task->stack_size;
  tasks[tid].state = READY;
  tasks[tid].tid = tid;
  
  tasks[tid].deadline_initial = deadline;
  tasks[tid].deadline_wakeup = 0;
  tasks[tid].deadline_abs = g_system_time + deadline;

  //add task to ready queue
  ready_queue_insert(&tasks[tid]);

  task->tid =tid; //set tid in reference task

  //prempt if new task's deadline is sooner
  if(g_current_task !=NULL &&g_current_task ->state == RUNNING && tasks[tid].deadline_abs < g_current_task ->deadline_abs){
    g_current_task->state = READY;
    ready_queue_insert(g_current_task);
    g_next_task = &tasks[tid];

    set_pendsv(); //context switch
  }
  EXIT_CRITICAL_PENDSV();
  return RTX_OK;

}