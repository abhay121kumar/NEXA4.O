// nexa::runtime — timeline clock: current world time, play/pause/rate, seek, clamped to the world's duration.
#pragma once
#include <algorithm>

namespace nexa::runtime {

class TimelineClock {
 public:
  double time() const { return time_; }
  double duration() const { return duration_; }
  void setDuration(double d) { duration_ = d; clamp(); }
  void seek(double t) { time_ = t; clamp(); }
  void play() { playing_ = true; }
  void pause() { playing_ = false; }
  bool playing() const { return playing_; }
  void setRate(double r) { rate_ = r; }
  double rate() const { return rate_; }
  void advance(double wall_seconds) { if (playing_) { time_ += wall_seconds * rate_; clamp(); } }

 private:
  void clamp() { if (time_ < 0.0) time_ = 0.0; if (duration_ > 0.0 && time_ > duration_) time_ = duration_; }
  double time_ = 0.0, duration_ = 0.0, rate_ = 1.0;
  bool playing_ = false;
};

}  // namespace nexa::runtime
