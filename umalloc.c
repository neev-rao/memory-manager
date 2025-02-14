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
 * select_bin - selects a free list bin to use based on the
 * block size.
 * returns NULL if no bins have any memory
 */
mem_block_header_t *select_bin(size_t size)
{
    // Student TODO (REQUIRED)
    // Bin sizes (including 16 byte header): 1. 0-32, 2. 33-80, 3. 81-272, 4. 273+
    // 16 byte aligned
    mem_block_header_t *bin = NULL;
    size += 16;
    int ind = 0;
    if (size <= 32) {
        ind = 0;
    } else if (size <= 80) {
        ind = 1;
    } else if (size <= 272) {
        ind = 2;
    } else {
        ind = 3;
    }
    bin = free_heads[ind];
    while (bin == NULL) {
        if (ind == 3) {
            return NULL;
        }
        ind++;
        bin = free_heads[ind];
    }
    return bin;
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
 * Size does not include 16 bits for header, but includes payload + padding
 */
size_t get_size(mem_block_header_t *block)
{
    return block->block_metadata >> 4;
}

/*
 * get_next - gets the next block.
 */
mem_block_header_t *get_next(mem_block_header_t *block)
{
    if (block == NULL) {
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
    // Optional student todo
    block->block_metadata = size << 4;
    if (alloc) {
        allocate(block);
    }
}

/*
 * get_payload - gets the payload of the block.
 */
void *get_payload(mem_block_header_t *block)
{
    // Student TODO
    return NULL;
}

/*
 * get_header - given a payload, returns the block.
 */
mem_block_header_t *get_header(void *payload)
{
    // Student TODO
    return NULL;
}

/*
 * The following are helper functions that can be implemented to assist in your
 * design, but they are not required.
 */

/*
 * find - finds a free block that can satisfy the umalloc request.
 */
mem_block_header_t *find(size_t payload_size)
{
    // Student TODO
    return NULL;
}

/*
 * extend - extends the heap if more memory is required.
 */
mem_block_header_t *extend(size_t size)
{
    // Student TODO
    return NULL;
}

/*
 * split - splits a given block in parts, one allocated, one free.
 */
mem_block_header_t *split(mem_block_header_t *block, size_t new_block_size)
{
    // Student TODO
    //size_t oldSize = get_size(block);
    set_block_metadata(block, new_block_size, true);
    //remove from free list FIRST FIT LOGIC
    mem_block_header_t *freeBlock = select_bin(get_size(block));
    int i = 0;
    while (freeBlock != free_heads[i]) {
        i += 1;
    }
    free_heads[i] = block->next;
    //logic for dealing w/ potential free block

    return (void *) ((char *) block + 16);
}

/*
 * coalesce - coalesces a free memory block with neighbors.
 */
mem_block_header_t *coalesce(mem_block_header_t *block)
{
    // Student TODO
    return NULL;
}

/*
 * uinit - Used initialize metadata required to manage the heap
 * along with allocating initial memory.
 * return -1 if problem, 0 otherwise
 */
int uinit()
{
    // Student TODO
    free_heads[3] = csbrk(PAGESIZE);
    if (free_heads[3] == NULL) {
        return -1;
    }
    free_heads[3]->next = NULL;
    set_block_metadata(free_heads[3], PAGESIZE - 16, false);
    return 0;
}

int max(int a, int b)
{
    return (a > b) ? a : b;
}

/*
 * umalloc -  allocates size bytes and returns a pointer to the allocated memory.
 * pointer points to payload.
 * pointers are aligned to 16 bytes
 */
void *umalloc(size_t size)
{
    // STUDENT TODO
    if (size <= 0) {
        return NULL;
    }
    mem_block_header_t *currBlock = select_bin(size);
    if (currBlock == NULL) { // out of free memory for request
        currBlock = csbrk(max(PAGESIZE * 2, size * 2));
        currBlock->next = NULL;
        free_heads[3] = currBlock;
        set_block_metadata(free_heads[3], max(PAGESIZE * 2, size * 2), false);
        currBlock = free_heads[3];
    }
    // FIRST FIT RIGHT NOW
    int padding = 16 - (size % 16);
    int newSize = size + padding;
    return split(currBlock, newSize);
}

/**
 * @param ptr the pointer to the memory to be freed,
 * must have been called by a previous malloc call
 * @brief frees the memory space pointed to by ptr.
 *
 */
void ufree(void *ptr)
{
    // STUDENT TODO
    // // todo remove below
    // for (int i = 0; i < 4; i++) {
    //     printf("Bin #%d\n", i);
    //     mem_block_header_t* curr = free_heads[i];
    //     while (curr) {
    //         printf("%p\n", curr);
    //         curr = get_next(curr);
    //     }
    // }
    mem_block_header_t *headerPointer = (mem_block_header_t *) ((char *) ptr - 16);
    int size = get_size(headerPointer);
    set_block_metadata(headerPointer, size, false);
    mem_block_header_t *freeBlock = select_bin(size);
    int i = 0;
    while (freeBlock != free_heads[i]) {
        i += 1;
    }
    
    if (free_heads[i] == NULL) {
        free_heads[i] = headerPointer;
        return;
    }
    //go through bin and put in proper address
    while (freeBlock->next != NULL && freeBlock->next < headerPointer) {
        freeBlock = freeBlock->next;
    }
    if (freeBlock->next == NULL) {
        freeBlock->next = headerPointer;
    } else {
        headerPointer->next = freeBlock->next;
        freeBlock->next = headerPointer;
    }
    // // todo remove below
    // for (int i = 0; i < 4; i++) {
    //     printf("Bin #%d\n", i);
    //     mem_block_header_t* curr = free_heads[i];
    //     while (curr) {
    //         printf("%p\n", curr);
    //         curr = get_next(curr);
    //     }
    // }
}