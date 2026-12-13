#pragma once
// Weather icon of the 32x8 matrix clock (packages/matrix_display.yaml), Weather mode: one animated
// icon per Home Assistant weather condition, drawn in the 9 columns left of the temperature. Rain,
// snow and hail fall, lightning flashes, the sun's rays shimmer, clouds drift, fog slides, wind
// blows, stars twinkle. Like the decors (matrix_decor.h), pixels go through a put(x, y, Rgb)
// callable, and below half brightness (bedtime) the icon turns to its night version: all in one
// red, details drawn by unlit pixels.
#include <string>
#include "matrix_decor.h"

namespace matrix_weather {

using matrix_decor::BLACK;
using matrix_decor::Rgb;
using matrix_decor::Sprite;
using matrix_decor::TWO_PI;
using matrix_decor::scale;

// Columns the icon may use: the temperature, centred on the rest, starts at column 12 at the
// earliest (-12°).
static constexpr int ICON_W = 9;

enum Weather : uint8_t {
  UNKNOWN,
  SUNNY,
  CLEAR_NIGHT,
  PARTLY_CLOUDY,
  CLOUDY,
  RAINY,
  POURING,
  LIGHTNING,
  LIGHTNING_RAINY,
  SNOWY,
  SNOWY_RAINY,
  HAIL,
  FOG,
  WINDY,
  WINDY_VARIANT,
  EXCEPTIONAL,
};

// Home Assistant's weather conditions (the weather entity's state).
inline Weather from_state(const std::string &s) {
  static const struct {
    const char *state;
    Weather weather;
  } MAP[] = {
      {"sunny", SUNNY},       {"clear-night", CLEAR_NIGHT},     {"partlycloudy", PARTLY_CLOUDY},
      {"cloudy", CLOUDY},     {"rainy", RAINY},                 {"pouring", POURING},
      {"lightning", LIGHTNING}, {"lightning-rainy", LIGHTNING_RAINY}, {"snowy", SNOWY},
      {"snowy-rainy", SNOWY_RAINY}, {"hail", HAIL},             {"fog", FOG},
      {"windy", WINDY},       {"windy-variant", WINDY_VARIANT}, {"exceptional", EXCEPTIONAL},
  };
  for (const auto &m : MAP) {
    if (s == m.state)
      return m.weather;
  }
  return UNKNOWN;
}

// 'a' straight rays, 'b' slanting rays, 'o' disc, 'e' its rounded corners, 'O' its heart.
static const Sprite SUN = {8, 8,
                           "...aa..."
                           ".b....b."
                           "..eooe.."
                           "a.oOOo.a"
                           "a.oOOo.a"
                           "..eooe.."
                           ".b....b."
                           "...aa..."};

// A crescent, and a smaller one peeking above a cloud.
static const Sprite MOON = {6, 7,
                            "..mmm."
                            ".mm..."
                            "mm...."
                            "mm...."
                            "mm...."
                            ".mm..."
                            "..mmm."};
static const Sprite SMALL_MOON = {4, 5,
                                  ".mm."
                                  "mm.."
                                  "m..."
                                  "mm.."
                                  ".mm."};

// 'w' lit side, 'g' shaded underside.
static const Sprite CLOUD = {8, 4,
                             "...ww..."
                             ".wwwwww."
                             "wwwwwwww"
                             ".gggggg."};

static const Sprite BOLT = {4, 4,
                            "..y."
                            ".yy."
                            "yyy."
                            ".y.."};

// 'x' the triangle, 'k' the exclamation mark (unlit).
static const Sprite WARNING = {8, 7,
                               "...xx..."
                               "..xkkx.."
                               "..xkkx.."
                               ".xxkkxx."
                               ".xxxxxx."
                               "xxxkkxxx"
                               "xxxxxxxx"};

static const Sprite QUESTION = {5, 7,
                                ".qqq."
                                "q...q"
                                "....q"
                                "...q."
                                "..q.."
                                "....."
                                "..q.."};

static constexpr Rgb RAIN = {40, 120, 255};
static constexpr Rgb SNOW = {210, 225, 255};
static constexpr Rgb HAILSTONE = {150, 215, 255};
static constexpr Rgb FOG_BAND = {150, 150, 165};
static constexpr Rgb WIND = {160, 205, 255};
static constexpr Rgb STAR = {200, 200, 255};
static constexpr Rgb MOON_INK = {240, 215, 120};
static constexpr Rgb BOLT_INK = {255, 235, 40};

// Palette of the lit and shaded sides of a cloud: white, grey (behind another), dark (storm).
enum Tone : uint8_t { WHITE, GREY, DARK };

inline Rgb cloud_ink(char c, Tone tone) {
  static constexpr Rgb LIT[] = {{215, 220, 230}, {130, 135, 150}, {150, 150, 170}};
  static constexpr Rgb SHADE[] = {{120, 125, 140}, {100, 100, 115}, {100, 100, 120}};
  return c == 'g' ? SHADE[tone] : LIT[tone];
}

// Stateless pseudo-random draw, for the falling and twinkling things.
inline uint32_t hash(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}

class Icon {
 public:
  // The weather entity's state; anything else (unavailable, unknown...) shows a question mark.
  void set_condition(const std::string &state) {
    if (state == this->state_)
      return;
    this->state_ = state;
    this->weather_ = from_state(state);
  }
  Weather weather() const { return this->weather_; }

