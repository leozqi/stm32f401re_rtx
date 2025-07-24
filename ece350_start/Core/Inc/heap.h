/*
 * heap.h
 *
 *  Created on: Jul 20, 2025
 *      Author: lzqi@uwaterloo.ca
 *
 *  Heap to implement priority queues for tasks based on:
 *    1. Absolute deadline: ready_queue
 *    2. Wake-up deadline: sleeping
 *
 *  Implementation is the same algorithm presented in
 *  _Algorithms_ (Sedgewick, 4th Edition) originally in the
 *  Java programming language.
 */

#ifndef INC_HEAP_H_
#define INC_HEAP_H_

#include <stdbool.h>
#include "common.h"


extern TCB *ready[MAX_TASKS+1];
extern U32 rq_size;

void ready_queue_insert(TCB *task);
TCB *ready_queue_pop();
void ready_queue_swim(U32 index);
void ready_queue_sink(U32 index);


extern TCB *sleeping[MAX_TASKS+1];
extern U32 sleep_size;

void sleeping_insert(TCB *task);
TCB *sleeping_pop();
int find_task_index(TCB* task);


#endif /* INC_HEAP_H_ */
