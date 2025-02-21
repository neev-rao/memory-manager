#include "umalloc.h"
#include "csbrk.h"
#include <stdio.h>
#include <assert.h>
#include "ansicolors.h"

const char author[] = ANSI_BOLD ANSI_COLOR_RED "Neev Rao - ner842" ANSI_RESET;

/*
 * The following helpers can be used to interact with the mem_block_header_t
 * struct, they can be adjusted as necessary.
 */

mem_block_header_t *free_heads[BIN_COUNT];

/*
 * get_bin - selects a free list bin index to use based on the
 * block size.
 */
int get_bin(size_t size)
{
    size += 16;
    int ind = 0;
    if (size <= PAGESIZE / 8)
    {
        ind = 0;
    }
    else if (size <= PAGESIZE / 2)
    {
        ind = 1;
    }
    else if (size <= PAGESIZE)
    {
        ind = 2;
    }
    else
    {
        ind = 3;
    }
    return ind;
}

/*
 * select_bin - selects a free list bin to use based on the
 * block size.
 */
mem_block_header_t *select_bin(size_t size)
{
    return free_heads[get_bin(size)];
}

/*
 * block_metadata - returns true if a block is marked as allocated.
 */
bool is_allocated(mem_block_header_t *block)
{
    // 1 = allocated, 0 = free
    return (block->block_metadata & 1) == 1;
}

/*
 * allocate - marks a block as allocated.
 */
void allocate(mem_block_header_t *block)
{
    block->block_metadata |= 1;
}

/*
 * deallocate - marks a block as unallocated.
 */
void deallocate(mem_block_header_t *block)
{
    block->block_metadata &= ~1;
}

/*
 * get_size - gets the size of the block.
 * size does not include 16 bits for header, but includes payload + padding
 */
size_t get_size(mem_block_header_t *block)
{
    return block->block_metadata & ~0xF;
}

/*
 * get_next - gets the next block.
 */
mem_block_header_t *get_next(mem_block_header_t *block)
{
    if (block == NULL)
    {
        return NULL;
    }
    return block->next;
}

/*
 * set_block_metadata
 * Optional helper method that can be used to initialize the fields for the
 * memory block struct.
 */
void set_block_metadata(mem_block_header_t *block, size_t size, bool alloc)
{
    block->block_metadata = size;
    if (alloc)
    {
        allocate(block);
    }
}

/*
 * get_payload - gets the payload of the block.
 */
void *get_payload(mem_block_header_t *block)
{
    return (mem_block_header_t *)(((char *)block) + 16);
}

/*
 * get_header - given a payload, returns the block.
 */
mem_block_header_t *get_header(void *payload)
{
    return (mem_block_header_t *)(((char *)payload) - 16);
}

/*
 * max - returns max of a and b.
 */
int max(int a, int b)
{
    return (a > b) ? a : b;
}

/*
 * extend - extends the heap if more memory is required.
 */
mem_block_header_t *extend(size_t size)
{
    size_t alloc = ALIGN(size) + PAGESIZE + 16;
    mem_block_header_t *block = csbrk(alloc);
    // default set as free
    set_block_metadata(block, alloc - 16, false);
    return block;
}

/**
 * @brief removes 'block' from the free list. Searches only in 'bin' for 'block'.
 *
 */