  // `dark`: the sun is down (a moon instead of the sun). `night`: night version.
  template<class Put> void draw(Put &&raw, uint32_t now, bool dark, bool night) {
    this->night_ = night;
    auto put = [&raw, night](int x, int y, Rgb c) {
      if (x < 0 || x >= ICON_W || y < 0 || y >= matrix_decor::HEIGHT)
        return;
      if (!night || matrix_decor::to_night(c))
        raw(x, y, c);
    };
    switch (this->weather_) {
      case SUNNY:
        if (dark)
          this->draw_clear_night_(put, now);
        else
          this->draw_sun_(put, now, 0, 0);
        break;
      case CLEAR_NIGHT:
        this->draw_clear_night_(put, now);
        break;
      case PARTLY_CLOUDY:
        if (dark)
          matrix_decor::blit(put, SMALL_MOON, 4, 0, false, [](char) { return MOON_INK; });
        else
          this->draw_sun_(put, now, 1, -2);
        this->draw_cloud_(put, CLOUD, drift_(now, 4200, 0), 3, WHITE, true);
        break;
      case CLOUDY:
        this->draw_cloud_(put, CLOUD, 1 - drift_(now, 5200, 0.5f), 0, GREY, false);
        this->draw_cloud_(put, CLOUD, drift_(now, 4200, 0), 3, WHITE, true);
        break;
      case RAINY:
        this->draw_cloud_(put, CLOUD, 0, 0, WHITE, false);
        this->draw_rain_(put, now, 4, 130, 1);
        break;
      case POURING:
        this->draw_cloud_(put, CLOUD, 0, 0, GREY, false);
        this->draw_rain_(put, now, 6, 75, 2);
        break;
      case LIGHTNING:
        this->draw_storm_(put, now, false);
        break;
      case LIGHTNING_RAINY:
        this->draw_storm_(put, now, true);
        break;
      case SNOWY:
        this->draw_cloud_(put, CLOUD, 0, 0, WHITE, false);
        this->draw_snow_(put, now, 4, false);
        break;
      case SNOWY_RAINY:
        this->draw_cloud_(put, CLOUD, 0, 0, WHITE, false);
        this->draw_snow_(put, now, 4, true);
        break;
      case HAIL:
        this->draw_cloud_(put, CLOUD, 0, 0, GREY, false);
        this->draw_hail_(put, now);
        break;
      case FOG:
        this->draw_fog_(put, now);
        break;
      case WINDY: {
        static const int8_t ROWS[] = {1, 4, 6};
        this->draw_wind_(put, now, ROWS, 3);
        break;
      }
      case WINDY_VARIANT: {
        static const int8_t ROWS[] = {5, 7};
        this->draw_cloud_(put, CLOUD, 0, 0, WHITE, false);
        this->draw_wind_(put, now, ROWS, 2);
        break;
      }
      case EXCEPTIONAL: {
        float k = 0.6f + 0.4f * (0.5f + 0.5f * std::sin(now * TWO_PI / 1200.0f));
        matrix_decor::blit(put, WARNING, 0, 1, false, [k](char c) { return c == 'k' ? BLACK : scale({255, 140, 0}, k); });
        break;
      }
      default:
        matrix_decor::blit(put, QUESTION, 2, 1, false, [](char) { return Rgb{130, 130, 130}; });
        break;
    }
  }

