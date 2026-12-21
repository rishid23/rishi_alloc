#include <stddef.h>
#include <stdio.h>

int main(void) {
    printf("alignment: %zu bytes \n", _Alignof(max_align_t));
    return 0;
}