void remove_from_free_list(mem_block_header_t *block, size_t bin)
{
    mem_block_header_t *curr = free_heads[bin];
    mem_block_header_t *prev = NULL;
    while (curr != NULL)
    {
        if (curr == block)
        {
            if (prev == NULL)
            {
                free_heads[bin] = curr->next;
            }
            else
            {
                prev->next = curr->next;
            }
            curr->next = NULL;
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}

/**
 * @brief adds 'block_to_add' to the free list. Index is determined by block size.
 *
 */
void add_to_free_list(mem_block_header_t *block_to_add)
{
    // gets index of bin to add block to
    int bin_index = get_bin(get_size(block_to_add));

    if (free_heads[bin_index] == NULL)
    {
        free_heads[bin_index] = block_to_add;
        block_to_add->next = NULL;
        return;
    }
    mem_block_header_t *curr_block = free_heads[bin_index];

    // go through bin and put block in proper address
    if (curr_block > block_to_add)
    {
        block_to_add->next = free_heads[bin_index];
        free_heads[bin_index] = block_to_add;
        return;
    }
    while (curr_block->next != NULL && curr_block->next < block_to_add)
    {
        curr_block = curr_block->next;
    }
    if (curr_block->next == NULL)
    {
        curr_block->next = block_to_add;
        block_to_add->next = NULL;
    }
    else
    {
        block_to_add->next = curr_block->next;
        curr_block->next = block_to_add;
    }
}

/**
 * @brief adds 'block_to_add' to bin 'bin' in the free list.
 *
 */
void add_to_free_list_given_index(mem_block_header_t *block_to_add, int bin)
{
    int bin_index = bin;

    if (free_heads[bin_index] == NULL)
    {
        free_heads[bin_index] = block_to_add;
        block_to_add->next = NULL;
        return;
    }
    mem_block_header_t *curr_block = free_heads[bin_index];

    // go through bin and put block in proper address
    if (curr_block > block_to_add)
    {
        block_to_add->next = free_heads[bin_index];
        free_heads[bin_index] = block_to_add;
        return;
    }
    while (curr_block->next != NULL && curr_block->next < block_to_add)
    {
        curr_block = curr_block->next;
    }
    if (curr_block->next == NULL)
    {
        curr_block->next = block_to_add;
        block_to_add->next = NULL;
    }
    else
    {
        block_to_add->next = curr_block->next;
        curr_block->next = block_to_add;
    }
}

/*
 * find - finds a free block that can satisfy the umalloc request.
 */
mem_block_header_t *find(size_t payload_size)
{
    int start_bin = get_bin(payload_size);
    for (int bin = start_bin; bin < BIN_COUNT; bin++)
    {
        mem_block_header_t *curr = free_heads[bin];
        while (curr != NULL)
        {
            if (get_size(curr) >= payload_size)
            {
                if (bin != start_bin)
                {
                    //puts bin in proper bin if out of place
                    remove_from_free_list(curr, bin);
                    add_to_free_list_given_index(curr, start_bin);
                }
                return curr;
            }
            curr = curr->next;
        }
    }
    return NULL;
}

/*
 * split - splits a given block in parts, one allocated, one free.
 * to be called during the allocation of a block.
 */
mem_block_header_t *split(mem_block_header_t *block_to_split, size_t new_block_size)
{
    int old_size = get_size(block_to_split);
    int size_diff = old_size - new_block_size;
    remove_from_free_list(block_to_split, get_bin(new_block_size));
    if (size_diff >= 32)
    {
        mem_block_header_t *split_block = (mem_block_header_t *)(((char *)block_to_split) + new_block_size + 16);
        set_block_metadata(split_block, size_diff - 16, false);
        add_to_free_list(split_block);
        set_block_metadata(block_to_split, new_block_size, true);
    }
    else
    {
        set_block_metadata(block_to_split, old_size, true);
    }
    return (void *)((char *)block_to_split + 16);
}

/*
 * coalesce - adds block back to free list and coalesces the free memory block with neighbors.
 */
mem_block_header_t *coalesce(mem_block_header_t *block)
{
    int block_size = get_size(block);
    int bin_index = get_bin(block_size);
    mem_block_header_t *block_before = NULL;
    mem_block_header_t *block_after = NULL;
    if (free_heads[bin_index] == NULL)
    {
        free_heads[bin_index] = block;
        block->next = NULL;
        return block;
    }
    mem_block_header_t *curr_block = free_heads[bin_index];

    // go through bin and put block in proper address

    // if we need to insert at beginning of list and there is an element there
    if (curr_block > block)
    { 
        block->next = free_heads[bin_index];
        free_heads[bin_index] = block;
        block_after = block->next;
    }
    if (block_after == NULL)
    {
        while (curr_block->next != NULL && curr_block->next < block)
        {
            curr_block = curr_block->next;
        }
        if (curr_block->next == NULL)
        { // end of list
            curr_block->next = block;
            block->next = NULL;
            block_before = curr_block;
        }
        else
        {
            block->next = curr_block->next;
            curr_block->next = block;
            block_before = curr_block;
            block_after = block->next;
        }
    }

    // check if block_before and block_after are immediately preceding/succeeding block
    if (block_before != NULL)
    {
        if ((mem_block_header_t *)((char *)block_before + 16 + get_size(block_before)) != block)
        {
            block_before = NULL;
        }
    }
    if (block_after != NULL)
    {
        if ((mem_block_header_t *)((char *)block + 16 + get_size(block)) != block_after)
        {
            block_after = NULL;
        }
    }

    // all remove args use block_size no matter the block, as all blocks are guaranteed to be in that bin
    if (block_before != NULL && block_after != NULL)
    {
        remove_from_free_list(block, get_bin(block_size));
        remove_from_free_list(block_after, get_bin(block_size));
        set_block_metadata(block_before, get_size(block_before) + block_size + get_size(block_after) + 32, false);
        if (get_bin(get_size(block_before)) != get_bin(block_size))
        {
            remove_from_free_list(block_before, get_bin(block_size));
            add_to_free_list(block_before);
        }
    }
    else if (block_before != NULL)
    {
        remove_from_free_list(block, get_bin(block_size));
        set_block_metadata(block_before, get_size(block_before) + block_size + 16, false);
        if (get_bin(get_size(block_before)) != get_bin(block_size))
        {
            remove_from_free_list(block_before, get_bin(block_size));
            add_to_free_list(block_before);
        }
    }
    else if (block_after != NULL)
    {
        remove_from_free_list(block_after, get_bin(block_size));
        set_block_metadata(block, block_size + get_size(block_after) + 16, false);
        if (get_bin(get_size(block)) != get_bin(block_size))
        {
            remove_from_free_list(block, get_bin(block_size));
            add_to_free_list(block);
        }
    }
    return block;
}

/*
 * uinit - Used initialize metadata required to manage the heap
 * along with allocating initial memory.
 * return -1 if problem, 0 otherwise
 */
int uinit()
{
    size_t bin_sizes[4] = {PAGESIZE/8, PAGESIZE/2, PAGESIZE, PAGESIZE*2};
    mem_block_header_t *base = csbrk(PAGESIZE/8 + PAGESIZE/2 + PAGESIZE + PAGESIZE*2);

    if (base == NULL)
    {
        return -1;
    }

    mem_block_header_t *current = base;
    for (int i = 0; i < 4; i++)
    {
        free_heads[i] = current;
        set_block_metadata(current, bin_sizes[i] - 16, false);
        current = (mem_block_header_t *)(((char *)current) + bin_sizes[i]);
        free_heads[i]->next = NULL;
    }
    return 0;
}

/*
 * umalloc -  allocates size bytes and returns a pointer to the allocated memory.
 * pointer points to payload.
 * pointers are aligned to 16 bytes
 */
void *umalloc(size_t size)
{
    if (size <= 0)
    {
        return NULL;
    }
    // BEST FIT
    int new_size = ALIGN(size);
    mem_block_header_t *curr_block = find(new_size);
    mem_block_header_t *best_block = NULL;
    size_t lowest_diff = SIZE_MAX;
    while (curr_block != NULL)
    {
        int curr_size = get_size(curr_block);
        if (curr_size >= new_size)
        { // block is big enough
            if (curr_size - new_size <= lowest_diff)
            {
                best_block = curr_block;
                lowest_diff = curr_size - new_size;
            }
            if (lowest_diff == 0)
            { // found best block possible, no need to keep searching
                break;
            }
        }
        curr_block = curr_block->next;
    }

    if (best_block == NULL)
    { // out of free memory for request
        best_block = extend(new_size);
        // add block to proper place in list (address sorted)
        int bin_index = get_bin(new_size);
        add_to_free_list_given_index(best_block, bin_index);
    }
    return split(best_block, new_size);
}

/**
 * @param ptr the pointer to the memory to be freed,
 * must have been called by a previous malloc call
 * @brief frees the memory space pointed to by ptr.
 *
 */
void ufree(void *ptr)
{
    // sets beginning of pointer to start of header
    mem_block_header_t *headerPointer = (mem_block_header_t *)((char *)ptr - 16);
    int size = get_size(headerPointer);
    // same size, change A -> F
    set_block_metadata(headerPointer, size, false);
    coalesce(headerPointer);
}