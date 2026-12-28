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


// Canonical release paths allow only three bounded decimal components.
inline bool validReleaseVersion(const char* version) {
    if (!version) return false;
    for (int component=0;component<3;++component) {
        int digits=0;
        const char* start=version;
        while (*version>='0' && *version<='9') { ++digits; ++version; }
        if (!digits || digits>5 || (digits>1 && *start=='0')) return false;
        if (component<2) { if (*version!='.') return false; ++version; }
    }
    return *version=='\0';
}
