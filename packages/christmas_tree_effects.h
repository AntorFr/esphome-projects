#pragma once
// Effects drawn for the living-room Christmas tree (christmas-tree.yaml); the dining-room garland
// (dining-garland.yaml) borrows candles(). The tree's LED string is wound
// round the tree from the controller at the foot: LED 0 is at the bottom, the last one at the top.
// Each function draws one frame; the light's brightness and gamma apply on top of it.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "esphome/components/light/addressable_light.h"
#include "esphome/core/helpers.h"

namespace christmas_tree {

using esphome::Color;
using esphome::light::AddressableLight;

inline uint32_t rnd(uint32_t below) { return esphome::random_uint32() % below; }

inline Color scaled(const Color &c, float k) {
  return Color(uint8_t(c.r * k), uint8_t(c.g * k), uint8_t(c.b * k));
}

// Unlike the twinkles, these effects light most of the string at once, and the tree's power supply
// is unknown: a frame whose estimated current is above MAX_MA is scaled down. Estimate: 20 mA per
// channel at full scale, after the light's brightness and its default 2.8 gamma.
static constexpr float MAX_MA = 3000.0f;
static constexpr float MA_PER_CHANNEL = 20.0f;
static constexpr float GAMMA = 2.8f;

inline float channel_ma(float value) {
  if (value <= 0.0f)
    return 0.0f;
  return powf(std::min(value, 255.0f) / 255.0f, GAMMA) * MA_PER_CHANNEL;
}

inline void cap_power(AddressableLight &it, float brightness) {
  // Current depends on the channel value only: count each value once.
  static uint16_t count[256];
  std::fill(std::begin(count), std::end(count), 0);
  const int n = it.size();
  for (int i = 0; i < n; i++) {
    const Color c = it[i].get();
    count[c.r]++;
    count[c.g]++;
    count[c.b]++;
  }
  float total = 0.0f;
  for (int v = 1; v < 256; v++)
    if (count[v])
      total += count[v] * channel_ma(v * brightness);
  if (total <= MAX_MA)
    return;
  // The current goes with value^gamma: scale the values by (MAX_MA / total)^(1/gamma).
  const float k = powf(MAX_MA / total, 1.0f / GAMMA);
  for (int i = 0; i < n; i++) {
    it[i] = scaled(it[i].get(), k);
  }
}

// Red and white stripes climbing round the tree.
inline void candy_cane(AddressableLight &it, uint32_t step, float brightness) {
  static constexpr uint32_t WIDTH = 4;
  const uint32_t shift = step % (2 * WIDTH);
  for (int i = 0; i < it.size(); i++) {
    const bool red = ((i + 2 * WIDTH - shift) / WIDTH) % 2 == 0;
    it[i] = red ? Color(255, 0, 0) : Color(255, 255, 255);
  }
  cap_power(it, brightness);
}

// Old-fashioned coloured bulbs, one in three lit, the light running up the tree.
inline void retro_bulbs(AddressableLight &it, uint32_t step, float brightness) {
  static const Color BULBS[] = {Color(255, 0, 0), Color(255, 70, 0), Color(0, 170, 0), Color(0, 30, 255),
                                Color(255, 160, 0)};
  const uint32_t lit = step % 3;
  for (int i = 0; i < it.size(); i++)
    it[i] = (uint32_t(i) % 3 == lit) ? BULBS[i % 5] : Color::BLACK;
  cap_power(it, brightness);
}

// Candle flames: warm light, each LED flickering on its own, with a gust now and then. flame is the
// colour at full level, before gamma: the tree's (255, 105, 12) shows as (255, 21, 0), almost red;
// an orange that shows as orange needs a much higher green, e.g. (255, 200, 12) -> (255, 129, 0).
inline void candles(AddressableLight &it, bool initial, float brightness, Color flame = Color(255, 105, 12)) {
  static std::vector<uint8_t> level;
  const int n = it.size();
  if (initial || (int) level.size() != n)
    level.assign(n, 200);
  for (int i = 0; i < n; i++) {
    int l = level[i] + int(rnd(41)) - 20;
    if (rnd(300) == 0)
      l -= 90;
    l = std::max(110, std::min(255, l));
    level[i] = l;
    it[i] = Color(uint8_t(flame.r * l / 255), uint8_t(flame.g * l / 255), uint8_t(flame.b * l / 255));
  }
  cap_power(it, brightness);
}

// Warm white branches hung with baubles (red, gold, blue, silver), each catching the light in turn.
inline void baubles(AddressableLight &it, uint32_t ms, float brightness) {
  static const Color BAUBLES[] = {Color(255, 0, 0), Color(255, 140, 0), Color(0, 40, 255), Color(200, 200, 230)};
  static constexpr int SPACING = 7;
  const Color branch(140, 70, 20);
  for (int i = 0; i < it.size(); i++) {
    if (i % SPACING != SPACING / 2) {
      it[i] = branch;
      continue;
    }
    const int k = i / SPACING;
    // A 4 s glow per bauble, out of step with its neighbours.
    const float glow = 0.55f + 0.45f * sinf(ms / 4000.0f * 6.2831853f + k * 2.4f);
    it[i] = scaled(BAUBLES[k % 4], glow);
  }
  cap_power(it, brightness);
}

// A comet climbing the tree: white head, tail fading from gold to deep orange.
inline void comet(AddressableLight &it, uint32_t step) {
  static constexpr int TAIL = 20;
  const int n = it.size();
  const int head = step % (n + TAIL + 10);  // the tail leaves the top before the next one starts
  for (int i = 0; i < n; i++) {
    const int d = head - i;
    if (d == 0) {
      it[i] = Color(255, 255, 255);
    } else if (d > 0 && d <= TAIL) {
      const float k = 1.0f - d / float(TAIL + 1);
      it[i] = Color(uint8_t(255 * k), uint8_t(150 * k * k), uint8_t(40 * k * k));
    } else {
      it[i] = Color::BLACK;
    }
  }
}

// Snowflakes falling from the top of the tree, settling at its foot, which melts once covered.
inline void snowfall(AddressableLight &it, bool initial, float brightness) {
  struct Flake {
    float pos, speed;
  };
  static std::vector<Flake> flakes;
  static float settled = 0.0f;
  static bool melting = false;
  static constexpr float COVERED = 20.0f;
  const int n = it.size();
  if (initial) {
    flakes.clear();
    settled = 0.0f;
    melting = false;
  }
  if (flakes.size() < 20 && rnd(8) == 0)
    flakes.push_back({float(n - 1), 0.5f + rnd(100) / 140.0f});
  it.all() = Color::BLACK;
  if (melting) {
    settled -= 0.2f;
    if (settled <= 0.0f) {
      settled = 0.0f;
      melting = false;
    }
  }
  for (int i = 0; i < int(settled) && i < n; i++)
    it[i] = Color(150, 150, 165);
  for (auto f = flakes.begin(); f != flakes.end();) {
    f->pos -= f->speed;
    if (f->pos <= settled) {
      if (!melting) {
        settled += 0.25f;
        melting = settled >= COVERED;
      }
      f = flakes.erase(f);
      continue;
    }
    const int p = int(f->pos);
    it[p] = Color(255, 255, 255);
    if (p + 1 < n)
      it[p + 1] = Color(90, 90, 100);
    ++f;
  }
  cap_power(it, brightness);
}

// Colours filling the tree from its foot to its top, one after the other.
inline void fill_up(AddressableLight &it, uint32_t step, float brightness) {
  static const Color COLOURS[] = {Color(255, 0, 0), Color(255, 140, 0), Color(0, 170, 0), Color(255, 255, 255),
                                  Color(0, 40, 255)};
  static constexpr uint32_t PAUSE = 40;  // frames the whole tree keeps a colour
  const int n = it.size();
  const uint32_t cycle = n + PAUSE;
  const uint32_t round = step / cycle;
  const int filled = std::min<int>(step % cycle, n);
  const Color now = COLOURS[round % 5], before = COLOURS[(round + 4) % 5];
  for (int i = 0; i < n; i++)
    it[i] = i < filled ? now : before;
  cap_power(it, brightness);
}

}  // namespace christmas_tree
