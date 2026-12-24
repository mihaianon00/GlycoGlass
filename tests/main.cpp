// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include <windows.h>
#include <crtdbg.h>
#include <cstdlib>
#include <exception>
// O greșeală din teste se scrie în jurnal; nu deschide niciodată o fereastră pe ecran.
static void no_windows() {
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX); _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT); _set_error_mode(_OUT_TO_STDERR);
#ifdef _DEBUG
  for (int k : {_CRT_WARN, _CRT_ERROR, _CRT_ASSERT}) { _CrtSetReportMode(k, _CRTDBG_MODE_FILE); _CrtSetReportFile(k, _CRTDBG_FILE_STDERR); }
#endif
  auto stop = [](const char* why) { std::printf("PICA programul de test s-a oprit: %s\n", why); std::fflush(stdout); _exit(3); }; static auto s = stop;
  _set_invalid_parameter_handler([](const wchar_t*, const wchar_t*, const wchar_t*, unsigned, uintptr_t) { s("acces in afara listei"); }); std::set_terminate([] { s("exceptie neprinsa"); });
}
int main(int argc, char** argv) {
  no_windows(); AddVectoredExceptionHandler(1, [](EXCEPTION_POINTERS* e) -> LONG { if (e->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || e->ExceptionRecord->ExceptionCode == EXCEPTION_STACK_OVERFLOW) { std::printf("PICA cadere %lx la +%llx\n", e->ExceptionRecord->ExceptionCode, (unsigned long long)(uintptr_t(e->ExceptionRecord->ExceptionAddress) - uintptr_t(GetModuleHandleW(nullptr)))); std::fflush(stdout); } return EXCEPTION_CONTINUE_SEARCH; }); std::string f = argc > 1 ? argv[1] : "";
  int n = 0, bad = 0;
  for (auto& t : all_tests()) {
    if (!f.empty() && std::string(t.name).find(f) == std::string::npos && std::string(t.file).find(f + ".") == std::string::npos) continue;
    ++n; int before = g_failed;
    try { t.fn(); } catch (const std::exception& e) { ++g_failed; std::printf("  EXCEPTIE %s\n", e.what()); } catch (...) { ++g_failed; std::printf("  EXCEPTIE\n"); }
    if (g_failed != before) { ++bad; std::printf("PICA %s\n", t.name); }
  }
  std::printf("%d teste, %d picate, %d sarite\n", n, bad, g_skipped);
  return n == 0 || bad ? 1 : 0;
}
