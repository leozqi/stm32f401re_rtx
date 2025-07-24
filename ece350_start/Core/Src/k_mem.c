#include "k_mem.h"
#include "common.h"

#define DEBUG_MEM FALSE

// Use k_mem_init to initialize
uint32_t g_heap_end = 0;
uint32_t g_heap_start = 0;

static mem_state_t gMemState = MEM_UNINITIALIZED;
MEMCB *free_list_h = NULL;

int k_mem_init(void)
{
  if (gKernelState != KERNEL_INITIALIZED)
  {
    return RTX_ERR; // From lab manual
  }

  g_heap_start = (uint32_t)(&_img_end); // some groups add an offset just in case ;)
  g_heap_end = (uint32_t)(&_estack) - (uint32_t)(&_Min_Stack_Size);

#ifdef KDEBUG
  printf("k_mem_init:\tg_heap_start %#010lx\r\n", g_heap_start);
  printf("k_mem_init:\tg_heap_end %#010lx\r\n", g_heap_end);
#endif

  gMemState = MEM_INITIALIZED;

  // Initialize freelist:
  MEMCB *initial_block = (MEMCB *)g_heap_start;
  initial_block->allocated = 0;
  initial_block->memory_size = g_heap_end - g_heap_start - MEMCB_SIZE;
  initial_block->tid = 0;
  initial_block->magic = MAGIC;
  initial_block->next = NULL;
  free_list_h = initial_block;

  // rest of our stuff
  return 0;
}

