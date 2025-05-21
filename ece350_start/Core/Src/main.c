/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdio.h>

#define THREAD_STACK_SIZE 256
static uint32_t thread_stack[THREAD_STACK_SIZE];
uint32_t *stackptr;


void print_continuously(void)
{
    volatile uint32_t counter = 0;
    while (1) {
        printf("Thread! %lu\r\n", counter++);

        if (counter >= (uint32_t)10000) {
        	counter = 0;
        }
    }
}

/**
  * @brief  The application entry point.
  * @retval int
  */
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

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t* MSP_INIT_VAL = *(uint32_t**)0x0;

  printf("MSP Init is: %p\r\n", MSP_INIT_VAL);

  stackptr = thread_stack + THREAD_STACK_SIZE;

  *(--stackptr) = 1 << 24; // This is xPSR, should be Thumb mode
  *(--stackptr) = (uint32_t)print_continuously; // Set PC to our func

  for (int i=0; i < 14; i++) {
    *(--stackptr) = 0xA;
  }

  __asm("SVC #17");

  while (1)
  {

    /* USER CODE END WHILE */
    /* USER CODE BEGIN 3 */
//	  printf("Hello! %d!\r\n", k);
  }
  /* USER CODE END 3 */
}

