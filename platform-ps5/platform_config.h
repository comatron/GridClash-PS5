#pragma once
#include <stdlib.h> // alloca
#include <stddef.h>
#define PTHREAD_NO_RENAME

#ifdef __cplusplus
extern "C" {
#endif
// FreeBSD userland types/functions the PS5 payload SDK headers do not declare.
typedef void (*sighandler_t)(int);
int getentropy(void *buffer, size_t length);
#ifdef __cplusplus
}
#endif
