// SPDX-License-Identifier: GPL-3.0-only
#include "guard/pipe_server.h"
#include "core/pipe_name.h"
#include <windows.h>
#include <sddl.h>
#include <atomic>
#include <list>
#include <mutex>
#include <thread>

struct Client {
  HANDLE h, ev; std::mutex w; std::atomic<bool> done{false}; std::thread t;
  Client(HANDLE p) : h(p), ev(CreateEventW(nullptr, TRUE, FALSE, nullptr)) {}
  ~Client() { if (t.joinable()) t.join(); CloseHandle(h); CloseHandle(ev); }
  void write(const std::string& s) {  // un client blocat nu are voie să țină pe loc alarmele
    std::lock_guard l(w); if (done) return; OVERLAPPED o{}; o.hEvent = ev; DWORD n; ResetEvent(ev);
    if (!WriteFile(h, s.data(), DWORD(s.size()), nullptr, &o) && GetLastError() != ERROR_IO_PENDING) { done = true; return; }
    if (WaitForSingleObject(ev, 1000) != WAIT_OBJECT_0) { CancelIoEx(h, &o); GetOverlappedResult(h, &o, &n, TRUE); done = true; DisconnectNamedPipe(h); return; }
    if (!GetOverlappedResult(h, &o, &n, FALSE)) done = true;
  }
};
struct PipeServer::Impl {
  std::wstring name; std::function<void(Command)> cb; HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr), first = INVALID_HANDLE_VALUE;
  std::mutex m; std::list<std::shared_ptr<Client>> clients; std::string last; std::thread acc;
  HANDLE make(bool is_first) {
    auto sd = L"D:P(A;;GA;;;" + current_sid() + L")"; SECURITY_ATTRIBUTES sa{sizeof sa}; if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(sd.c_str(), SDDL_REVISION_1, &sa.lpSecurityDescriptor, nullptr)) return INVALID_HANDLE_VALUE;
    HANDLE h = CreateNamedPipeW(name.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | (is_first ? FILE_FLAG_FIRST_PIPE_INSTANCE : 0), PIPE_TYPE_BYTE | PIPE_REJECT_REMOTE_CLIENTS, 8, 65536, 65536, 0, &sa); LocalFree(sa.lpSecurityDescriptor); return h;
  }
  void serve(Client* c) {
    HANDLE ev = CreateEventW(nullptr, TRUE, FALSE, nullptr); char b[4096]; LineReader r;
    while (!c->done) {
      OVERLAPPED o{}; o.hEvent = ev; ResetEvent(ev); DWORD n = 0;
      if (!ReadFile(c->h, b, sizeof b, nullptr, &o) && GetLastError() != ERROR_IO_PENDING) break;
      HANDLE w[] = {stop, ev}; if (WaitForMultipleObjects(2, w, FALSE, INFINITE) == WAIT_OBJECT_0) { CancelIoEx(c->h, &o); GetOverlappedResult(c->h, &o, &n, TRUE); break; }
      if (!GetOverlappedResult(c->h, &o, &n, FALSE) || !n) break;
      r.feed({b, n}, [&](const std::string& l) { if (auto k = decode_command(l)) cb(*k); });
    }
    CloseHandle(ev); c->done = true; DisconnectNamedPipe(c->h);
  }
  void accept() {
    HANDLE h = first, ev = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    for (;;) {
      if (h == INVALID_HANDLE_VALUE) { if (WaitForSingleObject(stop, 500) == WAIT_OBJECT_0) break; h = make(false); continue; }
      OVERLAPPED o{}; o.hEvent = ev; ResetEvent(ev); bool ok = ConnectNamedPipe(h, &o); DWORD e = ok ? 0 : GetLastError(), n;
      if (e == ERROR_IO_PENDING) { HANDLE w[] = {stop, ev}; if (WaitForMultipleObjects(2, w, FALSE, INFINITE) == WAIT_OBJECT_0) { CancelIoEx(h, &o); GetOverlappedResult(h, &o, &n, TRUE); CloseHandle(h); break; } ok = GetOverlappedResult(h, &o, &n, FALSE); }
      else ok = ok || e == ERROR_PIPE_CONNECTED;
      if (WaitForSingleObject(stop, 0) == WAIT_OBJECT_0) { CloseHandle(h); break; }
      if (!ok) { CloseHandle(h); h = make(false); continue; }
      auto c = std::make_shared<Client>(h); std::string hello;
      { std::lock_guard l(m); clients.remove_if([](auto& x) { return x->done.load(); }); clients.push_back(c); hello = last; }
      if (!hello.empty()) c->write(hello);
      c->t = std::thread([this, k = c.get()] { serve(k); });  // Client așteaptă firul înainte să dispară
      h = make(false);
    }
    CloseHandle(ev);
  }
};
PipeServer::PipeServer(std::wstring n, std::function<void(Command)> cb) : p_(std::make_shared<Impl>()) {
  p_->name = std::move(n); p_->cb = std::move(cb);
  for (int i = 0; i < 40 && (p_->first = p_->make(true)) == INVALID_HANDLE_VALUE; ++i) Sleep(50);
  if (ok()) p_->acc = std::thread([p = p_.get()] { p->accept(); });
}
PipeServer::~PipeServer() { SetEvent(p_->stop); if (p_->acc.joinable()) p_->acc.join(); p_->clients.clear(); CloseHandle(p_->stop); }
bool PipeServer::ok() const { return p_->first != INVALID_HANDLE_VALUE; }
void PipeServer::broadcast(const std::string& s) {
  std::list<std::shared_ptr<Client>> c; { std::lock_guard l(p_->m); p_->last = s + "\n"; c = p_->clients; }
  for (auto& x : c) x->write(s + "\n");
}
