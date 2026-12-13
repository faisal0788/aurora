#pragma once
#include <stddef.h>
#include <unistd.h>
char *realpath(const char *, char *);
ssize_t readlink(const char *, char *, size_t);
#include <time.h>
int au_futimens(int, const struct timespec *);
#ifndef localtime_r
#define localtime_r(t, result) (localtime_s((result),(t)) ? NULL : (result))
#endif
