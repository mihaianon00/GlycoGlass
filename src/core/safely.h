// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>
#include <exception>
#include <winrt/base.h>
// Un fir de fundal nu are voie să închidă programul: eroarea rămâne la bucata de lucru care a dat-o.
template <class F> bool safely(F&& f) noexcept { try { f(); return true; } catch (winrt::hresult_error const&) {} catch (std::exception const&) {} catch (...) {} return false; }
// Windows ține uneori o clipă imaginea blocată după ce s-a terminat desenul (0x88982F0D); mai încercăm puțin înainte s-o socotim greșeală.
template <class F> HRESULT when_free(F&& f, int tries = 50) { constexpr HRESULT busy = HRESULT(0x88982F0D); HRESULT r = f(); for (int i = 0; r == busy && i < tries; ++i) { Sleep(2); r = f(); } return r; }
