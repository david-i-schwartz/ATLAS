#pragma once
// igme/test.h -- a 40-line unit-test framework. TEST_CASE registers a function; CHECK records failures;
// igme::test::run() runs everything and returns the failure count (the process exit code).
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace igme { namespace test {
struct Case { const char* name; void (*fn)(); };
inline std::vector<Case>& cases() { static std::vector<Case> c; return c; }
inline int& failures() { static int f = 0; return f; }
inline const char*& currentCase() { static const char* c = ""; return c; }
struct Registrar { Registrar(const char* n, void (*f)()) { cases().push_back({ n, f }); } };
inline void fail(const std::string& what, const char* file, int line) {
    failures()++;
    std::printf("  FAIL %s  (%s:%d)  in %s\n", what.c_str(), file, line, currentCase());
}
inline int run() {
    int n = 0;
    for (auto& c : cases()) {
        currentCase() = c.name; int before = failures();
        c.fn(); n++;
        std::printf("%s %s\n", failures() == before ? "ok  " : "FAIL", c.name);
    }
    std::printf("---- %d cases, %d failures\n", n, failures());
    return failures();
}
}} // namespace igme::test

#define TEST_CASE(name) static void name##_fn(); static igme::test::Registrar name##_reg(#name, name##_fn); static void name##_fn()
#define CHECK(expr) do { if (!(expr)) igme::test::fail(#expr, __FILE__, __LINE__); } while (0)
#define CHECK_NEAR(a, b, eps) do { double _a = (a), _b = (b); if (std::fabs(_a - _b) > (eps)) igme::test::fail(std::string(#a " ~= " #b) + " (got " + std::to_string(_a) + " vs " + std::to_string(_b) + ")", __FILE__, __LINE__); } while (0)
