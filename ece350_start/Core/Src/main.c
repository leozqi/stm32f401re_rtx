#include "main.h"
#include <stdio.h>
#include "common.h"
#include "k_task.h"
#include "k_mem.h"

#define PUBLIC_TEST_CASE_3

#ifdef PUBLIC_TEST_CASE_3


void Task3(void *) {
  printf("third\r\n");
  while(1);
}

void Task2(void *) {
  printf("second\r\n");
  TCB st_mytask;
  st_mytask.ptask = &Task3;
  osCreateDeadlineTask(3, &st_mytask);
  while(1);
}




void Task1(void *) {
  printf("first\r\n");
  TCB st_mytask;
  st_mytask.ptask = &Task2;
  osCreateDeadlineTask(2, &st_mytask);
  while(1);
}


int main(void)
{
  /* MCU Configuration: Don't change this or the whole chip won't work!*/
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART2_UART_Init();

  /* MCU Configuration is now complete. User code below. */
  osKernelInit();
  k_mem_init();

  TCB st_mytask;
    st_mytask.stack_size = STACK_SIZE;
    st_mytask.ptask = &Task1;
    osCreateDeadlineTask(1, &st_mytask);

  osKernelStart();
  while (1);
}

#endif

#ifdef PUBLIC_TEST_CASE_2

int i_test = 0;

int i_test2 = 0;


void TaskA(void *) {
   while(1){
      printf("%d, %d\r\n", i_test, i_test2);
      osPeriodYield();
   }
}

void TaskB(void *) {
   while(1){
      i_test = i_test + 1;
      osPeriodYield();
   }
}

void TaskC(void *) {
   while(1){
      i_test2 = i_test2 + 1;
      osPeriodYield();
   }
}

int main(void)
{
  /* MCU Configuration: Don't change this or the whole chip won't work!*/
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART2_UART_Init();

  /* MCU Configuration is now complete. User code below. */
  osKernelInit();
  k_mem_init();

  TCB st_mytask;
  st_mytask.stack_size = STACK_SIZE;
  st_mytask.ptask = &TaskA;
  osCreateDeadlineTask(4, &st_mytask);

  st_mytask.ptask = &TaskB;
  osCreateDeadlineTask(4, &st_mytask);

  st_mytask.ptask = &TaskC;
  osCreateDeadlineTask(12, &st_mytask);

  osKernelStart();
  while (1);
}
#endif


#ifdef PUBLIC_TEST_CASE_1

void Task1(void *) {
  while(1){
     printf("1\r\n");
     for (int i_cnt = 0; i_cnt < 5000; i_cnt++);
     osYield();
   }
}


void Task2(void *) {
  while(1) {
     printf("2\r\n");
     for (int i_cnt = 0; i_cnt < 5000; i_cnt++);
     osYield();
  }
}


void Task3(void *) {
   while(1) {
     printf("3\r\n");
     for (int i_cnt = 0; i_cnt < 5000; i_cnt++);
     osYield();
   }
}

int main(void)
{
  /* MCU Configuration: Don't change this or the whole chip won't work!*/
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART2_UART_Init();

  /* MCU Configuration is now complete. User code below. */
  osKernelInit();
  k_mem_init();

  TCB st_mytask;
    st_mytask.stack_size = STACK_SIZE;
    st_mytask.ptask = &Task1;
    osCreateTask(&st_mytask);

    st_mytask.ptask = &Task2;
    osCreateTask(&st_mytask);

    st_mytask.ptask = &Task3;
    osCreateTask(&st_mytask);

  osKernelStart();
  while (1);
}

#endif

