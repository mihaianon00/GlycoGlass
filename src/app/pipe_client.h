// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/protocol.h"
#include <functional>
#include <memory>
#include <string>

class PipeClient {
 public:
  explicit PipeClient(std::wstring name);
  ~PipeClient();
  void on_snapshot(std::function<void(const Snapshot&)>);  // chemată de pe firul canalului
  void send(Command);
  bool connected() const;
 private:
  struct Impl; std::shared_ptr<Impl> p_;
};
