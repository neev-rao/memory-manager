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
    return bin;
}

int bin_index(size_t total) {
    total += 16;
    if (total <= 32) {
        return 0;
    }
    else if (total <= 80) {
        return 1;
    }
    else if (total <= 272) {
        return 2;
    }
    else {
        return 3;
    }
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
    return block->block_metadata & ~0xF;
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
    block->block_metadata = size;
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

void remove_from_free_list(mem_block_header_t *block) {
    int bin = bin_index(get_size(block));
    mem_block_header_t **curr = &free_heads[bin];
    while (*curr != NULL) {
        if (*curr == block) {
            *curr = block->next;
            block->next = NULL;
            return;
        }
        curr = &((*curr)->next);
    }
}


/*
 * split - splits a given block in parts, one allocated, one free.
 * to be called during the allocation of a block
 */
mem_block_header_t *split(mem_block_header_t *blockToSplit, size_t new_block_size)
{
    // Student TODO
    // size_t oldSize = get_size(blockToSplit);
    // // NOTE BLOCKS SIZE IS ACTUALLY LARGER THAN NEW BLOCK SIZE
    // // NEED TO CHANGE FOR SPLIT
    // set_block_metadata(blockToSplit, new_block_size, true);
    // //remove from free list FIRST FIT LOGIC
    // // get index of list where we will find the block we must remove
    // int binIndex = bin_index(oldSize);
    // if (free_heads[binIndex] == blockToSplit) {
    //     free_heads[binIndex] = blockToSplit->next;
    //     blockToSplit->next = NULL;
    // } else {
    //     mem_block_header_t *currFreeBlock = free_heads[binIndex];
    //     while (currFreeBlock->next != blockToSplit) {
    //         currFreeBlock = currFreeBlock->next;
    //     }
    //     currFreeBlock->next = blockToSplit->next;
    // }
    // //logic for dealing w/ potential free block

    remove_from_free_list(blockToSplit);

    return (void *) ((char *) blockToSplit + 16);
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
    for (int i = 0; i < 4; i++) {
        free_heads[i] = csbrk(PAGESIZE);
        if (free_heads[i] == NULL) {
            return -1;
        }
        free_heads[i]->next = NULL;
        set_block_metadata(free_heads[i], PAGESIZE - 16, false);   
    }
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
    // FIRST FIT RIGHT NOW
    int padding = (16 - (size % 16)) % 16;
    int newSize = size + padding;
    mem_block_header_t *currBlock = select_bin(newSize);
    int binIndex = bin_index(newSize);
    while (currBlock != NULL && get_size(currBlock) < newSize) {
        currBlock = currBlock->next;
    }
    if (currBlock == NULL) { // out of free memory for request
        currBlock = csbrk(max(PAGESIZE * 2, size * 2));
        if (currBlock == NULL) {
            printf("SUS\n");
        }
        // printf("Created new block of size %d at address %p\n", 
        //     max(PAGESIZE * 2, size * 2), currBlock);
        set_block_metadata(currBlock, max(PAGESIZE * 2, size * 2), false);
        // add block to proper place in list (address sorted)
        mem_block_header_t *tempCurr = free_heads[binIndex];
        if (tempCurr == NULL) {
            //first elem in list is null
            free_heads[binIndex] = currBlock;
        } else {
            while (tempCurr->next != NULL && tempCurr->next < currBlock) {
                tempCurr = tempCurr->next;
            }
            if (tempCurr->next == NULL) {
                tempCurr->next = currBlock;
                currBlock->next = NULL;
            } else {
                currBlock->next = tempCurr->next;
                tempCurr->next = currBlock;
            }
        }
    }
    return split(currBlock, newSize);
}

void print_free_list_umalloc() {
    printf("Free List:\n");
    for (int bin = 0; bin < BIN_COUNT; bin++) {
        printf("Bin %d:\n", bin);
        mem_block_header_t *curr = free_heads[bin];
        while (curr != NULL) {
            printf("  Address: %p, Size: %zu, Allocated: %d, Next: %p\n",
                   (void *)curr, get_size(curr), is_allocated(curr), (void *)curr->next);
            curr = curr->next;
        }
    }
}

/**
 * @param ptr the pointer to the memory to be freed,
 * must have been called by a previous malloc call
 * @brief frees the memory space pointed to by ptr.
 *
 */
void ufree(void *ptr)
{
    //STUDENT TODO
    // print_free_list_umalloc();
    // sets beginning of pointer to start of header
    mem_block_header_t *headerPointer = (mem_block_header_t *) ((char *) ptr - 16);
    int size = get_size(headerPointer);
    // same size, change A -> F
    set_block_metadata(headerPointer, size, false);

    // Verify the block isn't already in any free list
    for (int i = 0; i < BIN_COUNT; i++) {
        mem_block_header_t *curr = free_heads[i];
        while (curr != NULL) {
            if (curr == headerPointer) {
                // Block is already in a free list!
                // printf("Block %p already in bin %d\n", headerPointer, i);
                return;
            }
            curr = curr->next;
        }
    }

    //gets index of bin to add block to
    int binIndex = bin_index(size);
    
    if (free_heads[binIndex] == NULL) {
        free_heads[binIndex] = headerPointer;
        headerPointer->next = NULL;

        // print_free_list_umalloc();
        // printf("\n\n\n\n\n\n\n\n\n");

        return;
    }
    mem_block_header_t *currBlock = free_heads[binIndex];
    //go through bin and put block in proper address
    if (currBlock > headerPointer) {
        headerPointer->next = free_heads[binIndex];
        free_heads[binIndex] = headerPointer;

        // print_free_list_umalloc();
        // printf("\n\n\n\n\n\n\n\n\n");
        
        return;
    }
    while (currBlock->next != NULL && currBlock->next < headerPointer) {
        currBlock = currBlock->next;
    }
    if (currBlock->next == NULL) {
        currBlock->next = headerPointer;
        headerPointer->next = NULL;
    } else {
        headerPointer->next = currBlock->next;
        currBlock->next = headerPointer;
    }
    
    // print_free_list_umalloc();
    // printf("\n\n\n\n\n\n\n\n\n");
}