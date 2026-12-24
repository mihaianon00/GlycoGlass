// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include "core/theme.h"
#include "ui/layered.h"
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>
// Ferestrele celorlalte programe: rama în culorile temei și butoanele din dreapta colorate. Nu punem nimic în ele: rama o colorează Windows, iar bulinele stau într-o fereastră a noastră, peste butoanele adevărate. Mouse-ul rămâne la noi, ca butonul de dedesubt să nu-și aprindă pătratul roșu. Unde sunt butoanele întrebăm programul: Windows spune aceeași înălțime la toate, dar Terminalul, Chrome și altele și le desenează singure, mai înalte.
int dots_in(int width_px, float scale);  // câte butoane sunt: 1, 2 sau 3; 0 = nu seamănă cu butoanele Windows
int dot_at(float x, float w, int n); int dot_kind(int n, int i);  // peste ce bulină e mouse-ul (-1: niciuna); ce face ea: 0 micșorează, 1 mărește, 2 închide
struct Spot { int x = 0, w = 0, kind = 0; bool operator==(const Spot&) const = default; };  // un buton adevărat: de unde începe, cât e de lat, ce face
struct Buttons { int top = 0, bottom = 0; std::vector<Spot> spots; bool sure = false; bool operator==(const Buttons&) const = default; };  // față de colțul din dreapta sus al ramei (x e negativ); sure: programul a spus el însuși unde sunt; altfel bottom e cât ține bara lui de titlu
Buttons find_buttons(const std::function<int(int x, int y)>& hit, RectI frame, float scale);  // hit: răspunsul la WM_NCHITTEST, sub 0 = nu răspunde
struct Asked { Buttons b; bool plain = false; }; std::optional<Asked> ask_buttons(HWND, RectI frame, int drawn, int bottom, float scale);  // gol: programul nu a răspuns la timp; plain: butoanele le desenează Windows
bool old_frame(const Buttons&, int drawn, int classic); std::vector<Spot> drawn_spots(int n, float scale);  // rama obișnuită Windows răspunde cu lățimea veche (classic), deși desenează butoane de 46
int spot_at(const std::vector<Spot>&, int x); bool draws_own_buttons(const wchar_t* window_class);
struct FrameFacts { bool visible = true, caption = true, menu = true, tool = false, ours = false, small = false, full = false, own = false; }; bool wants_dots(const FrameFacts&);  // own: programul își desenează singur butoanele; unele (Claude, de pildă) nu mai au meniul de sistem, dar răspund unde sunt butoanele
class Frames {  // fiecare fereastră are bulinele ei; la cea din față stau deasupra tuturor, la celelalte chiar deasupra ferestrei lor, ca o fereastră pusă peste ea să le acopere și pe ele
 public:
  Frames(); ~Frames(); void set(const Settings&, const Theme&); void front(HWND, const std::vector<HWND>& all, bool full_screen); void stop();
  HWND hwnd(HWND window = nullptr) const { auto i = v_.find(window ? window : front_); return i == v_.end() ? nullptr : i->second->w.hwnd(); } int count() const; void other_process(bool on) { pretend_ = on; }  // hwnd: bulinele ferestrei; pretend: în probe, fereastra de probă e din același proces
 private:
  struct Job { std::atomic<bool> done = false; std::optional<Asked> got; };
  struct One { HWND h = nullptr; Layered w; RectI at{}; std::vector<Spot> spots; bool in = false, reach = true, zoom = false, plain = false; int hot = -1, down = -1; float s = 1; std::string drawn; Buttons got; std::shared_ptr<Job> job; ULONGLONG got_at = 0, seen = 0; };
  static void CALLBACK event(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD); void place(); void place(One&); void level(One&); void act(HWND, int kind); std::optional<LRESULT> msg(One&, HWND, UINT, WPARAM, LPARAM); void paint(HWND, bool on); void ask(One&, RectI frame, int drawn, int bottom); void soon(); static Frames* self_;
  std::map<HWND, std::unique_ptr<One>> v_; std::vector<HWINEVENTHOOK> hooks_; std::vector<HWND> done_; Theme t_; OtherSettings o_; HWND front_ = nullptr; bool full_ = false, dragging_ = false, pretend_ = false; UINT_PTR later_ = 0;
};
void own_cursor(bool on, const Theme&);  // cursorul nostru; oprit = cel ales în Windows
