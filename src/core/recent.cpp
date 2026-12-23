// SPDX-License-Identifier: GPL-3.0-only
#include "core/recent.h"
#include "core/format_ro.h"
#include <algorithm>
#include <fstream>
#include <sstream>
void Recent::load() { v_.clear(); std::ifstream f(file_, std::ios::binary); std::string l; while (v_.size() < kMax && std::getline(f, l)) { auto k = l.find('\t'); if (k != l.npos && k && k + 1 < l.size() && l.size() < 2000) v_.push_back({wide(l.substr(0, k)), wide(l.substr(k + 1))}); } dirty_ = false; }
bool Recent::touch(const Used& u) { if (u.name.empty() || u.target.empty() || (u.name + u.target).find_first_of(L"\t\r\n") != std::wstring::npos || (!v_.empty() && v_[0] == u)) return false; std::erase_if(v_, [&](auto& x) { return x.target == u.target || x.name == u.name; }); v_.insert(v_.begin(), u); if (v_.size() > kMax) v_.resize(kMax); return dirty_ = true; }
void Recent::save() { if (!dirty_) return; dirty_ = false; std::ofstream f(file_, std::ios::binary | std::ios::trunc); for (auto& x : v_) f << narrow(x.name) << '\t' << narrow(x.target) << '\n'; }
void Recent::clear() { v_.clear(); dirty_ = true; save(); }
