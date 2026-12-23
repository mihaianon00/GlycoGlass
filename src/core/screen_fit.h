// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
// Laptopul legat la alt monitor, altă rezoluție sau altă scară: panourile se așază pentru ecranul nou. Când revine cel vechi, revine și așezarea de pe el, exact cum era.
bool fit_screen(Settings&, RectI area);  // unități logice; întoarce dacă s-a schimbat ceva
RectI wide_band(RectI area);             // pe un monitor foarte lat, panourile stau spre mijloc, nu la un metru unul de altul