void *freelist_pop(size_t size, MEMCB *free_block, MEMCB *prev_block, task_t tid)
{
  if (free_block->memory_size < size + MEMCB_SIZE) // if remaining memory is not large enough to hold metadata (for another split), just give the entire block
  {
    if (prev_block != NULL)
    {
      prev_block->next = free_block->next;
    }
    else
    {
      free_list_h = free_block->next;
    }
    // Update freeblock metadata
    free_block->allocated = TRUE;
    // free_block->memory_size = size; // use the block's initial memory size instead of requested size
    free_block->magic = MAGIC;
    free_block->next = NULL; // just in case...
    free_block->tid = g_current_task->tid;
  }
  else
  {
    if (prev_block)
    {
      prev_block->next = free_block->next;
    }
    else
    {
      free_list_h = free_block->next;
    }

    MEMCB *leftover_block = (MEMCB *)((char *)free_block + MEMCB_SIZE + size); // split free_block into 2
    // Metadata for leftover data
    leftover_block->allocated = FALSE;
    leftover_block->memory_size = free_block->memory_size - size - MEMCB_SIZE;
    leftover_block->magic = MAGIC;
    leftover_block->next = NULL;
    leftover_block->tid = 0;

    // Update allocated block metadata
    free_block->allocated = TRUE;
    free_block->memory_size = size;
    free_block->magic = MAGIC;
    free_block->next = NULL; // just in case...
    free_block->tid = tid;

    // Insert leftover into freelist in addr order
    MEMCB *prev_block = NULL;
    MEMCB *curr_block = free_list_h;

    while ((curr_block != NULL) && (curr_block < leftover_block))
    {
      prev_block = curr_block;
      curr_block = curr_block->next;
    }

    leftover_block->next = curr_block;

    if (prev_block != NULL)
    {
      prev_block->next = leftover_block;
    }
    else
    {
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
void *freelist_parse(size_t size, task_t tid)
{
  // Find memory by starting at beginning of free_list and finding next free block
  MEMCB *current_block = free_list_h;
  MEMCB *prev_block = NULL;

  while (current_block != NULL)
  {
    if (size <= current_block->memory_size)
    {
      current_block = freelist_pop(size, current_block, prev_block, tid);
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
      "MOV r1, %2\n"
      "SVC #6\n"
      "MOV %0, r0\n" // ptr
      : "=r"(ptr)
      : "r"(size), "r"(g_current_task->tid)
      : "r0", "r1");

  return ptr;
}

#if DEBUG_MEM
void dump_freelist(void)
{
  LOGGER_RESET;

  MEMCB *curr = free_list_h;
  uint16_t i = 0;

  LOG_INFO("FREE LIST");

  while (curr)
  {
    LOG_INFO2("\t BLK_%d addr=%p, size=%u, next=%p", ++i, curr, curr->memory_size, curr->next);

    curr = curr->next;
  }
}
#endif

/**
 *
 */
void *__k_mem_alloc(size_t size, task_t tid)
{
#if DEBUG_MEM
  dump_freelist();
#endif

  size = (size % 4 == 0) ? size : size + (4 - (size % 4)); // pad the size to make it multiple of 4 bytes

  void *mem_block = freelist_parse(size, tid);

  if (!mem_block) // No space available in freelist
  {
    return NULL;
  }

  return ((char *)mem_block + MEMCB_SIZE);
}

/**
 * @brief Find "neighbors" in the free list for a given address.
 *        Addresses found are not necessarily immediately adjacent to the target!
 * @param addr Address of the block we want to find neighbors for.
 * @param start_addr Pointer to an address of previous neighbor if it exists, else NULL.
 * @param end_addr Pointer to an address of the next neighbor if it exists, else NULL.
 */
void find_neighbors(MEMCB *addr, MEMCB **start_addr, MEMCB **end_addr)
{
  MEMCB *curr = free_list_h;
  MEMCB *prev = NULL;

  while ((curr != NULL) && ((uint32_t)curr < (uint32_t)addr))
  {
    prev = curr;
    curr = curr->next;
  }

  *start_addr = prev;
  *end_addr = curr;
}

int __k_mem_dealloc(void *ptr)
{
#if DEBUG_MEM
  dump_freelist();
#endif

  int ret = RTX_ERR;

  // Both ptr and metadata must be in our heap range
  if ((uint32_t)ptr < HEAP_START_ADDR || (uint32_t)ptr > HEAP_END_ADDR)
  {
    printf("Not in range \r\n");
    return ret;
  }

  uint32_t target_addr = (uint32_t)ptr - MEMCB_SIZE;
  if (target_addr < HEAP_START_ADDR || target_addr > HEAP_END_ADDR)
  {
    printf("Not in range \r\n");
    return ret;
  }

  MEMCB *target = (MEMCB *)target_addr;

  // Check that the block is where we expect
  if (target->magic != MAGIC)
  {
    printf("Invalid magic\r\n");
    return ret;
  }

  // Check that we don't do a double free
  if (target->allocated == FALSE)
  {
    printf("Not allocated \r\n");
    return ret;
  }

  // Check that current task is owner
  if (g_current_task && target->tid != g_current_task->tid)
  {
    printf("You are not the owner!!! MEM belongs to: %d, task is %d\r\n", target->tid, g_current_task->tid);
    return ret;
  }

  target->allocated = FALSE;
  target->next = NULL;

  MEMCB *prev_free = NULL;
  MEMCB *next_free = NULL;

  find_neighbors(target, &prev_free, &next_free);

  // Coalesce depending on adjacent blocks
  uint8_t prev_adj = (prev_free != NULL) &&
                     ((uint8_t *)prev_free + MEMCB_SIZE + prev_free->memory_size == (uint8_t *)target);
  uint8_t next_adj = (next_free != NULL) &&
                     ((uint8_t *)target + MEMCB_SIZE + target->memory_size == (uint8_t *)next_free);

  if (prev_adj && next_adj)
  {
    prev_free->memory_size += MEMCB_SIZE + target->memory_size + MEMCB_SIZE + next_free->memory_size;
    prev_free->next = next_free->next;
    target->magic = ZEROED;
    next_free->magic = ZEROED;
  }
  else if (prev_adj && !next_adj)
  {
    prev_free->memory_size += MEMCB_SIZE + target->memory_size;
    prev_free->next = next_free;
    target->magic = ZEROED;
  }
  else if (!prev_adj && next_adj)
  {
    target->memory_size += MEMCB_SIZE + next_free->memory_size;
    target->next = next_free->next;
    next_free->magic = ZEROED;

    // Set head if needed
    if (prev_free != NULL)
    {
      prev_free->next = target;
    }
    else
    {
      free_list_h = target;
    }
  }
  else
  { // Neither are adjacent, we can only insert
    MEMCB **curr = &free_list_h;
    while (*curr != NULL && (uint32_t)(*curr) < (uint32_t)target)
    {
      curr = &(*curr)->next;
    }

    target->next = *curr;
    *curr = target;
  }

  ret = RTX_OK;
  return ret;
}

/**
 * @brief
 * This function frees the memory pointed to by ptr as long as the currently running task
 * is the owner of that block. This function also needs to check that ptr is valid before
 * attempting to free the memory, i.e. it has not been freed already, and the pointer is
 * at the start of the usable memory.
 *
 * A pointer to somewhere in the middle of an allocated block is not valid. If ptr is NULL,
 * no action is performed and returns RTX_OK. If the newly freed memory region is adjacent
 * to other free memory regions, they have to be merged immediately and the combined
 * region is re-integrated into the free list.
 *
 * This function does not clear the content of the newly freed region.

 * @param ptr A pointer pointing to the start of an allocated block of memory.
 * @returns RTX_OK on successful deallocation, else RTX_ERR.
 */
int k_mem_dealloc(void *ptr)
{
  int ret = RTX_ERR;

  if (gMemState != MEM_INITIALIZED)
  {
    return ret;
  }

  if (ptr == NULL)
  {
    ret = RTX_OK;
    return ret;
  }

  // Call SVC #7
  __asm volatile(
      "MOV r0, %1\n"
      "SVC #7\n"
      "MOV %0, r0\n"
      : "=r"(ret)
      : "r"(ptr)
      : "r0");

  return ret;
}

int __k_mem_count_extfrag(size_t size)
{
  int count = 0;
  MEMCB *curr = free_list_h;

  while (curr != NULL)
  {
    if (!curr->allocated && (curr->memory_size + sizeof(MEMCB)) < size)
    {
      count++;
    }
    curr = curr->next;
  }

  return count;
}

int k_mem_count_extfrag(size_t size)
{
  int ret = RTX_ERR;

  if (gMemState != MEM_INITIALIZED)
  {
    return 0;
  }

  if (size == 0)
  {
    return 0;
  }

  // Call SVC #8
  __asm volatile(
      "MOV r0, %1\n"
      "SVC #8\n"
      "MOV %0, r0\n"
      : "=r"(ret)
      : "r"(size)
      : "r0");

  return ret;
}
