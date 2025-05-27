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
#include "common.h"

void print_continuously(void* args)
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
  osKernelInit();
  TCB task1;
  task1.ptask = (void (*)(void *))print_continuously;
  osCreateTask(&task1);
  osKernelStart();

  while (1)
  {
    /* USER CODE END WHILE */
    /* USER CODE BEGIN 3 */
    stop_cpu;
  }
  /* USER CODE END 3 */
}

