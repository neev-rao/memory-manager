#include "check_heap.h"
#include <stdio.h>
#include <stdint.h>

extern mem_block_header_t *free_head;
extern mem_block_header_t *free_heads[BIN_COUNT];

int check_heap()
{
    for (int i = 0; i < BIN_COUNT; ++i)
    {
        int result = check_bin(free_heads[i]);
        if (result)
            return result;
    }
    return HEAP_SUCCESS;
}

/*
 * STUDENT TODO: set these variables according to your heap design (tests will fail if you do not
 * set these variables!)
 *    - order:      how is your free list ordered?
 *    - circular:   true if your free list is circular; false otherwise
 */
heap_order order = ORD_MEM;
bool circular = false;

/*
 * check_bin -  used to check that the heap is still in a consistent state.
 *
 * STUDENT TODO: this function is required to be completed for checkpoint 1
 *
 *      - Ensure that the free block list is in the order you expect it to be in
 *        (if your list is randomly ordered, this check is not required).
 *
 *      - Check if any free blocks overlap with each other.
 *
 *      - Ensure that each free block is aligned.
 *
 *      - Ensure that all blocks on the free list are free (no implicit free lists)
 *
 * Should return HEAP_SUCCESS if the heap is consistent or HEAP_FAILURE if an error
 * is detected.
 */
int check_bin(mem_block_header_t *free_head)
{
    // print contents of check_bin?
    // optional checks:
    // is every free block on the list ?
    // are all bytes from sbrk() accounted for as allocated/free?
    // are there contiguous free blocks that escaped coalescing?
    uintptr_t oldAddy = 0;
    int oldSize = 0;
    while (free_head != NULL)
    {
        uintptr_t addy = (uintptr_t)free_head;
        int size = get_size(free_head);
        if (addy <= oldAddy || oldAddy + oldSize >= addy + size || addy % 16 != 0 || is_allocated(free_head))
        {
            if (addy <= oldAddy)
            {
                printf("Addy <= oldAddy\n");
            }
            if (oldAddy + oldSize >= addy + size)
            {
                printf("oldAddy + oldSize >= addy + size\n");
            }
            printf("Address %lx, Size %d Allocated? %d\n", addy, size, is_allocated(free_head));
            return HEAP_FAILURE;
        }
        // printf("Address %lx, Size %d Allocated? %d\n", addy, size, is_allocated(free_head));
        oldAddy = addy;
        oldSize = size;
        free_head = get_next(free_head);
    }
    return HEAP_SUCCESS;
}
