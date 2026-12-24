// SPDX-License-Identifier: GPL-3.0-only
#include "guard/pipe_server.h"
#include "core/pipe_name.h"
#include <windows.h>
#include <sddl.h>
#include <atomic>
#include <list>
#include <mutex>
#include <thread>
#include <utility>

// Fiecare client are firul lui, care citește comenzile și scrie. Trimiterea lasă doar ultimul mesaj într-un loc al clientului:
// un client blocat își ține pe loc numai firul lui, niciodată alarmele, iar după o secundă fără să citească e deconectat.
using Line = std::shared_ptr<const std::string>;
struct Client {
  HANDLE h, fresh = CreateEventW(nullptr, FALSE, FALSE, nullptr); std::mutex m; Line next; std::atomic<bool> done{false}; std::thread t;
  Client(HANDLE p) : h(p) {}
  ~Client() { if (t.joinable()) t.join(); CloseHandle(h); CloseHandle(fresh); }
  void put(Line l) { { std::lock_guard g(m); next = std::move(l); } SetEvent(fresh); }
  Line take() { std::lock_guard g(m); return std::exchange(next, nullptr); }
};
struct PipeServer::Impl {
  std::wstring name; std::function<void(Command)> cb; HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr), first = INVALID_HANDLE_VALUE;
  std::mutex m; std::list<std::shared_ptr<Client>> clients; Line last; std::thread acc;
  HANDLE make(bool is_first) {
    auto sd = L"D:P(A;;GA;;;" + current_sid() + L")"; SECURITY_ATTRIBUTES sa{sizeof sa}; if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(sd.c_str(), SDDL_REVISION_1, &sa.lpSecurityDescriptor, nullptr)) return INVALID_HANDLE_VALUE;
    HANDLE h = CreateNamedPipeW(name.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | (is_first ? FILE_FLAG_FIRST_PIPE_INSTANCE : 0), PIPE_TYPE_BYTE | PIPE_REJECT_REMOTE_CLIENTS, 8, 65536, 65536, 0, &sa); LocalFree(sa.lpSecurityDescriptor); return h;
  }
  void serve(Client* c) {
    HANDLE in = CreateEventW(nullptr, TRUE, FALSE, nullptr), out = CreateEventW(nullptr, TRUE, FALSE, nullptr); char b[4096]; LineReader r; OVERLAPPED ro{}, wo{}; Line line; ULONGLONG until = 0; DWORD n = 0; bool reading = false;
    for (;;) {
      if (!reading) { ro = {}; ro.hEvent = in; ResetEvent(in); if (!ReadFile(c->h, b, sizeof b, nullptr, &ro) && GetLastError() != ERROR_IO_PENDING) break; reading = true; }
      if (!line && (line = c->take())) { wo = {}; wo.hEvent = out; ResetEvent(out); until = GetTickCount64() + 1000; if (!WriteFile(c->h, line->data(), DWORD(line->size()), nullptr, &wo) && GetLastError() != ERROR_IO_PENDING) { line = nullptr; break; } }
      HANDLE w[] = {stop, in, line ? out : c->fresh}; auto now = GetTickCount64(); DWORD k = WaitForMultipleObjects(3, w, FALSE, !line ? INFINITE : now < until ? DWORD(until - now) : 0);
      if (k == WAIT_OBJECT_0 + 1) { reading = false; if (!GetOverlappedResult(c->h, &ro, &n, FALSE) || !n) break; r.feed({b, n}, [&](const std::string& l) { if (auto q = decode_command(l)) cb(*q); }); }
      else if (k == WAIT_OBJECT_0 + 2) { if (line) { bool ok = GetOverlappedResult(c->h, &wo, &n, FALSE); line = nullptr; if (!ok) break; } }
      else break;  // oprire, sau clientul nu a citit la timp
    }
    CancelIoEx(c->h, nullptr); if (reading) GetOverlappedResult(c->h, &ro, &n, TRUE); if (line) GetOverlappedResult(c->h, &wo, &n, TRUE);
    CloseHandle(in); CloseHandle(out); DisconnectNamedPipe(c->h); c->done = true;
  }
  void sweep(std::shared_ptr<Client> add = nullptr) {  // eliberează locurile celor plecați sau deconectați; firele lor se închid în afara lacătului
    std::list<std::shared_ptr<Client>> gone; std::lock_guard l(m); for (auto i = clients.begin(); i != clients.end();) { auto k = i++; if ((*k)->done) gone.splice(gone.end(), clients, k); }
    if (add) { if (last) add->put(last); clients.push_back(std::move(add)); }
  }
  void accept() {
    HANDLE h = first, ev = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    for (;;) {
      if (h == INVALID_HANDLE_VALUE) { if (WaitForSingleObject(stop, 500) == WAIT_OBJECT_0) break; sweep(); h = make(false); continue; }
      OVERLAPPED o{}; o.hEvent = ev; ResetEvent(ev); bool ok = ConnectNamedPipe(h, &o); DWORD e = ok ? 0 : GetLastError(), n;
      if (e == ERROR_IO_PENDING) { HANDLE w[] = {stop, ev}; if (WaitForMultipleObjects(2, w, FALSE, INFINITE) == WAIT_OBJECT_0) { CancelIoEx(h, &o); GetOverlappedResult(h, &o, &n, TRUE); CloseHandle(h); break; } ok = GetOverlappedResult(h, &o, &n, FALSE); }
      else ok = ok || e == ERROR_PIPE_CONNECTED;
      if (WaitForSingleObject(stop, 0) == WAIT_OBJECT_0) { CloseHandle(h); break; }
      if (!ok) { CloseHandle(h); h = make(false); continue; }
      auto c = std::make_shared<Client>(h); sweep(c);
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
void PipeServer::broadcast(const std::string& s) { auto l = std::make_shared<const std::string>(s + "\n"); std::lock_guard g(p_->m); p_->last = l; for (auto& x : p_->clients) x->put(l); }
