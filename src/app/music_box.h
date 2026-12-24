// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <memory>
#include <vector>
// „O, brad frumos”: melodie veche, din domeniul public, cântată de noi. Pornește la click sau odată cu tema de Crăciun și tace la orice alarmă; nu are legătură cu sunetul ei.
struct SongNote { float beat; int midi; float loud; };
const std::vector<SongNote>& song_notes();  // în ordinea timpului
const std::vector<SongNote>& garden_notes(); enum class Tune { Carol, Garden };
struct SongVoice { virtual ~SongVoice() = default; virtual void render(float* out, int n, float volume) = 0; virtual float part() const = 0; virtual bool done() const = 0; virtual void restart() = 0; };
class GardenVoice : public SongVoice {  // melodia temei Flori
 public:
  explicit GardenVoice(int rate); void render(float*, int, float) override; float part() const override; bool done() const override; void restart() override;
 private:
  struct String { float step, at, loud, fade, in; }; struct Echo { std::vector<float> line; size_t at = 0; float low = 0; }; std::vector<String> strings_; Echo echo_[4]; int rate_; int64_t at_ = 0, end_; size_t next_ = 0;
};
class MusicBoxVoice : public SongVoice {  // sunetul, fără placă audio, ca să poată fi probat
 public:
  explicit MusicBoxVoice(int rate); void render(float* out, int n, float volume) override; float part() const override; bool done() const override; void restart() override;
 private:
  struct Ring { float a = 0, b = 0, k = 0, fade = 0; }; std::vector<Ring> rings_; int rate_; int64_t at_ = 0, end_; size_t next_ = 0;
};
class MusicBoxPlayer {
 public:
  MusicBoxPlayer(); ~MusicBoxPlayer(); void toggle(float volume, int times = 1); void stop(); void volume(float); void tune(Tune);  // tune: altă melodie; cea de dinainte se oprește
   // toggle: pornește sau face pauză; times: de câte ori, 0 = până e oprită; stop: și de la capăt
  bool playing() const; int part() const;  // la mie
 private:
  struct Work; std::unique_ptr<Work> w_; Tune tune_ = Tune::Carol;
};
