#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define HEAP_SIZE   65536
#define ALIGN       8
#define HEADER_SIZE sizeof(block_t)

typedef struct block {
    size_t size;
    int    free;
} block_t;

static char heap[HEAP_SIZE];

void my_init(void) {
    block_t *b = (block_t *)heap;
    b->size = HEAP_SIZE - HEADER_SIZE;
    b->free = 1;
}

void heap_dump(void) {
    printf("---- heap dump ----\n");
    char *end = heap + HEAP_SIZE;
    block_t *b = (block_t *)heap;
    int i = 0;
    while ((char *)b < end) {
        size_t off = (size_t)((char *)b - heap);
        printf("  [%d] off=%6zu size=%6zu %s\n",
               i++, off, b->size, b->free ? "FREE" : "USED");
        b = (block_t *)((char *)b + HEADER_SIZE + b->size);
    }
    printf("-------------------\n");
}

void *my_malloc(size_t size) {
    if (size == 0) return NULL;
    size = (size + ALIGN - 1) & ~((size_t)(ALIGN - 1));

    char *end = heap + HEAP_SIZE;
    block_t *b = (block_t *)heap;
    while ((char *)b < end) {
        if (b->free && b->size >= size) {
            if (b->size >= size + HEADER_SIZE + ALIGN) {
                block_t *rest = (block_t *)((char *)b + HEADER_SIZE + size);
                rest->size = b->size - size - HEADER_SIZE;
                rest->free = 1;
                b->size = size;
            }
            b->free = 0;
            return (char *)b + HEADER_SIZE;
        }
        b = (block_t *)((char *)b + HEADER_SIZE + b->size);
    }
    return NULL;
}

static void coalesce(void) {
    char *end = heap + HEAP_SIZE;
    block_t *cur = (block_t *)heap;
    while ((char *)cur < end) {
        block_t *next = (block_t *)((char *)cur + HEADER_SIZE + cur->size);
        if ((char *)next < end && cur->free && next->free) {
            cur->size += HEADER_SIZE + next->size;
        } else {
            cur = next;
        }
    }
}

void my_free(void *ptr) {
    if (ptr == NULL) return;
    block_t *b = (block_t *)((char *)ptr - HEADER_SIZE);
    b->free = 1;
    coalesce();
}

int main(void) {
    printf("HEADER_SIZE = %zu, HEAP_SIZE = %d, ALIGN = %d\n\n",
           HEADER_SIZE, HEAP_SIZE, ALIGN);

    printf("== step 1: init ==\n");
    my_init();
    heap_dump();

    printf("\n== step 2: three allocations (100, 200, 300 bytes) ==\n");
    void *a = my_malloc(100);
    void *b = my_malloc(200);
    void *c = my_malloc(300);
    printf("a=%p b=%p c=%p\n", a, b, c);
    heap_dump();

    printf("\n== step 3: write + read payloads (sanity) ==\n");
    memset(a, 0xAA, 100);
    memset(b, 0xBB, 200);
    memset(c, 0xCC, 300);
    printf("a[0]=%02x a[99]=%02x  b[0]=%02x b[199]=%02x  c[0]=%02x c[299]=%02x\n",
           ((unsigned char *)a)[0], ((unsigned char *)a)[99],
           ((unsigned char *)b)[0], ((unsigned char *)b)[199],
           ((unsigned char *)c)[0], ((unsigned char *)c)[299]);

    printf("\n== step 4: free the first block (a) ==\n");
    my_free(a);
    heap_dump();

    printf("\n== step 5: free the second block (b) -- should coalesce with a ==\n");
    my_free(b);
    heap_dump();

    printf("\n== step 6: allocate 250 -- should fit in the merged free block ==\n");
    void *d = my_malloc(250);
    printf("d=%p\n", d);
    heap_dump();

    printf("\n== step 7: free everything, expect one giant free block ==\n");
    my_free(c);
    my_free(d);
    heap_dump();

    printf("\n== step 8: exhaust the arena ==\n");
    my_init();
    void *big = my_malloc(HEAP_SIZE - HEADER_SIZE);
    void *oom = my_malloc(1);
    printf("big=%p (expected non-NULL)  oom=%p (expected NULL)\n", big, oom);
    heap_dump();

    return 0;
}
