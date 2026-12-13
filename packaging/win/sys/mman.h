#pragma once
#include <sys/types.h>
#define MAP_FIXED 16
#define MAP_FAILED ((void *)-1)
#define MAP_PRIVATE 2
#define MAP_SHARED 1
#define MAP_ANONYMOUS 32
#define PROT_READ 1
#define PROT_WRITE 2
#define MADV_DONTNEED 4
void *mmap(void *, size_t, int, int, int, off_t);
int munmap(void *, size_t);
int madvise(void *, size_t, int);
