// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/protocol.h"
#include <functional>
#include <memory>
#include <string>

class PipeServer {
 public:
  PipeServer(std::wstring name, std::function<void(Command)> on_command);
  ~PipeServer();
  bool ok() const;
  void broadcast(const std::string& line);  // reține ultima linie pentru clienții noi
 private:
  struct Impl; std::shared_ptr<Impl> p_;
};
