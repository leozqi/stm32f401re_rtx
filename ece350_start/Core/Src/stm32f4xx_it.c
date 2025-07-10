/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    stm32f4xx_it.c
 * @brief   Interrupt Service Routines.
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
#include "stm32f4xx_it.h"
#include <stdio.h>
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/

/* USER CODE BEGIN EV */
int g_system_time = 0;
/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
 * @brief This function handles Non maskable interrupt.
 */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
  while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
 * @brief This function handles Hard fault interrupt.
 */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
 * @brief This function handles Memory management fault.
 */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
 * @brief This function handles Pre-fetch fault, memory access fault.
 */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
 * @brief This function handles Undefined instruction or illegal state.
 */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
 * @brief This function handles System service call via SWI instruction.
 */
__attribute__((naked)) void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */
  __asm(
      ".global SVC_Handler_Main\n"
      "TST lr, #4\n"
      "ITE EQ\n"
      "MRSEQ r0, MSP\n" // if 0, stacking used MSP, copy to R0
      "MRSNE r0, PSP\n" // if 1, stacking used PSP, copy to R0
      "B SVC_Handler_Main\n");
  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
 * @brief This function handles Debug monitor.
 */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/*
  // Load the stack pointer

  __asm volatile(
    "LDR r0, %0\n"           // Load stack pointer into r0
    "LDMIA r0!, {r4-r11}\n"  // Load r4-r11 from stack
    "MSR PSP, r0\n"          // Set PSP to new stack pointer
    "MOV r1, #0x2\n"         // Load 2 into r1 (switch to unprivileged thread mode, PSP)
    "MSR CONTROL, r1\n"      // Set CONTROL register
    "ISB\n"                  // Instruction barrier after changing CONTROL
    "MOV lr, #0xFFFFFFFD\n"  // Set up LR for return to Thread mode using PSP
    "BX lr\n"                // Return
    : // No outputs
    : "m" (current_task->psp) // Input: stack pointer
    : "r0", "r1" // Clobbers
  );
}
*/

/*
  // 1. The currently running task's context is saved onto that task's TCB.

  // Get PSP which points to the auto-stacked registers
  __asm volatile(
    "MRS r0, PSP\n"
    "STMDB r0!, {r4-r11}\n"
    "MOV %0, r0\n"
    : "=r" (current_task->psp)
  );

  // 2. The scheduler is run and the next task is selected
  current_task->state = READY;

  // TODO: Implement a real scheduler to select next task
  uint8_t found_ready = 0;
  for (int i = 0; i < MAX_TASKS; ++i) {
    if (i == current_task->tid) {
      continue;
    }

    if (tasks[i].state == READY) {
      // 3. That thread's context is loaded from that task's stack
      // 4. The CPU resumes execution of the next task
      start_user_task(i);
      found_ready = 1;
      break;
    }
  }
  if (!found_ready) {
    start_user_task(current_task->tid);
  }
}



/**
  * @brief This function handles Pendable request for system service.
  */
__attribute__((naked)) void PendSV_Handler(void)
{
  __asm volatile(
      // 1. Save current context
      "MRS r0, PSP\n"           // Get current PSP
      "STMDB r0!, {r4-r11}\n"   // Save registers r4-r11
      "LDR r1, =current_task\n" // Get address of current_task pointer
      "LDR r2, [r1]\n"          // Get current TCB address
      "STR r0, [r2, #16]\n"     // Store PSP at offset 16 (psp field)

      // 2. Load next context
      "LDR r1, =next_task\n"    // Get address of next_task pointer
      "LDR r2, [r1]\n"          // Get next TCB address
      "LDR r1, =current_task\n" // Get address of current_task pointer again
      "STR r2, [r1]\n"          // Set current_task = next_task

      // 3. Restore registers for next task
      "LDR r0, [r2, #16]\n"   // Load next task's PSP
      "LDMIA r0!, {r4-r11}\n" // Restore r4-r11
      "MSR PSP, r0\n"         // Set PSP to point to exception frame

      // 4. Set up for unprivileged thread mode
      "MOV r0, #0x2\n"    // Switch to unprivileged Thread mode, PSP
      "MSR CONTROL, r0\n" // Update CONTROL register
      "ISB\n"             // Instruction barrier
      "BX lr\n"           // Return to next task
  );
}

/**
 * @brief This function handles System tick timer.
 */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */
  g_system_time++; // incrememt the global timer

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f4xx.s).                    */
/******************************************************************************/

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
