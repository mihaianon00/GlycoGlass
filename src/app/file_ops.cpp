// SPDX-License-Identifier: GPL-3.0-only
#include "app/file_ops.h"
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <winrt/base.h>
using winrt::com_ptr; namespace fs = std::filesystem;
static com_ptr<IShellItem> item(const std::wstring& p) { thread_local bool once = (CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED), true); (void)once; com_ptr<IShellItem> i; (void)SHCreateItemFromParsingName(p.c_str(), nullptr, IID_PPV_ARGS(i.put())); return i; }
template <class F> static bool work(HWND h, DWORD flags, F f) { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); com_ptr<IFileOperation> o; if (FAILED(CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(o.put())))) return false; o->SetOwnerWindow(h); o->SetOperationFlags(flags); if (!f(*o.get())) return false; BOOL stop = FALSE; return SUCCEEDED(o->PerformOperations()) && SUCCEEDED(o->GetAnyOperationsAborted(&stop)) && !stop; }
bool to_bin(HWND h, const Paths& v) { return !v.empty() && work(h, FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_WANTNUKEWARNING | FOFX_RECYCLEONDELETE | FOFX_ADDUNDORECORD, [&](IFileOperation& o) { bool any = false; for (auto& p : v) if (auto i = item(p)) any |= SUCCEEDED(o.DeleteItem(i.get(), nullptr)); return any; }); }
bool transfer(HWND h, const Paths& v, const fs::path& dir, bool move) { auto to = item(dir.wstring()); return to && !v.empty() && work(h, FOF_ALLOWUNDO | FOFX_ADDUNDORECORD | FOFX_NOMINIMIZEBOX, [&](IFileOperation& o) { bool any = false; for (auto& p : v) { if (move && fs::path(p).parent_path() == dir) continue; if (auto i = item(p)) any |= SUCCEEDED(move ? o.MoveItem(i.get(), to.get(), nullptr, nullptr) : (fs::path(p).parent_path() == dir ? o.SetOperationFlags(FOF_ALLOWUNDO | FOFX_ADDUNDORECORD | FOF_RENAMEONCOLLISION) : S_OK, o.CopyItem(i.get(), to.get(), nullptr, nullptr))); } return any; }); }
bool rename_file(HWND h, const fs::path& p, const std::wstring& n) { auto i = item(p.wstring()); return i && work(h, FOF_ALLOWUNDO | FOFX_ADDUNDORECORD, [&](IFileOperation& o) { return SUCCEEDED(o.RenameItem(i.get(), n.c_str(), nullptr)); }); }
bool make_folder(const fs::path& p) { return CreateDirectoryW(p.c_str(), nullptr) != FALSE; }
static UINT effect() { static UINT f = RegisterClipboardFormatW(CFSTR_PREFERREDDROPEFFECT); return f; }
bool copy_files(HWND h, const Paths& v, bool cut) {
  if (v.empty() || !OpenClipboard(h)) return false; EmptyClipboard(); std::wstring all; for (auto& p : v) all += p + L'\0'; all += L'\0'; bool ok = false;
  if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sizeof(DROPFILES) + all.size() * 2)) { auto* d = static_cast<DROPFILES*>(GlobalLock(g)); if (d) { *d = {}; d->pFiles = sizeof(DROPFILES); d->fWide = TRUE; memcpy(d + 1, all.data(), all.size() * 2); GlobalUnlock(g); } if (SetClipboardData(CF_HDROP, g)) ok = true; else GlobalFree(g); }
  if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, 4)) { if (auto* e = static_cast<DWORD*>(GlobalLock(g))) { *e = cut ? DROPEFFECT_MOVE : DROPEFFECT_COPY | DROPEFFECT_LINK; GlobalUnlock(g); } if (!SetClipboardData(effect(), g)) GlobalFree(g); } CloseClipboard(); return ok;
}
Paths pasted_files(HWND h, bool& cut) {
  Paths v; cut = false; if (!IsClipboardFormatAvailable(CF_HDROP) || !OpenClipboard(h)) return v; if (auto d = HDROP(GetClipboardData(CF_HDROP))) for (UINT i = 0, n = DragQueryFileW(d, ~0u, nullptr, 0); i < n; ++i) { std::wstring s(size_t(DragQueryFileW(d, i, nullptr, 0)) + 1, 0); s.resize(DragQueryFileW(d, i, s.data(), UINT(s.size()))); v.push_back(std::move(s)); }
  if (HANDLE g = GetClipboardData(effect())) if (auto* e = static_cast<DWORD*>(GlobalLock(g))) { cut = (*e & DROPEFFECT_MOVE) != 0; GlobalUnlock(g); } CloseClipboard(); return v;
}
bool copy_words(HWND h, const std::wstring& s) { if (!OpenClipboard(h)) return false; EmptyClipboard(); bool ok = false; if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * 2)) { if (void* p = GlobalLock(g)) { memcpy(p, s.c_str(), (s.size() + 1) * 2); GlobalUnlock(g); } if (SetClipboardData(CF_UNICODETEXT, g)) ok = true; else GlobalFree(g); } CloseClipboard(); return ok; }
Picture thumbnail(const fs::path& p, int px, bool any) { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); com_ptr<IShellItemImageFactory> f; if (FAILED(SHCreateItemFromParsingName(p.c_str(), nullptr, IID_PPV_ARGS(f.put())))) return {}; HBITMAP b = nullptr; SIZE z{px, px}; if (FAILED(f->GetImage(z, any ? SIIGBF_RESIZETOFIT : SIIGBF_RESIZETOFIT | SIIGBF_THUMBNAILONLY, &b)) || !b) return {}; auto r = picture_of(b); DeleteObject(b); return r; }
bool same_disc(const fs::path& a, const fs::path& b) { wchar_t x[MAX_PATH], y[MAX_PATH]; return GetVolumePathNameW(a.c_str(), x, MAX_PATH) && GetVolumePathNameW(b.c_str(), y, MAX_PATH) && CompareStringOrdinal(x, -1, y, -1, TRUE) == CSTR_EQUAL; }
