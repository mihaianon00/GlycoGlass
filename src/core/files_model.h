// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>
// Fișierele fără ferestre: citire, ordine, căutare, selecție și drumul înapoi. Nimic de aici nu schimbă ceva pe disc.
enum class FileKind { Folder, Image, Video, Audio, Text, Pdf, Doc, Sheet, Slides, Archive, App, Drive, Other };
struct FileEntry { std::wstring name; std::filesystem::path path; bool dir = false, hidden = false; uint64_t size = 0; int64_t ms = 0; FileKind kind = FileKind::Other; std::wstring note; };  // note: la discuri, cât e liber
FileKind kind_of(const std::wstring& name, bool dir); std::wstring kind_text(const FileEntry&);
std::optional<std::vector<FileEntry>> read_folder(const std::filesystem::path&, bool hidden = false);  // gol = nu s-a putut deschide
enum class FileSort { Name, Size, Kind, Date };
void sort_files(std::vector<FileEntry>&, FileSort, bool down);  // dosarele rămân primele
std::wstring size_text(uint64_t bytes); std::wstring when_text(int64_t ms, int64_t now);
bool good_name(const std::wstring&); std::wstring free_name(const std::filesystem::path& dir, const std::wstring& base);  // „Dosar nou”, „Dosar nou 2”…
struct Crumb { std::wstring name; std::filesystem::path path; }; std::vector<Crumb> crumbs(const std::filesystem::path&);
class Picked {  // selecția, ca în orice manager de fișiere
 public:
  void click(int i, bool ctrl, bool shift); void only(int i) { set_ = {i}; anchor_ = last_ = i; } void clear() { set_.clear(); anchor_ = last_ = -1; } void all(int n) { set_.clear(); for (int i = 0; i < n; ++i) set_.insert(i); } void take(std::set<int> s) { set_ = std::move(s); if (!set_.empty()) anchor_ = last_ = *set_.begin(); }
  bool has(int i) const { return set_.count(i) != 0; } size_t size() const { return set_.size(); } const std::set<int>& items() const { return set_; } int last() const { return last_; }
 private:
  std::set<int> set_; int anchor_ = -1, last_ = -1;
};
class Trail {  // înapoi și înainte
 public:
  void go(const std::filesystem::path&); bool can_back() const { return at_ > 0; } bool can_next() const { return at_ + 1 < int(v_.size()); } std::filesystem::path back() { return can_back() ? v_[size_t(--at_)] : here(); } std::filesystem::path next() { return can_next() ? v_[size_t(++at_)] : here(); } std::filesystem::path here() const { return at_ >= 0 ? v_[size_t(at_)] : std::filesystem::path(); }
 private:
  std::vector<std::filesystem::path> v_; int at_ = -1;
};
