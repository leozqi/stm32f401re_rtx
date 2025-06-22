#include "main.h"
#include <stdio.h>
#include "common.h"
#include "k_task.h"
#include "k_mem.h"

#define ARM_CM_DEMCR (*(uint32_t *)0xE000EDFC)
#define ARM_CM_DWT_CTRL (*(uint32_t *)0xE0001000)
#define ARM_CM_DWT_CYCCNT (*(uint32_t *)0xE0001004)

int main(void)
{

  /* MCU Configuration: Don't change this or the whole chip won't work!*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  /* Configure the system clock */
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  /* MCU Configuration is now complete. Start writing your code below this line */

  osKernelInit();
  k_mem_init();

  if (ARM_CM_DWT_CTRL != 0)
  { // See if DWT is available
    printf("Using DWT\r\n\r\n");
    ARM_CM_DEMCR |= 1 << 24; // Set bit 24
    ARM_CM_DWT_CYCCNT = 0;
    ARM_CM_DWT_CTRL |= 1 << 0; // Set bit 0
  }
  else
  {
    printf("DWT not available \r\n\r\n");
  }

  int N = 100;
  volatile U32 *p_temp;
  uint32_t timestamps[N + 1];

  // System under test---------------------
  // measure time to allocate N block
  for (int i = 0; i < N; i++)
  {
    timestamps[i] = ARM_CM_DWT_CYCCNT;
    p_temp = (U32 *)k_mem_alloc(4);
  }
  timestamps[N] = ARM_CM_DWT_CYCCNT;
  // print total clock ticks as well as ticks per iteration
  printf("k_mem_alloc time: %lu\r\n", timestamps[N] - timestamps[0]);
  printf("Time per iteration:\r\n");
  for (int i = 0; i < N; i++)
  {
    printf("%u, ", timestamps[i + 1] - timestamps[i]);
  }
  printf("\r\n\r\n");

  // Compiler's version-------------------
  // measure time to allocate N block
  for (int i = 0; i < N; i++)
  {
    timestamps[i] = ARM_CM_DWT_CYCCNT;
    p_temp = (U32 *)malloc(4);
  }
  timestamps[N] = ARM_CM_DWT_CYCCNT;
  // print total clock ticks as well as ticks per iteration
  printf("malloc time: %lu\r\n", timestamps[N] - timestamps[0]);
  printf("Time per iteration:\r\n");
  for (int i = 0; i < N; i++)
  {
    printf("%u, ", timestamps[i + 1] - timestamps[i]);
  }
  printf("\r\n\r\n");

  printf("back to main\r\n");
  while (1)
    ;
}

