/*
 * common.h
 *
 *  Created on: Jan 5, 2024
 *      Author: nexususer
 *
 *      NOTE: If you feel that there are common
 *      C functions corresponding to this
 *      header, then any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */

#ifndef INC_COMMON_H_
#define INC_COMMON_H_

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "stm32f4xx.h"

//#define DEBUG 1

#define TID_NULL 0              // predefined Task ID for the NULL task
#define MAX_TASKS 16            // maximum number of tasks in the system

#define STACK_SIZE 0x200        // min. size of each task's stack
#define KERNEL_STACK_SIZE 0x200 // min. size of the kernel's stack
#define RTX_OK 0
#define RTX_ERR -1

#define MAX_STACK_SIZE 0x4000

/***** ADDRESSES *****/
#define SDRAM_START_ADDR 0x20000000
#define SDRAM_END_ADDR 0x3FFFFFFF

/* See RM for flash module organization */
#define FLASH_START_ADDR 0x08000000
#define FLASH_END_ADDR 0x0807FFFF

/**** GLOBAL MACROS *****/
#define STOP_CPU __asm volatile("BKPT #0\n")

#define WAIT()    \
    do            \
    {             \
        while (1) \
            ;     \
    } while (0)

/**
 * As current_task and next_task can be R/W by PendSV and osYield, disable
 * PendSV temporarily to prevent race conditions from the handler interrupting
 * osYield. Methods provided by ARM CMSIS.
 */
#define ENTER_CRITICAL_PENDSV() NVIC_DisableIRQ(PendSV_IRQn)
#define EXIT_CRITICAL_PENDSV() NVIC_EnableIRQ(PendSV_IRQn)

#define ENTER_CRITICAL_SYSTICK() NVIC_DisableIRQ(SysTick_IRQn)
#define EXIT_CRITICAL_SYSTICK() NVIC_EnableIRQ(SysTick_IRQn)

#define TRUE 1
#define FALSE 0

/* "Can we have memset" "We have memset at home" */
#define ZEROED 0

/* Colorful logging is fun */
#define KNRM "\x1B[0m" // For restoring normal color
#define KRED "\x1B[31m"
#define KYEL "\x1B[33m"
#define KBLU "\x1B[34m"
#define KMAG "\x1B[35m"

#define LOG_INFO(fmt, ...) printf(KBLU "[INFO] " fmt KNRM "\r\n", ##__VA_ARGS__)
#define LOG_INFO2(fmt, ...) printf(KMAG "[INFO] " fmt KNRM "\r\n", ##__VA_ARGS__)
#define LOG_WARN(fmt, ...) printf(KYEL "[WARN] " fmt KNRM "\r\n", ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) printf(KRED "[ERROR] " fmt KNRM "\r\n", ##__VA_ARGS__)
#define LOGGER_RESET printf(KNRM);

/**** TYPES ****/
enum task_state {
  DORMANT = 0, READY, RUNNING, SLEEPING = 3
};

typedef enum {
  KERNEL_UNINITIALIZED, KERNEL_INITIALIZED, KERNEL_RUNNING
} kernel_state_t;

typedef enum {
  MEM_UNINITIALIZED, MEM_INITIALIZED
} mem_state_t;

typedef unsigned int U32;
typedef unsigned short U16;
typedef char U8;
typedef unsigned int task_t;

typedef struct task_control_block {
  void (*ptask)(void *args); // entry address
  U32 stack_high;            // starting address of stack
  task_t tid;                // task ID
  U8 state;                  // task's state
  U16 stack_size;            // Must be a multiple of 8
  // your own fields at the end
  U32 psp;
  U32 deadline_initial;
  U32 deadline_abs;
  U32 deadline_wakeup;
} TCB;

typedef struct memory_control_block {
  task_t tid;      // task ID
  U16 memory_size; // Must be a multiple of 8
  char allocated;
  U8 _padding; // Ensure members after are aligned to 4 bytes. Do not use!
  U32 magic;   // Access this and check against MAGIC to ensure pointer is valid
  struct memory_control_block *next;
} MEMCB;

#define MEMCB_SIZE sizeof(MEMCB)
#define MAGIC 0xDEADFACE

extern TCB *g_current_task;
extern TCB *g_next_task;
extern uint32_t g_system_time;
extern kernel_state_t gKernelState;

#endif /* INC_COMMON_H_ */

