// A tiny test so `ctest` has something to run.
// We'll add real tests (timer is monotonic, percentiles are correct) as we build.
#include <lt/version.hpp>
#include <cstdio>

int main() {
    if (lt::version_major != 0) {
        std::puts("FAIL: unexpected version");
        return 1;   // non-zero exit = test failed
    }
    std::puts("PASS");
    return 0;
}
