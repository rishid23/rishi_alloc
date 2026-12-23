#include <stddef.h>
#include <stdbool.h> 
#include <stdio.h>
#include <stdlib.h>


struct BlockHeader {
    size_t total_blocsize;
    bool is_free;
};


void rishi_init(void *arena, size_t capacity) {
    struct BlockHeader *first = arena;
    first->total_blocsize = capacity;
    first->is_free = true;

}


void dump_heap(void *arena, size_t capacity) {
    unsigned char *base = arena;
    size_t offset = 0;

    while (offset < capacity) {
        struct BlockHeader *block = (struct BlockHeader *)(base + offset);
        printf("offset: %zu size:%zu free=%d\n", offset, block->total_blocsize, block->is_free);
        offset += block->total_blocsize;
    }
}



void *rishi_malloc(void *arena, size_t capacity, size_t bytes) {

    if(bytes == 0 || bytes > capacity) {
        return NULL;
    }
    
    size_t rem = bytes % 16;
    size_t padd = 16 - rem;

    if(rem == 0) {
        padd = 0;
    }

    size_t roundpayloadsize = bytes + padd;
    size_t totalblocksize = roundpayloadsize + sizeof(struct BlockHeader);
    unsigned char *base = arena;
    size_t offset = 0;

    while(offset < capacity) {
        struct BlockHeader *block = (struct BlockHeader *)(base + offset);
        if (block->is_free && block->total_blocsize >= totalblocksize) {
            size_t leftospace = block->total_blocsize - totalblocksize;
            if (leftospace >= 32) {
                struct BlockHeader *freesp = (struct BlockHeader *)(base + offset + totalblocksize);
                freesp->total_blocsize = leftospace;
                freesp->is_free = true;
                block->total_blocsize = totalblocksize;
            }
            block->is_free = false;
            return ((base + offset) + sizeof(struct BlockHeader));
        }
        offset += block->total_blocsize;

    }
    
    return NULL;
}


void rishi_free(void *arena, size_t capacity, void *payload) {
    unsigned char *base = arena;
    size_t offset = 0;

    struct BlockHeader *prev = (struct BlockHeader *)(NULL);

    while(offset < capacity) {
        struct BlockHeader *block = (struct BlockHeader *)(base + offset);
       
        void *start = ((base+offset)+sizeof(struct BlockHeader));
        
        if (start == payload) {
            block->is_free = true;
            size_t noffset = offset + block->total_blocsize;
         
            if (noffset < capacity) {
                struct BlockHeader *next = (struct BlockHeader *)(base + noffset);
                if(next->is_free) {
                    block->total_blocsize += next->total_blocsize;
                }
            }
            
            if (prev != NULL) {
                if(prev->is_free) {
                    prev->total_blocsize += block->total_blocsize;
                }
            }

            return;
        }

        prev = block;
        
        offset += block->total_blocsize;

    }
}



bool check_heap(void* arena, size_t capacity) {
    unsigned char *base = arena;
    size_t offset = 0;

    while (offset < capacity) {
        size_t rmi = capacity - offset;
        if(rmi < sizeof(struct BlockHeader)) {
            return false;
        }
        struct BlockHeader *block = (struct BlockHeader *)(base + offset);
        size_t block_size = block->total_blocsize;

        if(block_size < sizeof(struct BlockHeader) || block_size > rmi || block_size % 16 != 0) {
            return false;
        }

        offset += block_size;

    }

    return true;
}



int main(void) {
    void *arena = malloc(16384);
    if (arena == NULL) {
        return 1;
    }

    rishi_init(arena, 16384);

    unsigned char *mt = rishi_malloc(arena, 16384, 0);
    unsigned char *mt1 = rishi_malloc(arena, 16384, 16385);

    if(mt == NULL) {
        printf("0 bytes not accepted to allocate\n");
    }

    if(mt1 == NULL) {
        printf("Bytes requested must be smaller than arena size\n");
    }

    unsigned char *ptr = rishi_malloc(arena, 16384, 20);

    if (ptr == NULL) {
        free(arena);
        printf("Allocation failed\n");
        return 1;
    }

    else {
        *ptr = 42;
        printf("Allocation succeeded\n");
    }

    unsigned char *ptr1 = rishi_malloc(arena, 16384, 8);

    if(ptr1 == NULL) {
        free(arena);
        printf("Allocation failed\n");
        return 1;
    }

    else {
        *ptr1 = 99;
        printf("Allocation succeeded\n");
        
    }
    
    printf("Pointer Byte 1: %hhu \nPointer 1 Byte 1: %hhu \n", *ptr, *ptr1); 
    
    rishi_free(arena, 16384, ptr);

    dump_heap(arena, 16384);

    unsigned char *newptr = rishi_malloc(arena, 16384, 20);

    if(ptr == newptr) {
        printf("Reused the same address\n");
    }

    
    
    rishi_free(arena, 16384, ptr1);

    rishi_free(arena, 16384, newptr);

    bool chek = check_heap(arena, 16384);

    if(chek) {
        printf("Heap check passed\n");
    }

    else {
        printf("Heap check failed..\n");
        return 1;
    }

    dump_heap(arena, 16384);

    struct BlockHeader *first = arena;
    size_t orig_size = first->total_blocsize;

    first->total_blocsize = 16400;

    bool c = check_heap(arena, 16384);

    if(c) {
        printf("Oversized block accepted\n");
        return 1;
    }

    else {
        printf("Oversized block rejected\n");
    }

    first->total_blocsize = orig_size;

    unsigned char *exfit = rishi_malloc(arena, 16384, 16368);

    if(exfit != NULL) {
        printf("Exact fit worked!\n");
    }


    unsigned char *check = rishi_malloc(arena, 16384, 1);

    if(check == NULL) {
        printf("Full arena rej another alloc\n");
    }

    rishi_free(arena, 16384, exfit);

    unsigned char *a = rishi_malloc(arena, 16384, 4080);
    unsigned char *b = rishi_malloc(arena, 16384, 4080);
    unsigned char *ce = rishi_malloc(arena, 16384, 8176);

    if(a == NULL || b == NULL || ce == NULL) {
        printf("One of the calls did not succeed\n");
    }
    
    else {
        rishi_free(arena, 16384, a);
        rishi_free(arena, 16384, ce);
        dump_heap(arena, 16384);
    }

    unsigned char *fin = rishi_malloc(arena, 16384, 10000);

    if (fin == NULL) {
        printf("10,000 byte req failed while free blocks were seperated\n");
    }

    else {
        printf("Something went wrong with alloc..\n");
    }

    rishi_free(arena, 16384, b);

    unsigned char *fine = rishi_malloc(arena, 16384, 10000);

    if(fine == NULL) {
        printf("Pointer b was not freed properly\n");
    }

    else {
        printf("Pointer fin was able to allocate after b was freed!\n");
    }

    free(arena);

    return 0;
}
