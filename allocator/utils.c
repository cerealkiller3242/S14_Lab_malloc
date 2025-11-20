#include "utils.h"
#include <stdlib.h>
#include <stdio.h>
size_t align(size_t size) {
return (size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
}
void fail(const char *msg) {
fprintf(stderr, "ERROR: %s\n", msg);
exit(EXIT_FAILURE);
}