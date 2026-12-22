#pragma once

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>

// Active power drawn from the grid, worked out from the meter's total active energy
// index (EAST, in whole Wh).
//
// The meter only gives apparent power (SINSTS = V x I at 50 Hz). Around the balance
// point with the SolarFlow it is mostly reactive: on 2026-12-22 it read ~640 VA while
// the net active power was a few tens of watts. The energy index counts active energy
// only, so its rate of rise is the real power.
//
// - The index is parsed from text: as a float, a 9-digit Wh count loses 8 Wh steps.
// - The teleinfo checksum is a 6-bit sum and lets a damaged group through now and then,
//   so a reading is only taken once the next one agrees with it (not lower, no more
//   than a 15 kW rise away) and it agrees with the last accepted reading.
// - A step is the first reading of a new index value. Power = Wh gained between two
//   steps at least 60 s apart, divided by the time between them. Frames come every
//   ~1.25 s and a given group passes the checksum about one frame in two, so the time
//   of a step is late by a couple of seconds at most: a few percent over 60 s.
// - Between the last step and the last reading that still showed the same value, less
//   than one Wh was drawn, so the power is also capped at 1 Wh / that time: it follows a
//   drop in load, and decays towards 0 while the house sends power to the grid (the
//   index then stands still).
namespace linky_power {

class ActivePower {
 public:
  // Every EAST group that passed the checksum, with the time it was read.
  void feed(const std::string &raw, uint32_t now_ms) {
    uint32_t wh;
    if (!parse(raw, wh)) {
      this->rejected_++;
      return;
    }
    if (!this->has_pending_) {
      this->pending_ = {now_ms, wh};
      this->has_pending_ = true;
      return;
    }
    const Reading candidate = this->pending_;
    this->pending_ = {now_ms, wh};
    if (!plausible(candidate.wh, wh, now_ms - candidate.ms)) {
      // One of the two is damaged; the next reading tells which.
      this->rejected_++;
      return;
    }
    if (!this->has_index_) {
      this->start(candidate);
      return;
    }
    if (plausible(this->index_wh_, candidate.wh, candidate.ms - this->index_ms_)) {
      this->mismatches_ = 0;
      this->accepted_++;
      if (candidate.wh > this->index_wh_)
        this->push(candidate);
      this->index_wh_ = candidate.wh;
      this->index_ms_ = candidate.ms;
      return;
    }
    // Two readings agree with each other but not with the last accepted one. Three such
    // pairs in a row: the accepted value was the wrong one, start again from here.
    this->rejected_++;
    if (++this->mismatches_ >= 3) {
      this->restarts_++;
      this->start(candidate);
    }
  }

  // Power in W, or NAN when there is nothing new to say (just started, or a step only
  // just came after a long quiet spell).
  float estimate(uint32_t now_ms) const {
    if (!this->has_index_)
      return NAN;
    const Reading *last = this->count_ > 0 ? &this->at(0) : nullptr;
    // The cap only holds up to the last reading that still showed the same value: the
    // index may well have moved since, unread yet. A pending reading equal to the
    // accepted value can be trusted for that.
    const uint32_t seen_ms =
        (this->has_pending_ && this->pending_.wh == this->index_wh_) ? this->pending_.ms : this->index_ms_;
    const uint32_t since_ms = seen_ms - (last != nullptr ? last->ms : this->start_ms_);
    // A damaged reading that passes for the next value a little early, or for the old
    // one a little late, stretches that time by about one reading: leave that much out.
    const float cap = since_ms > CAP_SLACK_MS ? MS_WH_TO_W / (since_ms - CAP_SLACK_MS) : INFINITY;

    // Newest step at least MIN_SPAN before the last one, and not older than MAX_AGE.
    const Reading *ref = nullptr;
    for (size_t i = 1; i < this->count_; i++) {
      const Reading &step = this->at(i);
      if (now_ms - step.ms > MAX_AGE_MS)
        break;
      ref = &step;
      if (last->ms - step.ms >= MIN_SPAN_MS)
        break;
    }
    if (ref == nullptr) {
      // No two steps to measure between: only the cap is known, and only once it is low
      // enough to mean something.
      return since_ms >= MIN_SPAN_MS ? cap : NAN;
    }
    const float span = (last->wh - ref->wh) * MS_WH_TO_W / (last->ms - ref->ms);
    return span < cap ? span : cap;
  }

  bool has_index() const { return this->has_index_; }
  uint32_t index_wh() const { return this->index_wh_; }
  uint32_t accepted() const { return this->accepted_; }
  uint32_t rejected() const { return this->rejected_; }
  uint32_t restarts() const { return this->restarts_; }

 private:
  struct Reading {
    uint32_t ms;
    uint32_t wh;
  };

  static constexpr uint32_t MIN_SPAN_MS = 60 * 1000;
  static constexpr uint32_t MAX_AGE_MS = 15 * 60 * 1000;
  static constexpr uint32_t CAP_SLACK_MS = 3 * 1000;
  static constexpr float MAX_POWER_W = 15000.0f;
  // 1 Wh per millisecond, in W.
  static constexpr float MS_WH_TO_W = 3600.0f * 1000.0f;
  static constexpr size_t SIZE = 128;

  static bool parse(const std::string &raw, uint32_t &wh) {
    if (raw.empty() || raw.size() > 10)
      return false;
    for (char c : raw) {
      if (!isdigit(static_cast<unsigned char>(c)))
        return false;
    }
    const unsigned long long value = strtoull(raw.c_str(), nullptr, 10);
    if (value > UINT32_MAX)
      return false;
    wh = static_cast<uint32_t>(value);
    return true;
  }

  static bool plausible(uint32_t from_wh, uint32_t to_wh, uint32_t elapsed_ms) {
    if (to_wh < from_wh)
      return false;
    const float max_gain = MAX_POWER_W * elapsed_ms / MS_WH_TO_W + 2.0f;
    return static_cast<float>(to_wh - from_wh) <= max_gain;
  }

  // The base reading is not a step: when the index last moved before it is unknown.
  void start(const Reading &base) {
    this->has_index_ = true;
    this->index_wh_ = base.wh;
    this->index_ms_ = base.ms;
    this->start_ms_ = base.ms;
    this->mismatches_ = 0;
    this->head_ = 0;
    this->count_ = 0;
  }

  void push(const Reading &step) {
    this->steps_[this->head_] = step;
    this->head_ = (this->head_ + 1) % SIZE;
    if (this->count_ < SIZE)
      this->count_++;
  }

  // 0 = newest step.
  const Reading &at(size_t back) const { return this->steps_[(this->head_ + SIZE - 1 - back) % SIZE]; }

  Reading pending_{};
  bool has_pending_{false};
  bool has_index_{false};
  uint32_t index_wh_{0};
  uint32_t index_ms_{0};
  uint32_t start_ms_{0};
  uint8_t mismatches_{0};
  Reading steps_[SIZE]{};
  size_t head_{0};
  size_t count_{0};
  uint32_t accepted_{0};
  uint32_t rejected_{0};
  uint32_t restarts_{0};
};

}  // namespace linky_power

inline linky_power::ActivePower linky_active_power;
