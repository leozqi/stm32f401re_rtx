#include "k_mem.h"

// Use k_mem_init to initialize
uint32_t g_heap_end = 0;
uint32_t g_heap_start = 0;

int k_mem_init(void)
{
  g_heap_start = (uint32_t)(&_img_end) + 0x200; // some groups add an offset just in case ;)
  g_heap_end = (uint32_t)(&_estack) - (uint32_t)(&_Min_Stack_Size); 
  
  // rest of our stuff
  return 0;
}