 protected:
  // Sideways sway of a cloud: -1, 0 or +1 column over `period` ms.
  static int drift_(uint32_t now, uint32_t period, float phase) {
    return (int) std::lround(std::sin(now * TWO_PI / period + phase * TWO_PI));
  }

  // At night a cloud in front of something (sun, moon, another cloud) is ringed with unlit pixels:
  // all in one red, they would melt into one blob.
  template<class Put> void draw_cloud_(Put &put, const Sprite &s, int x, int y, Tone tone, bool front) {
    auto ink = [tone](char c) { return cloud_ink(c, tone); };
    if (this->night_ && front)
      matrix_decor::blit_outlined(put, s, x, y, false, ink);
    else
      matrix_decor::blit(put, s, x, y, false, ink);
  }

  // The straight and slanting rays take turns at shining; the heart of the disc shimmers.
  template<class Put> void draw_sun_(Put &put, uint32_t now, int x, int y) {
    float a = std::sin(now * TWO_PI / 1600.0f);
    float heart = 0.85f + 0.15f * std::sin(now * TWO_PI / 700.0f);
    matrix_decor::blit(put, SUN, x, y, false, [a, heart](char c) -> Rgb {
      switch (c) {
        case 'a':
          return scale({255, 140, 0}, 0.7f + 0.3f * a);
        case 'b':
          return scale({255, 140, 0}, 0.7f - 0.3f * a);
        case 'e':
          return {200, 120, 0};
        case 'O':
          return scale({255, 225, 60}, heart);
        default:
          return {255, 175, 0};
      }
    });
  }

  template<class Put> void draw_moon_(Put &put, int x, int y) {
    matrix_decor::blit(put, MOON, x, y, false, [](char) { return MOON_INK; });
  }

  // The moon and three stars, each fading in and out on its own rhythm.
  template<class Put> void draw_clear_night_(Put &put, uint32_t now) {
    this->draw_moon_(put, 0, 0);
    static const int8_t STARS[][2] = {{6, 1}, {4, 4}, {7, 6}};
    static const uint16_t PERIODS[] = {2300, 3100, 2700};
    for (int i = 0; i < 3; i++) {
      float k = 0.5f + 0.5f * std::sin(now * TWO_PI / PERIODS[i] + i * 2.1f);
      put(STARS[i][0], STARS[i][1], scale(STAR, k));
    }
  }

  // Drops fall from under the cloud (row 4) to the bottom, `streams` of them at a time, one row
  // every `step` ms, `len` pixels long; each drop picks its column anew.
  template<class Put> void draw_rain_(Put &put, uint32_t now, int streams, uint32_t step, int len) {
    const int top = 4, span = matrix_decor::HEIGHT - top;
    for (int i = 0; i < streams; i++) {
      uint32_t cycle = (span + len + 1) * step;
      uint32_t t = now + i * cycle / streams + i * 37;
      uint32_t n = t / cycle;
      int x = 1 + (int) (hash(n * 7919 + i * 104729) % 6);
      int head = top + (int) ((t % cycle) / step);
      for (int k = 0; k < len; k++)
        put(x, head - k, k == 0 ? RAIN : scale(RAIN, 0.55f));
    }
  }

