// SPDX-License-Identifier: GPL-3.0-only
#include "ui/drop.h"
#include <ole2.h>
#include <shellapi.h>
#include <shlobj.h>
#include <winrt/base.h>
using winrt::com_ptr;
struct Target : winrt::implements<Target, IDropTarget> {
  DropEvents ev; bool files = false; explicit Target(DropEvents e) : ev(std::move(e)) {}
  static FORMATETC fmt() { return {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL}; }
  DWORD verdict(POINTL p) const { return files && ev.over && ev.over({p.x, p.y}) ? ev.copy ? DROPEFFECT_COPY : DROPEFFECT_LINK : DROPEFFECT_NONE; }
  static DWORD allowed(DWORD want, DWORD can) { return want == DROPEFFECT_NONE || (want & can) ? want : can & DROPEFFECT_LINK ? DROPEFFECT_LINK : can & DROPEFFECT_COPY ? DROPEFFECT_COPY : DROPEFFECT_NONE; }
  STDMETHODIMP DragEnter(IDataObject* d, DWORD, POINTL p, DWORD* e) override { auto f = fmt(); files = d->QueryGetData(&f) == S_OK; *e = allowed(verdict(p), *e); return S_OK; }
  STDMETHODIMP DragOver(DWORD, POINTL p, DWORD* e) override { *e = allowed(verdict(p), *e); return S_OK; }
  STDMETHODIMP DragLeave() override { if (ev.leave) ev.leave(); return S_OK; }
  STDMETHODIMP Drop(IDataObject* d, DWORD, POINTL p, DWORD* e) override {
    *e = allowed(verdict(p), *e); auto f = fmt(); STGMEDIUM m{}; std::vector<std::wstring> v; if (*e != DROPEFFECT_NONE && SUCCEEDED(d->GetData(&f, &m))) { auto h = HDROP(m.hGlobal); for (UINT i = 0, n = DragQueryFileW(h, ~0u, nullptr, 0); i < n; ++i) { std::wstring s(size_t(DragQueryFileW(h, i, nullptr, 0)) + 1, 0); s.resize(DragQueryFileW(h, i, s.data(), UINT(s.size()))); v.push_back(std::move(s)); } ReleaseStgMedium(&m); }
    if (ev.leave) ev.leave(); if (!v.empty() && ev.drop) ev.drop({p.x, p.y}, std::move(v)); return S_OK; }
};
void accept_drops(HWND h, DropEvents e) { (void)OleInitialize(nullptr); auto t = winrt::make<Target>(std::move(e)); RegisterDragDrop(h, t.get()); }
void stop_drops(HWND h) { if (h) RevokeDragDrop(h); }
bool drag_out(HWND h, const std::vector<std::wstring>& files) {
  std::vector<PIDLIST_ABSOLUTE> v; for (auto& f : files) if (auto p = ILCreateFromPathW(f.c_str())) v.push_back(p); if (v.empty()) return false; com_ptr<IShellItemArray> a; com_ptr<IDataObject> d; bool ok = false;
  if (SUCCEEDED(SHCreateShellItemArrayFromIDLists(UINT(v.size()), const_cast<LPCITEMIDLIST*>(v.data()), a.put())) && SUCCEEDED(a->BindToHandler(nullptr, BHID_DataObject, IID_PPV_ARGS(d.put())))) { DWORD e = DROPEFFECT_NONE; ok = SHDoDragDrop(h, d.get(), nullptr, DROPEFFECT_COPY | DROPEFFECT_LINK, &e) == DRAGDROP_S_DROP; } for (auto p : v) ILFree(p); return ok;
}
