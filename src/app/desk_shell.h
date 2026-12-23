// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/desk_model.h"
#include <filesystem>
#include <optional>
// Biroul Windows, citit prin COM. Rulează numai în procesul scurt „--stare”, ca memoria folosită de Windows să plece odată cu el.
struct DeskRead { std::vector<DeskItem> items; bool placed = false; };  // placed: știm și locul fiecăreia (și Windows nu le așază singur)
DeskRead read_desk(); int put_back_desk(const std::filesystem::path& saved);  // mută la loc numai ce nu mai e unde era; întoarce câte
std::string pack_read(const DeskRead&); std::optional<DeskRead> unpack_read(const std::string&);
std::string desk_stamp(RectI monitor, float scale);  // locurile salvate sunt bune numai pe același ecran
