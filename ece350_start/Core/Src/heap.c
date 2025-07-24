#include "heap.h"

static inline void swap(TCB **heap, uint32_t a, uint32_t b)
{
  TCB *swp = heap[a];
  heap[a] = heap[b];
  heap[b] = swp;
}

static inline void heap_swim(TCB** heap, U32 index, bool (*comp)(TCB*, TCB*)) {
  for (U32 k = index; k > 1 && comp(heap[k / 2], heap[k]); k /= 2) {
    swap(heap, k / 2, k);
  }
}

static inline void heap_sink(TCB** heap, U32 size, U32 index, bool (*comp)(TCB*, TCB*))
{
  for (U32 k = index; 2 * k <= size;) {
    U32 j = 2 * k;
    if (j < size && comp(heap[j], heap[j + 1])) {
      j++;
    }
    if (!comp(heap[k], heap[j])) {
      break;
    }
    swap(heap, k, j);
    k = j;
  }
}

static inline void heap_insert(TCB **heap, U32 *p_size, TCB *task, bool (*comp)(TCB *, TCB *))
{
  heap[++(*p_size)] = task;

  // Swim
  heap_swim(heap, *p_size, comp);
}

static inline TCB *heap_pop(TCB **heap, U32 *p_size, bool (*comp)(TCB *, TCB *))
{
  if (*p_size == 0)
  {
    return NULL;
  }

  TCB *top = heap[1];
  swap(heap, 1, (*p_size)--);
  heap[(*p_size) + 1] = NULL;

  // Sink
  heap_sink(heap, *p_size, 1, comp);

  return top;
}

/**
 * Ready queue implementation using heap.
 * Minimum deadline is on top.
 */

TCB *ready[MAX_TASKS + 1]; // index 0 unused.
U32 rq_size = 0;

static inline bool longer_deadline(TCB *a, TCB *b)
{
  if (a->deadline_abs == b->deadline_abs)
  {
    return (a->tid > b->tid);
  }
  return (a->deadline_abs > b->deadline_abs);
}

void ready_queue_insert(TCB *task)
{
  heap_insert(ready, &rq_size, task, &longer_deadline);
}

TCB *ready_queue_pop()
{
  return heap_pop(ready, &rq_size, &longer_deadline);
}

void ready_queue_swim(U32 index)
{
  heap_swim(ready, index, &longer_deadline);
}

void ready_queue_sink(U32 index)
{
  heap_sink(ready, rq_size, index, &longer_deadline);
}

/**
 * Sleep queue implementation using heap.
 * Almost awake is on top.
 */
TCB *sleeping[MAX_TASKS + 1];
U32 sleep_size = 0;

static inline bool longer_sleep(TCB *a, TCB *b)
{
  if (a->deadline_wakeup == b->deadline_wakeup)
  {
    return (a->tid > b->tid);
  }
  return (a->deadline_wakeup > b->deadline_wakeup);
}

void sleeping_insert(TCB *task)
{
  heap_insert(sleeping, &sleep_size, task, &longer_sleep);
}

TCB *sleeping_pop()
{
  return heap_pop(sleeping, &sleep_size, &longer_sleep);
}

int find_task_index(TCB* task) {
  for (U32 i = 1; i <= rq_size; i++) {
    if (ready[i]->tid == task->tid) {
      return i;
    }
  }

  return RTX_ERR;
}