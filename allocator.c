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


int main(void) {
    void *arena = malloc(16384);
    if (arena == NULL) {
        return 1;
    }

    rishi_init(arena, 16384);

    dump_heap(arena, 16384);


    free(arena);

    return 0;
}
