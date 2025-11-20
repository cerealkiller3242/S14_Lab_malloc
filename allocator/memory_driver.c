#include "allocator.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define OPS 2000
#define PTRS 1000
#define HEAP_BYTES (1024 * 64) // 64 KB
int main(int argc, char *argv[]) {
(void)argc; (void)argv;
allocator_init(HEAP_BYTES);
void *ptrs[PTRS];
for (int i = 0; i < PTRS; ++i) ptrs[i] = NULL;
srand((unsigned)time(NULL));
for (int i = 0; i < OPS; ++i) {
int idx = rand() % PTRS;
int op = rand() % 3; // 0: malloc, 1: free, 2: realloc (opcional)
if (op == 0) {
size_t size = rand() % 512; // hasta 511 bytes
void *p = mm_malloc(size);
// opcional: si falla, dejar ptrs[idx] como estaba
if (p) {
ptrs[idx] = p;
// escribir algo para detectar corrupciones simples
if (size > 0) ((char*)p)[0] = (char)(i &
0xFF);
}
} else if (op == 1) {
if (ptrs[idx]) {
mm_free(ptrs[idx]);
ptrs[idx] = NULL;
}
} else {
// realloc
if (ptrs[idx]) {
size_t size = rand() % 512;
void *p = mm_realloc(ptrs[idx], size);
ptrs[idx] = p;
} else {
// si no hay puntero, hacer malloc
size_t size = rand() % 512;
ptrs[idx] = mm_malloc(size);
}
}
}
allocator_stats();
allocator_destroy();
return 0;
}