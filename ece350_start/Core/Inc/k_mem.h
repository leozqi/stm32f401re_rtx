/*
 * k_mem.h
 *
 *  Created on: Jan 5, 2024
 *      Author: nexususer
 *
 *      NOTE: any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */

#ifndef INC_K_MEM_H_
#define INC_K_MEM_H_

#include <stdint.h>
#include <common.h>

/*** LINKER SCRIPT ***/
extern uint32_t _img_end; // Lowest address of dynamic memory
extern uint32_t _estack;
extern uint32_t _Min_Stack_Size; // Minimum stack size for the kernel

#define HEAP_START_ADDR 0x20008368
#define HEAP_END_ADDR ((uintptr_t)&_estack - MAX_STACK_SIZE)

/*** Freelist Definition ***/
extern MEMCB *free_list_h;

/*** API ***/
int k_mem_init(void); // Initialize
void *k_mem_alloc(size_t size);
int k_mem_dealloc(void *ptr);
int k_mem_count_extfrag(size_t size);

void *__k_mem_alloc(size_t size, task_t tid);
int __k_mem_dealloc(void *ptr);

#endif /* INC_K_MEM_H_ */
