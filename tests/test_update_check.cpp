#include <cassert>
#include "update_check.h"

int main() {
    assert(isNewerVersion("0.6.10", "0.6.9"));
    assert(isNewerVersion("1.0.0", "0.9.9"));
    assert(!isNewerVersion("0.6.14", "0.6.14"));
    assert(!isNewerVersion("0.6.14", "0.6.17"));
    assert(!isNewerVersion("0.7", "0.6.17"));
    assert(!isNewerVersion("0.7.0x", "0.6.17"));
    assert(validReleaseVersion("0.6.40"));
    assert(!validReleaseVersion("0.06.40"));
    assert(!validReleaseVersion("../0.6.40"));
    assert(!validReleaseVersion("0.6.40/"));
    assert(!validReleaseVersion("+0.6.40"));
    assert(!validReleaseVersion("0.6.400000"));
    assert(!validReleaseVersion("0.6"));
    assert(!validReleaseVersion(""));
    assert(!validReleaseVersion(nullptr));
}
