// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/live.h"
#include <atomic>
#include <functional>
#include <mutex>
#include <thread>
#include <objidl.h>
// Muzica pornită în orice program, prin comenzile media ale Windows. Lucrează pe firul lui, din evenimente.
class Media {
 public:
  explicit Media(std::function<void(MediaInfo)> changed);  // chemat de pe alt fir
  ~Media(); void command(int which);                       // 0 înapoi, 1 pauză/pornește, 2 înainte
 private:
  void run(); std::function<void(MediaInfo)> f_; HANDLE wake_, stop_; std::mutex m_; std::vector<int> cmd_; std::thread t_;
};
Picture decode_picture(IStream*, int side);  // pătrat, decupat la mijloc
