#pragma once
// Tiny test harness so the project has no dependencies.
#include <cstdio>
#include <vector>

struct TestCase {
    const char* name;
    void (*fn)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}
inline int& failures() {
    static int f = 0;
    return f;
}
struct Registrar {
    Registrar(const char* n, void (*f)()) { registry().push_back({n, f}); }
};

#define TEST(name)                                  \
    static void name();                             \
    static Registrar registrar_##name(#name, name); \
    static void name()

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::printf("    FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++failures();                                                \
        }                                                                \
    } while (0)

// Prints both values on failure. Integers and enums only.
#define CHECK_EQ(a, b)                                                          \
    do {                                                                        \
        auto va = static_cast<long long>(a);                                    \
        auto vb = static_cast<long long>(b);                                    \
        if (va != vb) {                                                         \
            std::printf("    FAIL %s:%d  %s == %s  (got %lld, want %lld)\n",    \
                        __FILE__, __LINE__, #a, #b, va, vb);                    \
            ++failures();                                                       \
        }                                                                       \
    } while (0)
