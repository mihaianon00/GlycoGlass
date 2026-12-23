// SPDX-License-Identifier: GPL-3.0-only
#pragma once
struct RectI { int x = 0, y = 0, w = 0, h = 0; bool operator==(const RectI&) const = default; };
struct RectF { float x = 0, y = 0, w = 0, h = 0; bool operator==(const RectF&) const = default; };
