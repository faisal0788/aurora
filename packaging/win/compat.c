/* Windows support for the SDL host. Guest pages have to be reserved at
 * their requested addresses. Keep the host PE image well clear of them. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <io.h>
#include <fcntl.h>
#include "compat.h"
#include "sys/mman.h"

static char *normalize(char *path) {
    if (path) for (char *p = path; *p; ++p) if (*p == '\\') *p = '/';
    return path;
}
char *realpath(const char *name, char *out) {
    if (_access(name, 0)) return NULL;
    return normalize(_fullpath(out, name, PATH_MAX));
}
ssize_t readlink(const char *path, char *out, size_t n) {
    if (strcmp(path, "/proc/self/exe")) return -1;
    DWORD k = GetModuleFileNameA(NULL, out, n);
    if (!k || k >= n) return -1;
    normalize(out);
    return (ssize_t)k;
}
void *mmap(void *addr, size_t n, int prot, int flags, int fd, off_t offset) {
    (void)prot;
    if (flags & MAP_ANONYMOUS) {
        extern char aurora_image[];
        if (addr == aurora_image && n <= 0x810000) return addr;
        void *p = VirtualAlloc(addr, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        return p ? p : MAP_FAILED;
    }
    /* The host reserves the destination before mapping a game archive. */
    if (!(flags & MAP_FIXED) || !addr || fd < 0) return MAP_FAILED;
    long pos = _tell(fd);
    if (pos < 0 || _lseek(fd, offset, SEEK_SET) < 0) return MAP_FAILED;
    size_t count = 0;
    while (count < n) {
        int got = _read(fd, (char *)addr + count, n - count);
        if (got <= 0) break;
        count += got;
    }
    _lseek(fd, pos, SEEK_SET);
    return count == n ? addr : MAP_FAILED;
}
int munmap(void *addr, size_t n) {
    return VirtualFree(addr, 0, MEM_RELEASE) ? 0 : -1;
}
int madvise(void *addr, size_t n, int advice) {
    memset(addr, 0, n);
    return 0;
}
int au_futimens(int fd, const struct timespec *ts) {
    FILETIME ft[2];
    for (int i=0; i<2; ++i) {
        ULARGE_INTEGER ticks;
        ticks.QuadPart=((unsigned long long)ts[i].tv_sec+11644473600ULL)*10000000ULL + ts[i].tv_nsec/100;
        ft[i].dwLowDateTime=ticks.LowPart;
        ft[i].dwHighDateTime=ticks.HighPart;
    }
    return SetFileTime((HANDLE)_get_osfhandle(fd), NULL,
            ts[0].tv_nsec<0 ? NULL : ft, ts[1].tv_nsec<0 ? NULL : ft+1) ? 0 : -1;
}

/* Reserve the full 1.001 image interval before Windows places the main
 * thread stack, heap or dependent DLLs. No game bytes are stored here. */
__asm__(".section .auguest,\"bw\"\n"
        ".globl _aurora_image\n"
        "_aurora_image:\n"
        ".space 0x810000\n"
        ".text\n");
