// Tiny test framework: TEST(name) { CHECK(cond); }  — run with `make test`.
#pragma once
#include <cstdio>
#include <vector>

struct TestCase { const char* name; void (*fn)(); };
std::vector<TestCase>& TestRegistry();
extern int g_checkFailures;

struct TestRegistrar {
    TestRegistrar(const char* name, void (*fn)()) { TestRegistry().push_back({ name, fn }); }
};

#define TEST(name)                                         \
    static void test_##name();                             \
    static TestRegistrar registrar_##name(#name, test_##name); \
    static void test_##name()

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            g_checkFailures++;                                             \
            std::printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                  \
    } while (0)

#define CHECK_NEAR(a, b) CHECK(((a) - (b)) < 0.01f && ((b) - (a)) < 0.01f)
