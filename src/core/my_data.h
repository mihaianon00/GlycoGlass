// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>
// Tot ce scrie programul pe laptop, spus pe nume, ca omul să poată vedea, copia și șterge. Un fișier nou se adaugă aici; proba my_data_knows_every_file cade dacă îl uităm.
enum class DataKind { Glucose, Settings, Recent, Pictures, Help }; inline constexpr int kDataKinds = 5;
struct DataFile { const wchar_t* name; DataKind kind; }; const std::vector<DataFile>& data_files();
struct DataSize { uint64_t bytes = 0; int files = 0; }; DataSize data_size(const std::filesystem::path& dir, DataKind);
bool copy_data(const std::filesystem::path& dir, const std::filesystem::path& to);  // fără iconițe și fundaluri, care se refac singure; cheile nu se copiază niciodată
int wipe_data(const std::filesystem::path& dir, bool keep_wall = false);  // numai fișierele noastre; întoarce câte au rămas; keep_wall: poza veche a omului încă e folosită
int wipe_kind(const std::filesystem::path& dir, DataKind);
