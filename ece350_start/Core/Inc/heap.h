/*
 * heap.h
 *
 *  Created on: Jul 20, 2025
 *      Author: lzqi@uwaterloo.ca
 */

#ifndef INC_HEAP_H_
#define INC_HEAP_H_

#include <stdbool.h>

static inline void swap(TCB **heap, uint32_t a, uint32_t b)
{
  TCB *swp = heap[a];
  heap[a] = heap[b];
  heap[b] = swp;
}


void heap_insert(TCB **heap, U32 *p_size, TCB *task, bool(*comp)(TCB *, TCB *))
{
  heap[++(*p_size)] = task;

  // Swim
  for (U32 k = (*p_size); k > 1 && comp(heap[k/2], heap[k]); k = k/2) {
    swap(heap, k/2, k);
  }
}


TCB *heap_pop(TCB **heap, U32 *p_size, bool(*comp)(TCB *, TCB *))
{
  if (*p_size == 0) {
    return NULL;
  }

  TCB *top = heap[1];
  swap(heap, 1, (*p_size)--);
  heap[(*p_size) + 1] = NULL;

  // Sink
  for (U32 k = 1; 2*k <= (*p_size);) {
    U32 j = 2*k;
    if (j < *p_size && comp(heap[j], heap[j+1])) {
      j++;
    }
    if (!comp(heap[k], heap[j])) {
      break;
    }
    swap(heap, k, j);
    k = j;
  }

  return top;
}


#endif /* INC_HEAP_H_ */
