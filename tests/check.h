// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
struct TestCase { const char* name; const char* file; void (*fn)(); };
inline std::vector<TestCase>& all_tests() { static std::vector<TestCase> t; return t; }
inline int g_failed = 0, g_skipped = 0;
inline bool reg_test(const char* n, const char* f, void (*fn)()) { all_tests().push_back({n, f, fn}); return true; }
inline bool approx(double a, double b, double e = 1e-6) { return std::fabs(a - b) < e; }
#define TEST(name) static void t_##name(); static bool r_##name = reg_test(#name, __FILE__, t_##name); static void t_##name()
#define SKIP() do { ++g_skipped; return; } while (0)  // proba nu are ce verifica aici; se numără separat, nu ca trecută
#define CHECK(...) do { if (!(__VA_ARGS__)) { ++g_failed; std::printf("  PICA %s:%d  %s\n", __FILE__, __LINE__, #__VA_ARGS__); } } while (0)