// LAB 1---------------------------------------------------------------------------------------------------------
// #include "common.h"
// #include "k_task.h"
// #include "k_mem.h"
// #include "main.h"
// #include <stdio.h>
//
// #define EXPECTED_MAX_TASKS 16
// #define TEST_STACK_SIZE 0x200
//
// extern uint32_t _img_end;
//
// int count = 1;
//
// void f_test_task(void *)
//{
//  printf("PASS: kernel kept its own copy of TCB\r\n");
//  while (1); // does not yield
//}
//
// void f_print_fail(void *)
//{
//  printf("FAIL: first task was clobbered\r\n");
//  while (1)
//    ;
//}
//
// void we_do_nuthin(void *){
//	printf("Greetings \r\n");
//	task_t tid = osGetTID();
//	printf("-------------The tid is %d \r\n", tid);
//	osTaskExit();
//}
//
// void f_useless_func(void *){
//	printf("Hi, I am here %d \r\n", count);
//	count++;
//	osYield();
//
//	printf("This is useless fun again!! \r\n");
//	osTaskExit();
//}
//
// void whyyyyyyy(void *){
//	printf("This is the other function %d \r\n", count);
//	count++;
//	osYield();
//
//	printf("Greetings I am back \r\n");
//	osTaskExit();
//}
//
// void make_new_task(void *) {
//	printf("I AM MAKING A NEW TASK RIP: 15 \r\n");
//	count++;
//	//instead of a while loop, keep recreating itself and exiting
//	TCB st_mytask;
//	st_mytask.ptask = &f_useless_func;
//	st_mytask.stack_size = 0x200;
//    int status = osCreateTask(&st_mytask);
//    printf("Status in function is: %d \r\n", status);
//	osTaskExit();
//}
//
// int main(void)
//{
//  /* MCU Configuration: Don't change this or the whole chip won't work!*/
//
//  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
//  HAL_Init();
//  /* Configure the system clock */
//  SystemClock_Config();
//
//  /* Initialize all configured peripherals */
//  MX_GPIO_Init();
//  MX_USART2_UART_Init();
//  /* MCU Configuration is now complete. Start writing your code below this line */
//
//  printf("\n\n NEW TEST!!!!! \r\n");
//
//  osKernelInit();
//
//    TCB st_mytask;
//    st_mytask.stack_size = 0x800;
//
//    printf("Making task 1 \r\n");
//    st_mytask.ptask = &we_do_nuthin;
//    int status = osCreateTask(&st_mytask);
//    printf("Status is: %d \r\n", status);
//
////    printf("End of Image: %x\r\n", &_img_end);
//    printf("Start of heap is: %x\r\n", HEAP_START_ADDR);
//
//    printf("Start of heap is: 0x%08X\r\n", HEAP_START_ADDR);
//    printf("End of heap is:   0x%08X\r\n", HEAP_END_ADDR);
//
//
////    printf("Making task 2 \r\n");
////    st_mytask.ptask = &we_do_nuthin;
////    status = osCreateTask(&st_mytask);
////    printf("Status is: %d \r\n", status);
//
////    printf("Making task 3 \r\n");
////	st_mytask.ptask = &make_new_task;
////	status = osCreateTask(&st_mytask);
////	printf("Status is: %d \r\n", status);
//
////    printf("Making task 4 \r\n");
////    st_mytask.ptask = &we_do_nuthin;
////    status = osCreateTask(&st_mytask);
////    printf("Status is: %d \r\n", status);
////
////    printf("Making task 5 \r\n");
////    st_mytask.ptask = &we_do_nuthin;
////    status = osCreateTask(&st_mytask);
////    printf("Status is: %d \r\n", status);
////
////    printf("Making task 5 \r\n");
////    st_mytask.ptask = &we_do_nuthin;
////    status = osCreateTask(&st_mytask);
////    printf("Status is: %d \r\n", status);
////
////    printf("Making task 6 \r\n");
////    st_mytask.ptask = &we_do_nuthin;
////    status = osCreateTask(&st_mytask);
////    printf("Status is: %d \r\n", status);
////
////    printf("Making task 7 \r\n");
////    st_mytask.ptask = &we_do_nuthin;
////    status = osCreateTask(&st_mytask);
////    printf("Status is: %d \r\n", status);
////
////
//
//
////    for(int i = 1; i < 6; i++) {
////        printf("\nMaking task %d \r\n", i);
////    	st_mytask.ptask = &f_useless_func;
////        status = osCreateTask(&st_mytask);
////        printf("Status for %d main is: %d \r\n", i, status);
////    }
////
////    printf("Making task 7 \r\n");
////	st_mytask.ptask = &make_new_task;
////    status = osCreateTask(&st_mytask);
////    printf("Status in main is: %d \r\n", status);
////
////    printf("Making task 8 \r\n");
////    st_mytask.stack_size = 0x600;
////    st_mytask.ptask = &f_useless_func;
////    status = osCreateTask(&st_mytask);
////    printf("Status in main for 8 is: %d \r\n", status);
//
//    osKernelStart();
//
//
//    while (1);
//}
//
//
//
//
//
//
////
////
////
////
////  TCB mytask = (TCB){
////      .ptask = &f_test_task,         // expect this to go into kernel's copy
////      .stack_size = TEST_STACK_SIZE, // expect this to go into kernel's copy
////      .tid = 0xff,                   // kernel to assign a TID between 1-15
////      .stack_high = 0,               // expect kernel's copy to get an allocated stack address
////  };
////
////  if (osCreateTask(&mytask) != RTX_OK)
////  { // if successful this should have updated the user's copy with the TID assigned
////    printf("FAIL: osCreateTask failed\r\n");
////    return 0;
////  }
////
////  TCB task_readback = (TCB){// create a fresh object to ensure osTaskInfo did something
////                            .ptask = 0,
////                            .stack_size = 0,
////                            .tid = 0xff,
////                            .stack_high = 0};
////
////  if ((mytask.tid >= EXPECTED_MAX_TASKS) || (mytask.tid == 0))
////  { // expect between 1-15
////    printf("FAIL: osCreateTask did not update the input TCB with a valid TID: %d \r\n\r\n", mytask.tid);
////    return 0;
////  }
////  else
////  {
////    printf("PASS: osCreateTask updated the input TCB with a valid TID %u\r\n\r\n", mytask.tid);
////    if (osTaskInfo(mytask.tid, &task_readback) != RTX_OK)
////    {
////      printf("FAIL: osTaskInfo failed\r\n");
////      return 0;
////    }
////  }
////
////  printf("Values retrieved by osTaskInfo:\r\n");
////  printf("ptask=%p\r\n", task_readback.ptask);
////  printf("stack_high=0x%x\r\n", task_readback.stack_high);
////  printf("tid=%u\r\n", task_readback.tid);
////  printf("state=0x%x\r\n", task_readback.state);
////  printf("stack_size=0x%x\r\n", task_readback.stack_size);
////
////  // check population of TCB
////  if (task_readback.tid == mytask.tid && task_readback.stack_high != 0 && task_readback.ptask == &f_test_task && task_readback.stack_size == TEST_STACK_SIZE)
////    printf("PASS: TCB populated correctly\r\n\r\n");
////  else
////    printf("FAIL: TCB not populated correctly\r\n\r\n");
////
////  // create another task, everything the same except task function.
////  // This function should never start if the first task is working (because it doesn't yield)
////  mytask.ptask = &f_print_fail;
////  if (osCreateTask(&mytask) != RTX_OK)
////  {
////    printf("FAIL: osCreateTask failed\r\n");
////    return 0;
////  }
////
////  osKernelStart();
////
////  while (1)
////    ;
////}
////
////
////
////
////
////
////
////
////
////
//
//
//
//
//
//
////
////#include "common.h"
////#include "k_task.h"
////#include "main.h"
////#include <stdio.h>
////
////
////int i_test = 0;
////
////void Task1(void *) {
////	i_test++;
////	printf("i_test is: %d \r\n", i_test);
////	osYield();
////
////	//instead of a while loop, keep recreating itself and exiting
////	TCB st_mytask;
////	st_mytask.ptask = &Task1;
////	st_mytask.stack_size = 0x400;
////	osCreateTask(&st_mytask);
////	osTaskExit();
////}
////
////void Task2(void *) {
////	printf("Starting Task 2 \r\n");
////	while(1){
////		printf("Back to you %d\r\n", i_test);
////		osYield();
////	}
////}
////
////int main(void) {
////  /* MCU Configuration: Don't change this or the whole chip won't work!*/
////
////  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
////  HAL_Init();
////  /* Configure the system clock */
////  SystemClock_Config();
////
////
////  /* Initialize all configured peripherals */
////  MX_GPIO_Init();
////  MX_USART2_UART_Init();
////  /* MCU Configuration is now complete. Start writing your code below this line */
////  printf("\n\nNew test!!! 1\r\n");
////
////  osKernelInit();
////
////  printf("Finished init... \r\n");
////
////  TCB st_mytask;
////  st_mytask.stack_size = 0x400;
////  st_mytask.ptask = &Task1;
////  uint32_t status = osCreateTask(&st_mytask);
////  printf("Status is: %d \r\n", status);
////
////  TCB task_readback = (TCB){// create a fresh object to ensure osTaskInfo did something
////                            .ptask = 0,
////                            .stack_size = 0,
////                            .tid = 0xff,
////                            .stack_high = 0};
////
////  printf("osCreateTask updated the input TCB with a valid TID %u\r\n\r\n", st_mytask.tid);
////
////  osTaskInfo(1, &task_readback);
////  printf("Values retrieved by osTaskInfo:\r\n");
////  printf("ptask=%p\r\n", task_readback.ptask);
////  printf("stack_high=0x%x\r\n", task_readback.stack_high);
////  printf("tid=%u\r\n", task_readback.tid);
////  printf("state=0x%x\r\n", task_readback.state);
////  printf("stack_size=0x%x\r\n", task_readback.stack_size);
////
////
////  st_mytask.ptask = &Task2;
////  osCreateTask(&st_mytask);
////
////  printf("osCreateTask updated the input TCB with a valid TID %u\r\n\r\n", st_mytask.tid);
////
////  osTaskInfo(1, &task_readback);
////  printf("Values retrieved by osTaskInfo:\r\n");
////  printf("ptask=%p\r\n", task_readback.ptask);
////  printf("stack_high=0x%x\r\n", task_readback.stack_high);
////  printf("tid=%u\r\n", task_readback.tid);
////  printf("state=0x%x\r\n", task_readback.state);
////  printf("stack_size=0x%x\r\n", task_readback.stack_size);
////
////
////  osKernelStart();
////
////
////
////  while (1);
////}
