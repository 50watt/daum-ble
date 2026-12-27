#include "web_session.h"
#include <cassert>
#include <cstring>

int main() {
    using daum::WebSessions;
    const char* a="0123456789abcdef0123456789abcdef";
    const char* b="1123456789abcdef0123456789abcdef";
    char token[WebSessions::tokenSize+1];
    assert(WebSessions::cookieToken("foo=bar; daum_session=0123456789abcdef0123456789abcdef; x=1",token));
    assert(strcmp(token,a)==0);
    assert(!WebSessions::cookieToken("not_daum_session=0123456789abcdef0123456789abcdef",token));
    assert(!WebSessions::cookieToken("daum_session=0123456789abcdef0123456789abcdeg",token));
    assert(!WebSessions::cookieToken("daum_session=0123456789abcdef0123456789abcdef; daum_session=0123456789abcdef0123456789abcdef",token));
    assert(!WebSessions::cookieToken(" ; ",token));
    WebSessions sessions;
    sessions.add(a,100,1);
    sessions.add(b,200,1);
    assert(sessions.check(a,300,1));
    assert(!sessions.check(a,301,2));
    assert(!sessions.check(b,302,2));
    sessions.add(a,400,2);
    sessions.add(b,500,2);
    sessions.remove(a);
    assert(!sessions.check(a,600,2));
    assert(sessions.check(b,600,2));
    assert(!sessions.check(b,600+WebSessions::idleMs,2));
    sessions.add(a,700,2);
    assert(sessions.check(a,700+WebSessions::idleMs-1,2));
    assert(sessions.check(a,700+WebSessions::idleMs,2));
}
