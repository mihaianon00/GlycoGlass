// SPDX-License-Identifier: GPL-3.0-only
#include "app/pipe_client.h"
#include <windows.h>
#include <atomic>
#include <mutex>
#include <thread>
struct PipeClient::Impl {
  std::wstring name; HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr), wev = CreateEventW(nullptr, TRUE, FALSE, nullptr), h = INVALID_HANDLE_VALUE;
  std::mutex m, wm; std::function<void(const Snapshot&)> cb; std::optional<Snapshot> last; std::atomic<bool> up{false}; std::thread t;
  void run() {
    HANDLE ev = CreateEventW(nullptr, TRUE, FALSE, nullptr); char b[16384];
    while (WaitForSingleObject(stop, 0) != WAIT_OBJECT_0) {
      HANDLE p = CreateFileW(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, nullptr);
      if (p == INVALID_HANDLE_VALUE) { WaitForSingleObject(stop, 500); continue; }
      { std::lock_guard l(wm); h = p; } up = true; LineReader r;
      for (;;) {
        OVERLAPPED o{}; o.hEvent = ev; ResetEvent(ev); DWORD n = 0;
        if (!ReadFile(p, b, sizeof b, nullptr, &o) && GetLastError() != ERROR_IO_PENDING) break;
        HANDLE w[] = {stop, ev}; if (WaitForMultipleObjects(2, w, FALSE, INFINITE) == WAIT_OBJECT_0) { CancelIoEx(p, &o); GetOverlappedResult(p, &o, &n, TRUE); break; }
        if (!GetOverlappedResult(p, &o, &n, FALSE) || !n) break;
        r.feed({b, n}, [&](const std::string& s) { if (auto x = decode_snapshot(s)) { std::lock_guard l(m); if (cb) { cb(*x); last.reset(); } else last = std::move(x); } });
      }
      up = false; { std::lock_guard l(wm); h = INVALID_HANDLE_VALUE; } CloseHandle(p);
    }
    CloseHandle(ev);
  }
};
PipeClient::PipeClient(std::wstring n) : p_(std::make_shared<Impl>()) { p_->name = std::move(n); p_->t = std::thread([p = p_.get()] { p->run(); }); }
PipeClient::~PipeClient() { SetEvent(p_->stop); p_->t.join(); CloseHandle(p_->stop); CloseHandle(p_->wev); }
void PipeClient::on_snapshot(std::function<void(const Snapshot&)> f) { std::lock_guard l(p_->m); p_->cb = std::move(f); if (p_->last && p_->cb) { p_->cb(*p_->last); p_->last.reset(); } }
bool PipeClient::connected() const { return p_->up; }
void PipeClient::send(Command c) {
  auto s = encode(c) + "\n"; std::lock_guard l(p_->wm); if (p_->h == INVALID_HANDLE_VALUE) return; OVERLAPPED o{}; o.hEvent = p_->wev; ResetEvent(p_->wev); DWORD n;
  if (!WriteFile(p_->h, s.data(), DWORD(s.size()), nullptr, &o) && GetLastError() != ERROR_IO_PENDING) return;
  if (WaitForSingleObject(p_->wev, 1000) != WAIT_OBJECT_0) CancelIoEx(p_->h, &o); GetOverlappedResult(p_->h, &o, &n, TRUE);
}
