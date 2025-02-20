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
 * bin_index - selects a free list bin index to use based on the
 * block size.
 */
int bin_index(size_t size) {
    size += 16;
    int ind = 0;
    if (size <= PAGESIZE/8) {
        ind = 0;
    } else if (size <= PAGESIZE/2) {
        ind = 1;
    } else if (size <= PAGESIZE) {
        ind = 2;
    } else {
        ind = 3;
    }
    while (ind < 4) {
        //todo, check if there is a sufficient sized block in bin, else move to next
        break;
    }
    return ind;
}


/*
 * select_bin - selects a free list bin to use based on the
 * block size.
 * returns NULL if no bins have any memory
 */
mem_block_header_t *select_bin(size_t size)
{
    // Student TODO (REQUIRED)
    return free_heads[bin_index(size)];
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
    return (mem_block_header_t *) (((char *) block) + 16);
}

/*
 * get_header - given a payload, returns the block.
 */
mem_block_header_t *get_header(void *payload)
{
    // Student TODO
    return (mem_block_header_t *) (((char *) payload) - 16);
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

int max(int a, int b)
{
    return (a > b) ? a : b;
}

/*
 * extend - extends the heap if more memory is required.
 */
mem_block_header_t *extend(size_t size)
{
    // Student TODO
    size_t alloc = ALIGN(size) + PAGESIZE + 16;
    mem_block_header_t *block = csbrk(alloc);
    //default set as free
    set_block_metadata(block, alloc - 16, false); 
    return block;
}

/**
 * @brief prints the free list
 *
 */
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

void remove_from_free_list(mem_block_header_t *block, size_t size) {
    int bin = bin_index(size);
    mem_block_header_t *curr = free_heads[bin];
    mem_block_header_t *prev = NULL;
    while (curr != NULL) {
        if (curr == block) {
            if (prev == NULL) {
                free_heads[bin] = curr->next;
            } else {
                prev->next = curr->next;
            }
            curr->next = NULL;
            // printf("Removed block at address %p from free list.\n", (void *)block);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    // printf("Cannot find block at address %p in free list.\n", (void *)block);
    // printf("The bin is %d, block size is %ld\n", bin, get_size(block));
}

void add_to_free_list(mem_block_header_t *blockToAdd) {
    //gets index of bin to add block to
    int binIndex = bin_index(get_size(blockToAdd));
    
    if (free_heads[binIndex] == NULL) {
        free_heads[binIndex] = blockToAdd;
        blockToAdd->next = NULL;
        // print_free_list_umalloc();
        // printf("\n\n\n\n\n\n\n\n\n");
        return;
    }
    mem_block_header_t *currBlock = free_heads[binIndex];
    //go through bin and put block in proper address
    if (currBlock > blockToAdd) {
        blockToAdd->next = free_heads[binIndex];
        free_heads[binIndex] = blockToAdd;
        // print_free_list_umalloc();
        // printf("\n\n\n\n\n\n\n\n\n"); 
        return;
    }
    while (currBlock->next != NULL && currBlock->next < blockToAdd) {
        currBlock = currBlock->next;
    }
    if (currBlock->next == NULL) {
        currBlock->next = blockToAdd;
        blockToAdd->next = NULL;
    } else {
        blockToAdd->next = currBlock->next;
        currBlock->next = blockToAdd;
    }
    // print_free_list_umalloc();
    // printf("\n\n\n\n\n\n\n\n\n");
}

/*
 * split - splits a given block in parts, one allocated, one free.
 * to be called during the allocation of a block
 */
mem_block_header_t *split(mem_block_header_t *blockToSplit, size_t new_block_size)
{
    // Student TODO
    //logic for dealing w/ potential free block
    int oldSize = get_size(blockToSplit);
    int sizeDiff = oldSize - new_block_size;
    remove_from_free_list(blockToSplit, new_block_size);
    if (sizeDiff >= 32) {
        mem_block_header_t *splitBlock = (mem_block_header_t *) (((char *) blockToSplit) + new_block_size + 16);
        set_block_metadata(splitBlock, sizeDiff - 16, false);
        add_to_free_list(splitBlock);
        set_block_metadata(blockToSplit, new_block_size, true);
    } else {
        set_block_metadata(blockToSplit, oldSize, true);
    }
    return (void *) ((char *) blockToSplit + 16);
}

/*
 * coalesce - coalesces a free memory block with neighbors.
 */
mem_block_header_t *coalesce(mem_block_header_t *block)
{
    // Student TODO
    //gets index of bin to add block to
    int blockSize = get_size(block);
    int binIndex = bin_index(blockSize);
    mem_block_header_t *blockBefore = NULL;
    mem_block_header_t *blockAfter = NULL;
    if (free_heads[binIndex] == NULL) {
        free_heads[binIndex] = block;
        block->next = NULL;
        // print_free_list_umalloc();
        // printf("\n\n\n\n\n\n\n\n\n");
        return block;
    }
    mem_block_header_t *currBlock = free_heads[binIndex];
    //go through bin and put block in proper address
    if (currBlock > block) { // if we need to insert at beginning of list and there is an element there
        block->next = free_heads[binIndex];
        free_heads[binIndex] = block;
        blockAfter = block->next;
        // print_free_list_umalloc();
        // printf("\n\n\n\n\n\n\n\n\n"); 
    }
    if (blockAfter == NULL) {
        while (currBlock->next != NULL && currBlock->next < block) {
            currBlock = currBlock->next;
        }
        if (currBlock->next == NULL) { // end of list
            currBlock->next = block;
            block->next = NULL;
            blockBefore = currBlock;
        } else {
            block->next = currBlock->next;
            currBlock->next = block;
            blockBefore = currBlock;
            blockAfter = block->next;
        }
    }
    // check if blockBefore and blockAfter are immediately preceding/succeeding block
    if (blockBefore != NULL) {
        if ((mem_block_header_t *) ((char *) blockBefore + 16 + get_size(blockBefore)) != block) {
            blockBefore = NULL;
        }
    }
    if (blockAfter != NULL) {
        if ((mem_block_header_t *) ((char *) block + 16 + get_size(block)) != blockAfter) {
            blockAfter = NULL;
        }
    }
    // all remove args use blockSize no matter the block, as all blocks are guaranteed to be in that bin
    if (blockBefore != NULL && blockAfter != NULL) {
        remove_from_free_list(block, blockSize);
        remove_from_free_list(blockAfter, blockSize); 
        set_block_metadata(blockBefore, get_size(blockBefore) + blockSize + get_size(blockAfter) + 32, false);
        if (bin_index(get_size(blockBefore)) != bin_index(blockSize)) {
            remove_from_free_list(blockBefore, blockSize);
            add_to_free_list(blockBefore);
        }
    } else if (blockBefore != NULL) {
        remove_from_free_list(block, blockSize); 
        set_block_metadata(blockBefore, get_size(blockBefore) + blockSize + 16, false);
        if (bin_index(get_size(blockBefore)) != bin_index(blockSize)) {
            remove_from_free_list(blockBefore, blockSize);
            add_to_free_list(blockBefore);
        }
    } else if (blockAfter != NULL) {
        remove_from_free_list(blockAfter, blockSize); 
        set_block_metadata(block, blockSize + get_size(blockAfter) + 16, false);
        if (bin_index(get_size(block)) != bin_index(blockSize)) {
            remove_from_free_list(block, blockSize);
            add_to_free_list(block);
        }
    }
    // print_free_list_umalloc();
    // printf("\n\n\n\n\n\n\n\n\n");
    return block;
}

/*
 * uinit - Used initialize metadata required to manage the heap
 * along with allocating initial memory.
 * return -1 if problem, 0 otherwise
 */
// int uinit()
// {
//     // Student TODO
//     for (int i = 0; i < 4; i++) {
//         free_heads[i] = extend(2*PAGESIZE);
//         if (free_heads[i] == NULL) {
//             return -1;
//         }
//         free_heads[i]->next = NULL;
//         set_block_metadata(free_heads[i], PAGESIZE - 16, false);   
//     }
//     return 0;
// }

// optimized??
int uinit() {
    size_t bin_sizes[4] = {PAGESIZE/8, PAGESIZE/2, PAGESIZE, PAGESIZE*2};
    mem_block_header_t *base = csbrk(PAGESIZE/8 + PAGESIZE/2 + PAGESIZE + PAGESIZE*2);
    if (base == NULL) {
        return -1;
    }
    mem_block_header_t *current = base;
    for (int i = 0; i < 4; i++) {
        free_heads[i] = current;
        set_block_metadata(current, bin_sizes[i] - 16, false);
        current = (mem_block_header_t *)(((char *) current) + bin_sizes[i]);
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
    // STUDENT TODO
    if (size <= 0) {
        return NULL;
    }
    //print_free_list_umalloc();
    // BEST FIT
    // int padding = (16 - (size % 16)) % 16;
    int newSize = ALIGN(size);
    //printf("Bin is: %d\n", bin_index(newSize));
    mem_block_header_t *currBlock = select_bin(newSize);
    mem_block_header_t *bestBlock = NULL;
    int lowestDiff = max(PAGESIZE * 2, size * 2);
    while (currBlock != NULL) {
        int currSize = get_size(currBlock);
        if (currSize >= newSize) { // block is big enough
            if (currSize - newSize <= lowestDiff) {
                bestBlock = currBlock;
                lowestDiff = currSize - newSize;
            }
            if (lowestDiff == 0) { // found best block possible, no need to keep searching
                break;
            }
        }
        currBlock = currBlock->next;
    }
    
    int binIndex = bin_index(newSize);
    if (bestBlock == NULL) { // out of free memory for request
        bestBlock = extend(newSize);
        // printf("Created new block of size %d at address %p\n", 
        //     max(PAGESIZE * 2, size * 2), bestBlock);

        // add block to proper place in list (address sorted)
        mem_block_header_t *tempCurr = free_heads[binIndex];
        //print_free_list_umalloc();
        if (tempCurr == NULL) {
            //first elem in list is null
            free_heads[binIndex] = bestBlock;
            //printf("HI THIS SHOULD PRINT");
        } else {
            while (tempCurr->next != NULL && tempCurr->next < bestBlock) {
                tempCurr = tempCurr->next;
            }
            if (tempCurr->next == NULL) { //end of list
                tempCurr->next = bestBlock;
                bestBlock->next = NULL;
            } else { //found spot in list to insert
                bestBlock->next = tempCurr->next;
                tempCurr->next = bestBlock;
            }
        }
    }
    return split(bestBlock, newSize);
}

// void printFreeList() {
//     // printing/debug the number of blocks in each bin
//     for (int i = 0; i < BIN_COUNT; i++) {
//         printf("Bin #%d: %d, ", i, counts[i]);
//     }
//     printf("\n");

//     // printing free list
//     for (int i = 0; i < BIN_COUNT; i++) {
//         mem_block_header_t* curr = free_heads[i];
//         printf("Bin #%d\n", i);
//         while (curr) {
//             if (curr->next) {
//                 printf("%p (%ld) -> ", curr, get_size(curr));
//             }
//             else {
//                 printf("%p (%ld)\n", curr, get_size(curr));
//             }
//             curr = get_next(curr);
//         }
//     }
// }

/**
 * @param ptr the pointer to the memory to be freed,
 * must have been called by a previous malloc call
 * @brief frees the memory space pointed to by ptr.
 *
 */
void ufree(void *ptr)
{
    //STUDENT TODO
    // printFreeList();
    // print_free_list_umalloc();
    // sets beginning of pointer to start of header
    mem_block_header_t *headerPointer = (mem_block_header_t *) ((char *) ptr - 16);
    int size = get_size(headerPointer);
    // same size, change A -> F
    set_block_metadata(headerPointer, size, false);

    // // TEMPORARY Verify the block isn't already in any free list
    // for (int i = 0; i < BIN_COUNT; i++) {
    //     mem_block_header_t *curr = free_heads[i];
    //     while (curr != NULL) {
    //         if (curr == headerPointer) {
    //             // Block is already in a free list!
    //             // printf("Block %p already in bin %d\n", headerPointer, i);
    //             // return;
    //         }
    //         curr = curr->next;
    //     }
    // }
    //add_to_free_list(headerPointer);
    coalesce(headerPointer);
    // printFreeList();
}