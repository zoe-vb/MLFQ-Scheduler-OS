/* sbrk.c */
#include <stdint.h>
#include <stddef.h>

extern char _heap_start;
extern char _heap_end;

static char *heap_ptr = NULL;

void *_sbrk(int incr)
{
    if (heap_ptr == NULL)
        heap_ptr = &_heap_start;

    char *prev = heap_ptr;
    char *next = heap_ptr + incr;

    if (next > &_heap_end)
        return (void *)-1;      /* out of memory */

    heap_ptr = next;
    return (void *)prev;
}