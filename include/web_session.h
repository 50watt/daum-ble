#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace daum {
// RAM-only browser sessions. Password changes invalidate every previous session.
class WebSessions {
public:
    static constexpr uint64_t idleMs=12ULL*60*60*1000;
    static constexpr size_t capacity=4, tokenSize=32;
    static bool cookieToken(const char* cookie, char (&out)[tokenSize+1]) {
        out[0]='\0';
        bool found=false;
        while (*cookie) {
            while (*cookie==' ' || *cookie=='\t' || *cookie==';') ++cookie;
            const char* end=strchr(cookie,';');
            if (!end) end=cookie+strlen(cookie);
            constexpr char key[]="daum_session=";
            constexpr size_t n=sizeof(key)-1;
            if (size_t(end-cookie)>=n && memcmp(cookie,key,n)==0) {
                if (found || size_t(end-cookie)!=n+tokenSize) return false;
                for (size_t i=0;i<tokenSize;++i) {
                    const char c=cookie[n+i];
                    if (!((c>='0' && c<='9') || (c>='a' && c<='f'))) return false;
                }
                memcpy(out,cookie+n,tokenSize);
                out[tokenSize]='\0';
                found=true;
            }
            cookie=end;
        }
        return found;
    }
    void add(const char* token,uint64_t now,uint32_t generation) {
        if (strlen(token)!=tokenSize) return;
        size_t slot=0;
        for (size_t i=0;i<capacity;++i) {
            if (!valid(slots[i],now,generation)) { slot=i; break; }
            if (slots[i].seen<slots[slot].seen) slot=i;
        }
        memcpy(slots[slot].token,token,tokenSize+1);
        slots[slot].seen=now;
        slots[slot].generation=generation;
    }
    bool check(const char* token,uint64_t now,uint32_t generation) {
        if (strlen(token)!=tokenSize) return false;
        for (auto& s:slots) {
            if (!valid(s,now,generation)) { s.token[0]='\0'; continue; }
            if (memcmp(s.token,token,tokenSize)==0) { s.seen=now; return true; }
        }
        return false;
    }
    void remove(const char* token) {
        if (strlen(token)!=tokenSize) return;
        for (auto& s:slots)
            if (memcmp(s.token,token,tokenSize)==0) s.token[0]='\0';
    }
private:
    struct Session { char token[tokenSize+1]{}; uint64_t seen=0; uint32_t generation=0; };
    Session slots[capacity]{};
    static bool valid(const Session& s,uint64_t now,uint32_t generation) {
        return s.token[0] && s.generation==generation && now>=s.seen && now-s.seen<idleMs;
    }
};
}
