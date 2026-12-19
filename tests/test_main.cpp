#include "check.h"
#include "raylib.h"

std::vector<TestCase>& TestRegistry() {
    static std::vector<TestCase> tests;
    return tests;
}
int g_checkFailures = 0;

int main() {
    SetTraceLogLevel(LOG_NONE);
    int failedTests = 0;
    for (const TestCase& t : TestRegistry()) {
        int before = g_checkFailures;
        t.fn();
        bool ok = g_checkFailures == before;
        if (!ok) failedTests++;
        std::printf("%s %s\n", ok ? "PASS" : "FAIL", t.name);
    }
    std::printf("%zu tests, %d failed\n", TestRegistry().size(), failedTests);
    return failedTests ? 1 : 0;
}
