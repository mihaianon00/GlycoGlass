// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/bt_pair.h"
#include "core/settings.h"
#include "guard/phone.h"
#include "ui/panel.h"
#include <functional>
// Legarea telefonului, pas cu pas: ce aplicație, cum îi pornești serverul, pe ce drum, apoi căutarea. Fără fereastră, ca să poată fi testată.
class PhoneGuide {
 public:
  enum Step { App, Server, Road, Find }; enum Go { OpenWifi, OpenBluetooth };
  struct Deps {
    std::function<void(std::string address)> find;                 // gol = caută-l; răspunsul vine prin found()
    std::function<bool(const std::string&)> save_key; std::function<void(Go)> open; std::function<void()> save, refresh;
    std::function<void()> look; std::function<void(uint64_t)> pair; std::function<void(bool)> same;  // Bluetooth: răspunsurile vin prin seen(), code(), paired()
  };
  PhoneGuide(PhoneSettings& p, bool& mmol, Deps d) : p_(p), mmol_(mmol), d_(std::move(d)) { step_ = p.on ? Find : App; }
  void build(Ui&, RectF area); bool busy() const { return busy_; } bool ok() const { return ok_; } Step step() const { return step_; }
  bool can_next() const { return step_ == App ? p_.app >= 0 : !busy_; } void next(); void go(Step);  // la ultimul pas, next caută
  void found(const PhoneFound&); void seen(std::vector<BtPhone>, bool radio); void code(const std::wstring&); void paired(BtResult, bool network);
 private:
  enum class Bt { Idle, Looking, List, Waiting, Code, Paired, NoTether, NoRadio, Failed };
  void app(Ui&, RectF); void server(Ui&, RectF); void road(Ui&, RectF); void bluetooth(Ui&, RectF); void search(Ui&, RectF);
  PhoneSettings& p_; bool& mmol_; Deps d_; Step step_; int road_ = 0; bool busy_ = false, ok_ = false; std::wstring said_, big_, code_; Bt bt_ = Bt::Idle; std::vector<BtPhone> near_;
};
