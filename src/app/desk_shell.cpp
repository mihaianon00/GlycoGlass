// SPDX-License-Identifier: GPL-3.0-only
#include "app/desk_shell.h"
#include "core/files_model.h"
#include <windows.h>
#include <exdisp.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <winrt/base.h>
#include <format>
#include <fstream>
#include <sstream>
using winrt::com_ptr;
static com_ptr<IFolderView2> desk_view() {
  com_ptr<IShellWindows> w; if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_PPV_ARGS(w.put())))) return nullptr; VARIANT loc{}, e{}; loc.vt = VT_I4; loc.lVal = CSIDL_DESKTOP; long h = 0; com_ptr<IDispatch> d; if (w->FindWindowSW(&loc, &e, SWC_DESKTOP, &h, SWFO_NEEDDISPATCH, d.put()) != S_OK || !d) return nullptr;
  com_ptr<IServiceProvider> sp; com_ptr<IShellBrowser> b; com_ptr<IShellView> v; com_ptr<IFolderView2> f; if (FAILED(d->QueryInterface(sp.put())) || FAILED(sp->QueryService(SID_STopLevelBrowser, IID_PPV_ARGS(b.put()))) || FAILED(b->QueryActiveShellView(v.put())) || FAILED(v->QueryInterface(f.put()))) return nullptr; return f;
}
static std::wstring name_of(IShellItem* i, SIGDN k) { PWSTR p = nullptr; std::wstring r; if (SUCCEEDED(i->GetDisplayName(k, &p)) && p) r = p; CoTaskMemFree(p); return r; }
static std::optional<DeskItem> item_of(IShellFolder* root, PCUITEMID_CHILD c) {
  com_ptr<IShellItem> i; if (FAILED(SHCreateItemWithParent(nullptr, root, c, IID_PPV_ARGS(i.put())))) return {}; DeskItem d; d.name = name_of(i.get(), SIGDN_NORMALDISPLAY); d.target = name_of(i.get(), SIGDN_DESKTOPABSOLUTEPARSING); if (d.name.empty() || d.target.empty()) return {}; SFGAOF a = 0; i->GetAttributes(SFGAO_FOLDER | SFGAO_STREAM, &a); d.group = desk_group(d.target, (a & SFGAO_FOLDER) && !(a & SFGAO_STREAM)); return d;
}
DeskRead read_desk() {
  DeskRead r; com_ptr<IShellFolder> root; if (FAILED(SHGetDesktopFolder(root.put()))) return r; if (auto v = desk_view()) { int n = 0; DWORD fl = 0; v->GetCurrentFolderFlags(&fl); r.placed = !(fl & FWF_AUTOARRANGE); if (SUCCEEDED(v->ItemCount(SVGIO_ALLVIEW, &n))) for (int i = 0; i < n; ++i) { PITEMID_CHILD c = nullptr; if (FAILED(v->Item(i, &c))) continue; if (auto d = item_of(root.get(), c)) { POINT p{}; if (SUCCEEDED(v->GetItemPosition(c, &p))) { d->x = p.x; d->y = p.y; } else r.placed = false; r.items.push_back(std::move(*d)); } CoTaskMemFree(c); } if (!r.items.empty()) return r; }
  r = {}; for (auto* id : {&FOLDERID_Desktop, &FOLDERID_PublicDesktop}) { PWSTR p = nullptr; if (SUCCEEDED(SHGetKnownFolderPath(*id, 0, nullptr, &p))) if (auto v = read_folder(p)) for (auto& e : *v) { auto n = e.name; if (desk_group(e.path.wstring(), e.dir) == DeskGroup::App) n = e.path.stem().wstring(); r.items.push_back({n, e.path.wstring(), desk_group(e.path.wstring(), e.dir)}); } CoTaskMemFree(p); } return r;  // Windows nu răspunde: măcar fișierele
}
std::string pack_read(const DeskRead& r) { return std::string("birou ") + (r.placed ? "1" : "0") + "\n" + pack_desk(r.items); }
std::optional<DeskRead> unpack_read(const std::string& s) { if (!s.starts_with("birou ") || s.size() < 8) return {}; return DeskRead{unpack_desk(s.substr(8)), s[6] == '1'}; }
std::string desk_stamp(RectI m, float s) { return std::format("ecran {} {} {:.2f}", m.w, m.h, s); }
int put_back_desk(const std::filesystem::path& f) {
  std::ifstream i(f, std::ios::binary); std::string head; if (!std::getline(i, head)) return 0; std::stringstream t; t << i.rdbuf(); auto was = unpack_desk(t.str()); auto now = read_desk(); if (!now.placed || was.empty()) return 0; auto m = moved_items(was, now.items); if (m.empty()) return 0;
  auto v = desk_view(); com_ptr<IShellFolder> root; if (!v || FAILED(SHGetDesktopFolder(root.put()))) return 0; int n = 0, done = 0; v->ItemCount(SVGIO_ALLVIEW, &n); for (int k = 0; k < n; ++k) { PITEMID_CHILD c = nullptr; if (FAILED(v->Item(k, &c))) continue; if (auto d = item_of(root.get(), c)) for (auto& x : m) if (x.target == d->target) { POINT p{x.x, x.y}; PCUITEMID_CHILD q = c; if (SUCCEEDED(v->SelectAndPositionItems(1, &q, &p, SVSI_POSITIONITEM))) ++done; } CoTaskMemFree(c); } return done;
}
