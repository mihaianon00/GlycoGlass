// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include "core/theme.h"
#include "ui/layered.h"
#include <atomic>
#include <functional>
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
struct FrameFacts { bool visible = true, caption = true, menu = true, tool = false, ours = false, small = false, full = false; }; bool wants_dots(const FrameFacts&);
class Frames {
 public:
  Frames(); ~Frames(); void set(const Settings&, const Theme&); void front(HWND, const std::vector<HWND>& all, bool full_screen); void stop();
  HWND hwnd() const { return w_.hwnd(); } void other_process(bool on) { pretend_ = on; }  // pretend: în probe, fereastra de probă e din același proces
 private:
  static void CALLBACK event(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD); void place(); void act(int kind); std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM); void paint(HWND, bool on); void ask(HWND, RectI frame, int drawn, int bottom); void soon(); static Frames* self_;
  Layered w_; std::vector<HWINEVENTHOOK> hooks_; std::vector<HWND> done_; Theme t_; OtherSettings o_; HWND front_ = nullptr; bool full_ = false, dragging_ = false, pretend_ = false; RectI at_{}; std::vector<Spot> spots_; bool in_ = false; int hot_ = -1, down_ = -1; float s_ = 1; HWND asked_ = nullptr; bool reach_ = true, zoom_ = false, plain_ = false; std::string drawn_; Buttons got_; struct Job { std::atomic<bool> done = false; std::optional<Asked> got; }; std::shared_ptr<Job> job_; ULONGLONG got_at_ = 0, seen_ = 0; UINT_PTR later_ = 0;
};
void own_cursor(bool on, const Theme&);  // cursorul nostru; oprit = cel ales în Windows
