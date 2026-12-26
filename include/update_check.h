#pragma once
#include <cstdio>

// True only if both are "a.b.c" and remote is newer than local.
inline bool isNewerVersion(const char* remote, const char* local) {
    unsigned r[3], l[3];
    char tail;
    if (std::sscanf(remote, "%u.%u.%u%c", &r[0], &r[1], &r[2], &tail) != 3 ||
        std::sscanf(local, "%u.%u.%u%c", &l[0], &l[1], &l[2], &tail) != 3) return false;
    for (int i = 0; i < 3; ++i)
        if (r[i] != l[i]) return r[i] > l[i];
    return false;
}
