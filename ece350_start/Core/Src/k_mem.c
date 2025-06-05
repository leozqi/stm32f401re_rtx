#include "k_mem.h"
#include "common.h"

// Use k_mem_init to initialize
uint32_t g_heap_end = 0;
uint32_t g_heap_start = 0;

static mem_state_t gMemState = MEM_UNINITIALIZED;

int k_mem_init(void)
{
  g_heap_start = (uint32_t)(&_img_end) + 0x200; // some groups add an offset just in case ;)
  g_heap_end = (uint32_t)(&_estack) - (uint32_t)(&_Min_Stack_Size);

  // set memory_initialized flag to MEMORY_INITIALIZED

  // rest of our stuff
  return 0;
}

void *find_free_mem(size_t size)
{
  // Find memory by starting at beginning of free_list and finding next free block

  return NULL; // returns pointer to next free block of memory (or NULL if not available)
}

/**
 *
 */
void *k_mem_alloc(size_t size)
{
  void *ptr = NULL;

  if (size == 0 || gMemState != MEM_INITIALIZED) // Maybe add check to see if kernel is init?
  {
    return ptr;
  }

  // Call SVC #6
  __asm volatile(
      "MOV r0, %1\n" // size
      "SVC #1\n"
      "MOV %0, r0\n" // ptr
      : "=r"(ptr)
      : "r"(size)
      : "r0");
}

/**
 *
 */
void *__k_mem_alloc(size_t size)
{
  task_t tid = (current_task) ? current_task->tid : 0; // if no current tasks, use tid = 0 (assign memory to kernel)

  size = (size % 4 == 0) ? size : size + (4 - (size % 4)); // pad the size to make it multiple of 4 bytes
  void *mem_block = find_free_mem(size);

  if (!mem_block) // No new memory found
  {
    return alloc_mem;
  }

  // UPDATE WITH PROPER MEMORY STRUCTURE
  // Make the new memory block + metadata
  new_mem = (mem_block *)new_mem;

  new_mem->tid = tid;
  new_mem->size = size;
  new_mem->allocated = 1;
  new_mem->ptr = new_mem + 4 + 4; // size of task_t and size_t is 4

  return new_mem->ptr
}
