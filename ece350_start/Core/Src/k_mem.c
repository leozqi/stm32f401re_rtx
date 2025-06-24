#include "k_mem.h"
#include "common.h"

// Use k_mem_init to initialize
uint32_t g_heap_end = 0;
uint32_t g_heap_start = 0;

static mem_state_t gMemState = MEM_UNINITIALIZED;
MEMCB *free_list_h = NULL;

int k_mem_init(void)
{
  g_heap_start = (uint32_t)(&_img_end) + 0x200; // some groups add an offset just in case ;)
  g_heap_end = (uint32_t)(&_estack) - (uint32_t)(&_Min_Stack_Size);

  gMemState = MEM_INITIALIZED;

  // Initialize freelist:
  MEMCB *initial_block = (MEMCB *)g_heap_start;
  initial_block->allocated = 0;
  initial_block->memory_size = g_heap_end - g_heap_start - sizeof(MEMCB);
  initial_block->tid = 0;
  initial_block->next = NULL;
  free_list_h = initial_block;

  // rest of our stuff
  return 0;
}

void *freelist_pop(size_t size, MEMCB *free_block, MEMCB *prev_block)
{
  if (free_block->memory_size < size + sizeof(MEMCB)) // if remaining memory is not large enough to hold the metadata, just give the
  {
    // Update freeblock metadata
    free_block->allocated = 1;
    free_block->memory_size = size;
    free_block->next = NULL; // just in case...
    free_block->tid = current_task->tid;

    if (prev_block != NULL)
      prev_block->next = free_block->next;
    else
      free_list_h = free_block->next;
  }
  else
  {
    MEMCB *leftover_block = (char *)free_block + sizeof(MEMCB) + size; // split free_block into 2
    // Metadata for leftover data
    leftover_block->allocated = 0;
    leftover_block->memory_size = free_block->memory_size - size - sizeof(MEMCB);
    leftover_block->next = free_block->next;
    leftover_block->tid = 0;

    // Update freeblock metadata
    free_block->allocated = 1;
    free_block->memory_size = size;
    free_block->next = NULL; // just in case...
    free_block->tid = current_task->tid;

    // Update previous block's metadata (if applicable)
    if (prev_block != NULL)
    {
      prev_block->next = leftover_block;
    }
    else
    { // the freeblock is at the head of the freelist
      free_list_h = leftover_block;
    }
  }
  return free_block;
}

/**
 * @brief Parse the freelist to get the next free block using First-Fit allocation.
 * @param size Size of memory to allocate
 * @return A pointer to the free block of memory (not including metadata) if found, NULL otherwise.
 */
void *freelist_parse(size_t size)
{
  // Find memory by starting at beginning of free_list and finding next free block
  MEMCB *current_block = free_list_h;
  MEMCB *prev_block = NULL;

  while (current_block != NULL)
  {
    if (size <= current_block->memory_size)
    {
      current_block = freelist_pop(size, current_block, prev_block);
      return current_block;
    }

    prev_block = current_block;
    current_block = current_block->next;
  }

  return NULL; // returns pointer to next free block of memory (or NULL if not available)
}

/**
 * @brief Gets the next free block in the freelist
 * @param size Size of memory to allocate
 * @return A pointer to the free block of memory (not including metadata) if found, NULL otherwise.
 */
void *k_mem_alloc(size_t size)
{
  void *ptr = NULL;

  if (size <= 0 || gMemState != MEM_INITIALIZED) // Maybe add check to see if kernel is init?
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

  return ptr;
}

/**
 *
 */
void *__k_mem_alloc(size_t size)
{
  task_t tid = (current_task) ? current_task->tid : 0; // if no current tasks, use tid = 0 (assign memory to kernel)

  size = (size % 4 == 0) ? size : size + (4 - (size % 4)); // pad the size to make it multiple of 4 bytes
  void *mem_block = freelist_parse(size);

  if (!mem_block) // No space available in freelist
  {
    return NULL;
  }

  return ((char *)mem_block + sizeof(MEMCB));
}


int k_mem_count_extfrag(size_t size){
  if(gMemState !=MEM_INITIALIZED||size ==0)return 0;

  int count = 0;
  MEMCB *curr = free_list_h;

  while(curr!=NULL){
    if(!curr->allocated && (curr->memory_size + sizeof(MEMCB))<size){
      count++;
    }
    curr = curr->next;
  }

  return count;
}