  // Flakes drift down slowly, swaying; with `mixed`, every other one is a drop of rain.
  template<class Put> void draw_snow_(Put &put, uint32_t now, int streams, bool mixed) {
    const int top = 4, span = matrix_decor::HEIGHT - top;
    for (int i = 0; i < streams; i++) {
      bool drop = mixed && i % 2 == 1;
      uint32_t step = drop ? 130 : 300;
      uint32_t cycle = (span + 1) * step;
      uint32_t t = now + i * cycle / streams + i * 53;
      uint32_t n = t / cycle;
      int x = 1 + (int) (hash(n * 7919 + i * 104729) % 6);
      int y = top + (int) ((t % cycle) / step);
      if (!drop)
        x += (y + (int) n) % 2;  // sways from side to side as it falls
      put(x, y, drop ? RAIN : SNOW);
    }
  }

  // Hailstones fall fast and bounce once off the bottom.
  template<class Put> void draw_hail_(Put &put, uint32_t now) {
    const uint32_t step = 70;
    const int top = 4;
    for (int i = 0; i < 3; i++) {
      uint32_t cycle = 9 * step;
      uint32_t t = now + i * cycle / 3 + i * 41;
      uint32_t n = t / cycle;
      int x = 1 + (int) (hash(n * 7919 + i * 104729) % 6);
      int f = (int) ((t % cycle) / step);  // 0-3 falling, 4-5 bouncing up, 6-7 back down
      static const int8_t PATH[] = {0, 1, 2, 3, 2, 2, 3, -1, -1};
      if (PATH[f] >= 0)
        put(x, top + PATH[f], HAILSTONE);
    }
  }

  // A dark cloud and its bolt, with rain or not; now and then the bolt strikes: two short flashes,
  // the cloud lit from inside. At night the bolt is ringed with unlit pixels, apart from the cloud.
  template<class Put> void draw_storm_(Put &put, uint32_t now, bool rain) {
    const uint32_t period = 2600;
    uint32_t n = now / period, t = now % period;
    uint32_t at = 300 + hash(n * 31 + 7) % 1400;  // when it strikes in this period
    bool flash = (t >= at && t < at + 90) || (t >= at + 170 && t < at + 260);
    if (flash) {
      matrix_decor::blit(put, CLOUD, 0, 0, false, [](char c) { return c == 'g' ? Rgb{150, 150, 170} : Rgb{255, 255, 230}; });
    } else {
      this->draw_cloud_(put, CLOUD, 0, 0, DARK, false);
    }
    if (rain)
      this->draw_rain_(put, now, 3, 110, 1);
    Rgb bolt = flash ? Rgb{255, 255, 200} : BOLT_INK;
    if (this->night_)
      matrix_decor::blit_outlined(put, BOLT, 2, 4, false, [bolt](char) { return bolt; });
    else
      matrix_decor::blit(put, BOLT, 2, 4, false, [bolt](char) { return bolt; });
  }

  // Four bands of fog slide sideways, two one way, two the other, at their own speeds.
  template<class Put> void draw_fog_(Put &put, uint32_t now) {
    static const char *const BAND = "fffff.ffff..ffff.fff..";
    const int len = 22;
    static const uint16_t SPEED[] = {260, 340, 300, 380};  // ms per column
    for (int b = 0; b < 4; b++) {
      int shift = (int) (now / SPEED[b]) % len;
      if (b % 2)
        shift = len - shift;
      int y = 1 + 2 * b;
      for (int x = 0; x < ICON_W - 1; x++) {
        if (BAND[(x + shift + b * 5) % len] == 'f')
          put(x, y, FOG_BAND);
      }
    }
  }

  // Gusts blow across, from left to right: streaks with fading tails, one on each of the rows.
  template<class Put> void draw_wind_(Put &put, uint32_t now, const int8_t *ys, int rows) {
    const int len = 5;
    const uint32_t step = 60;  // ms per column
    const int travel = ICON_W + len + 1;
    for (int r = 0; r < rows; r++) {
      uint32_t t = now + r * (travel * step / rows) + r * 90;
      int head = (int) ((t / step) % travel) - 1;
      for (int k = 0; k < len; k++)
        put(head - k, ys[r], scale(WIND, 1.0f - 0.17f * k));
    }
  }

  std::string state_;
  Weather weather_{UNKNOWN};
  bool night_{false};
};

}  // namespace matrix_weather

// The clock's instance, drawn from the display lambda.
inline matrix_weather::Icon weather_icon;
