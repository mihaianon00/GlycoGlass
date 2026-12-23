// SPDX-License-Identifier: GPL-3.0-only
#include "app/media.h"
#include "core/safely.h"
#include <shcore.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <algorithm>
using winrt::com_ptr; namespace mc = winrt::Windows::Media::Control;
Picture decode_picture(IStream* s, int side) {
  Picture p; com_ptr<IWICImagingFactory> f; com_ptr<IWICBitmapDecoder> d; com_ptr<IWICBitmapFrameDecode> fr; com_ptr<IWICBitmapClipper> c; com_ptr<IWICBitmapScaler> z; com_ptr<IWICFormatConverter> k; UINT w = 0, h = 0;
  if (!s || FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(f.put()))) || FAILED(f->CreateDecoderFromStream(s, nullptr, WICDecodeMetadataCacheOnDemand, d.put())) || FAILED(d->GetFrame(0, fr.put())) || FAILED(fr->GetSize(&w, &h)) || !w || !h || w > 8000 || h > 8000) return p;
  int q = int(std::min(w, h)); WICRect r{(int(w) - q) / 2, (int(h) - q) / 2, q, q}; if (FAILED(f->CreateBitmapClipper(c.put())) || FAILED(c->Initialize(fr.get(), &r)) || FAILED(f->CreateBitmapScaler(z.put())) || FAILED(z->Initialize(c.get(), UINT(side), UINT(side), WICBitmapInterpolationModeFant)) || FAILED(f->CreateFormatConverter(k.put())) || FAILED(k->Initialize(z.get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return p;
  p.px.resize(size_t(side) * side); if (FAILED(k->CopyPixels(nullptr, UINT(side) * 4, UINT(p.px.size() * 4), reinterpret_cast<BYTE*>(p.px.data())))) return {}; p.w = p.h = side; return p;
}
Media::Media(std::function<void(MediaInfo)> f) : f_(std::move(f)), wake_(CreateEventW(nullptr, FALSE, TRUE, nullptr)), stop_(CreateEventW(nullptr, TRUE, FALSE, nullptr)) { t_ = std::thread([this] { run(); }); }
Media::~Media() { SetEvent(stop_); t_.join(); CloseHandle(wake_); CloseHandle(stop_); }
void Media::command(int w) { { std::lock_guard l(m_); cmd_.push_back(w); } SetEvent(wake_); }
template <class T> static bool settle(T const& op, HANDLE stop) { for (int i = 0; i < 60 && op.Status() == winrt::Windows::Foundation::AsyncStatus::Started; ++i) if (WaitForSingleObject(stop, 50) == WAIT_OBJECT_0) return false; return op.Status() == winrt::Windows::Foundation::AsyncStatus::Completed; }  // cel mult 3 secunde: un program blocat nu ne blochează
void Media::run() {
  try { winrt::init_apartment();
    auto ask = mc::GlobalSystemMediaTransportControlsSessionManager::RequestAsync(); if (!settle(ask, stop_)) return; auto m = ask.GetResults(); HANDLE w = wake_; auto poke = [w](auto&&...) { SetEvent(w); }; auto t0 = m.CurrentSessionChanged(poke); mc::GlobalSystemMediaTransportControlsSession s{nullptr}; winrt::event_token a{}, b{}; std::wstring key; Picture cover; uint64_t stamp = 0; auto off = [&] { if (auto old = std::exchange(s, nullptr)) safely([&] { old.MediaPropertiesChanged(a); old.PlaybackInfoChanged(b); }); }; HANDLE hs[] = {stop_, wake_};
    while (WaitForMultipleObjects(2, hs, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) {
      try {
        std::vector<int> cmd; { std::lock_guard l(m_); cmd.swap(cmd_); } auto n = m.GetCurrentSession(); if (n != s) { off(); s = n; key.clear(); if (s) { a = s.MediaPropertiesChanged(poke); b = s.PlaybackInfoChanged(poke); } }
        MediaInfo i; if (s) {
          for (int c : cmd) { auto op = c == 0 ? s.TrySkipPreviousAsync() : c == 1 ? s.TryTogglePlayPauseAsync() : s.TrySkipNextAsync(); settle(op, stop_); }
          auto pb = s.GetPlaybackInfo(); auto st = pb ? pb.PlaybackStatus() : mc::GlobalSystemMediaTransportControlsSessionPlaybackStatus::Closed; i.playing = st == mc::GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing; auto g = s.TryGetMediaPropertiesAsync();
          if (settle(g, stop_)) if (auto p = g.GetResults()) { i.title = p.Title(); i.artist = p.Artist(); i.any = !i.title.empty() && st != mc::GlobalSystemMediaTransportControlsSessionPlaybackStatus::Closed; auto k = i.title + L"\n" + i.artist; bool late = cover.empty() && p.Thumbnail(); if (k != key || late) { key = k; cover = {}; ++stamp; if (auto r = p.Thumbnail()) { auto o = r.OpenReadAsync(); if (settle(o, stop_)) { com_ptr<IStream> q; auto rs = o.GetResults(); if (SUCCEEDED(CreateStreamOverRandomAccessStream(reinterpret_cast<IUnknown*>(winrt::get_abi(rs)), IID_PPV_ARGS(q.put())))) cover = decode_picture(q.get(), 160); } } } } i.cover = cover; i.stamp = stamp; if (auto tl = s.GetTimelineProperties()) { using ms = std::chrono::milliseconds; auto len = [](auto d) { return int64_t(std::chrono::duration_cast<ms>(d).count()); }; i.long_ms = len(tl.EndTime() - tl.StartTime()); i.at_ms = len(tl.Position() - tl.StartTime()); FILETIME f; GetSystemTimeAsFileTime(&f); i.seen_ms = int64_t((uint64_t(f.dwHighDateTime) << 32 | f.dwLowDateTime) / 10'000) - 11'644'473'600'000; if (i.long_ms < 1000 || i.at_ms < 0 || i.at_ms > i.long_ms) i.long_ms = i.at_ms = 0; } }
        f_(std::move(i));
      } catch (winrt::hresult_error const&) { off(); } catch (std::exception const&) { off(); }
    }
    off(); m.CurrentSessionChanged(t0);
  } catch (winrt::hresult_error const&) {} catch (std::exception const&) {}
}
