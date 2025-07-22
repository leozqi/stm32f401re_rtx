/*
 * heap.h
 *
 *  Created on: Jul 20, 2025
 *      Author: lzqi@uwaterloo.ca
 */

#ifndef INC_HEAP_H_
#define INC_HEAP_H_

#include <stdbool.h>
#include "common.h"


extern TCB *ready[MAX_TASKS+1];
extern U32 rq_size;

void ready_queue_insert(TCB *task);
TCB *ready_queue_pop();


extern TCB *sleeping[MAX_TASKS+1];
extern U32 sleep_size;

void sleeping_insert(TCB *task);
TCB *sleeping_pop();


#endif /* INC_HEAP_H_ */
