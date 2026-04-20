/* malloc.c */
#include <stddef.h>
#include <sbrk.h>
typedef struct block
{
    size_t size;
    int    free;
    struct block *next;
} block_t;

#define BLOCK_SIZE sizeof(block_t)

static block_t *head = NULL;

static block_t *find_free(size_t size)
{
    block_t *b = head;
    while (b)
    {
        if (b->free && b->size >= size)
            return b;
        b = b->next;
    }
    return NULL;
}

void *malloc(size_t size)
{
    if (size == 0)
        return NULL;

    /* align to 4 bytes */
    size = (size + 3) & ~3;

    block_t *b = find_free(size);
    if (b)
    {
        b->free = 0;
        return (void *)(b + 1);
    }

    /* ask sbrk for more memory */
    b = _sbrk(BLOCK_SIZE + size);
    if (b == (void *)-1)
        return NULL;

    b->size = size;
    b->free = 0;
    b->next = NULL;

    if (head == NULL)
    {
        head = b;
    }
    else
    {
        /* walk to end of list and append */
        block_t *cur = head;
        while (cur->next)
            cur = cur->next;
        cur->next = b;
    }

    return (void *)(b + 1);
}

void free(void *ptr)
{
    if (ptr == NULL)
        return;

    block_t *b = (block_t *)ptr - 1;
    b->free = 1;
}

void *calloc(size_t n, size_t size)
{
    void *ptr = malloc(n * size);
    if (ptr == NULL)
        return NULL;

    char *p = ptr;
    for (size_t i = 0; i < n * size; i++)
        p[i] = 0;

    return ptr;
}

void *realloc(void *ptr, size_t size)
{
    if (ptr == NULL)
        return malloc(size);

    block_t *b = (block_t *)ptr - 1;
    if (b->size >= size)
        return ptr;

    void *new = malloc(size);
    if (new == NULL)
        return NULL;

    char *src = ptr;
    char *dst = new;
    for (size_t i = 0; i < b->size; i++)
        dst[i] = src[i];

    free(ptr);
    return new;
}

/*void malloc_test(void)
{
    printf("--- malloc test ---\r\n");

    //basic malloc and free 
    char *a = malloc(64);
    if (a == NULL) { printf("FAIL: malloc returned NULL\r\n"); return; }
    printf("PASS: malloc 64 bytes at 0x%08x\r\n", (unsigned int)a);

    //write and read back 
    for (int i = 0; i < 64; i++) a[i] = i;
    int ok = 1;
    for (int i = 0; i < 64; i++) if (a[i] != i) { ok = 0; break; }
    printf("%s: write/read 64 bytes\r\n", ok ? "PASS" : "FAIL");

    //multiple allocations
    char *b = malloc(128);
    char *c = malloc(256);
    if (b == NULL || c == NULL) { printf("FAIL: multiple alloc\r\n"); return; }
    printf("PASS: multiple alloc b=0x%08x c=0x%08x\r\n",
           (unsigned int)b, (unsigned int)c);

    // check they dont overlap
    if ((b + 128) <= c)
        printf("PASS: allocations do not overlap\r\n");
    else
        printf("FAIL: allocations overlap\r\n");

    // calloc — memory must be zeroed
    int *arr = calloc(16, sizeof(int));
    if (arr == NULL) { printf("FAIL: calloc returned NULL\r\n"); return; }
    ok = 1;
    for (int i = 0; i < 16; i++) if (arr[i] != 0) { ok = 0; break; }
    printf("%s: calloc 16 ints zeroed\r\n", ok ? "PASS" : "FAIL");

    // realloc — grow a buffer
    char *d = malloc(32);
    if (d == NULL) { printf("FAIL: malloc for realloc\r\n"); return; }
    for (int i = 0; i < 32; i++) d[i] = i;
    char *e = realloc(d, 128);
    if (e == NULL) { printf("FAIL: realloc returned NULL\r\n"); return; }
    ok = 1;
    for (int i = 0; i < 32; i++) if (e[i] != i) { ok = 0; break; }
    printf("%s: realloc preserved data\r\n", ok ? "PASS" : "FAIL");

    // free and reuse
    free(a);
    char *f = malloc(64);
    if (f == NULL) { printf("FAIL: malloc after free\r\n"); return; }
    if (f == a)
        printf("PASS: freed block was reused\r\n");
    else
        printf("INFO: freed block not reused (still valid, just a new block)\r\n");

    // null free — must not crash
    free(NULL);
    printf("PASS: free(NULL) did not crash\r\n");

    // zero malloc
    void *g = malloc(0);
    printf("INFO: malloc(0) returned %s\r\n", g == NULL ? "NULL" : "non-NULL");

    // large allocation
    void *big = malloc(16 * 1024);
    if (big != NULL)
        printf("PASS: large alloc 16KB at 0x%08x\r\n", (unsigned int)big);
    else
        printf("FAIL: large alloc 16KB returned NULL\r\n");

    // exhaust heap
    printf("INFO: exhausting heap...\r\n");
    int count = 0;
    while (malloc(256) != NULL) count++;
    printf("INFO: heap exhausted after %d more 256-byte allocs\r\n", count);

    printf("--- malloc test done ---\r\n");
}*/