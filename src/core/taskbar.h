// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/geometry.h"
#include <windows.h>
#include <functional>
#include <string>
// Bara Windows: o ascundem numai cât rulăm și nu îi schimbăm setarea salvată.
// Semnul și spațiul inițial stau chiar pe fereastra ei, așa că paznicul le găsește și după ce app.exe a căzut.
class Taskbar {
 public:
  struct Desk { std::function<RectI()> get; std::function<void(RectI, bool tell)> set; };  // tell: anunță și celelalte programe
  explicit Taskbar(int owner, std::wstring cls = L"Shell_TrayWnd", Desk desk = real_desk());  // owner: 1 programul adevărat, 2 demo
  bool hide(RectI work);     // se poate chema de câte ori e nevoie; spațiul inițial se ține minte o singură dată
  bool hidden_by_us() const;
  void peek(bool show);      // o arată puțin, fără să renunțe la ea
  void restore();
  HWND hwnd() const { return FindWindowW(cls_.c_str(), nullptr); }
  static Desk real_desk();
 private:
  int owner_; std::wstring cls_; Desk desk_;
};
// Iconițele de pe biroul Windows: li se ascunde fereastra, exact ca la „Arată pictogramele de pe desktop”. Locurile lor nu se ating.
class WindowsIcons {
 public:
  explicit WindowsIcons(int owner, std::function<HWND()> find = desktop_icons, const wchar_t* mark = L"DL.icoane") : owner_(owner), find_(std::move(find)), mark_(mark) {}
  bool hide(); void restore(); bool hidden_by_us() const; bool came_back() const;  // came_back: o ascunsesem, dar s-a arătat singură; hide: dacă omul le avea deja ascunse din Windows, nu le atingem
  static HWND desktop_icons();
 private:
  int owner_; std::function<HWND()> find_; const wchar_t* mark_;
};
inline constexpr wchar_t kDexMark[] = L"DL.dexmate"; HWND dexmate_window();  // widgetul DexMate, dacă rulează; programul lui merge mai departe și când fereastra e ascunsă
struct SecondView { bool wanted = false, windows_mode = false, guard_lost = false, alarm = false; int64_t age_ms = -1; bool hide() const { return wanted && !windows_mode && !guard_lost && !alarm && age_ms >= 0 && age_ms < 10 * 60'000; } static bool wish(bool quiet, bool wizard, bool setup_done) { return quiet && (!wizard || setup_done); } };  // wish: la prima pornire DexMate rămâne la vedere; „Conectare” și configurarea făcută din nou nu îl aduc înapoi
// a doua sursă dispare numai cât a noastră e proaspătă și liniștită
void plain_windows();  // cursorul și ramele ferestrelor, cum erau: dacă programul a căzut înainte să le pună la loc
// Paznicul readuce bara dacă programul a căzut sau nu mai răspunde de trei verificări la rând.
class TaskbarWatch { public: bool should_restore(bool hidden, bool app_running, bool app_hung) { if (!hidden) { hung_ = 0; return false; } if (!app_running) return true; hung_ = app_hung ? hung_ + 1 : 0; return hung_ >= 3; } private: int hung_ = 0; };
