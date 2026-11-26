#include <cstdio>

#include "test_harness.hpp"

int main() {
    int passed = 0, failed = 0;
    for (const auto& t : registry()) {
        int before = failures();
        t.fn();
        bool ok = failures() == before;
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", t.name);
        ok ? ++passed : ++failed;
    }
    std::printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
