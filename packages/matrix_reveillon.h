#pragma once
// New Year's Eve decor of the 32x8 matrix clock (packages/matrix_display.yaml): a champagne flute
// with rising bubbles in place of the clock icon and, every minute or two, something passing over
// the time (fireworks, a shower of confetti, a bottle popping its cork, the new year's number, or
// the flute itself going to clink with another one). Same drawing contract as matrix_christmas.h.
#include <cstdio>
#include <cstdlib>
#include "matrix_decor.h"

namespace matrix_reveillon {

using matrix_decor::BLACK;
using matrix_decor::Rgb;
using matrix_decor::Sprite;
using matrix_decor::TWO_PI;
using matrix_decor::blit;
using matrix_decor::put_clipped;
using matrix_decor::scale;

// 'w' glass, 'f' foam, 'c' champagne. Its inside: foam on row 1, champagne on rows 2-4 (columns
// 2-4) and row 5 (column 3).
static const Sprite FLUTE = {7, 8,
                             ".w...w."
                             ".wfffw."
                             ".wcccw."
                             ".wcccw."
                             ".wcccw."
                             "..wcw.."
                             "...w..."
                             "..www.."};
// The same flute leaning right, to clink: rows 0-3 one column further.
static const Sprite FLUTE_LEANING = {7, 8,
                                     "..w...w"
                                     "..wfffw"
                                     "..wcccw"
                                     "..wcccw"
                                     ".wcccw."
                                     "..wcw.."
                                     "...w..."
                                     "..www.."};

// Lying down, neck to the right: 'B' bottle, 'L' label, 'f' foil, 'K' cork.
static const Sprite BOTTLE = {12, 4,
                              ".BBBBBBB...."
                              "BBLLLBBBBBfK"
                              "BBLLLBBBBBfK"
                              ".BBBBBBB...."};
static const Sprite BOTTLE_OPEN = {12, 4,
                                   ".BBBBBBB...."
                                   "BBLLLBBBBBf."
                                   "BBLLLBBBBBf."
                                   ".BBBBBBB...."};

// Digits of the year, 3x5.
static const char *const DIGITS[10] = {
    "####.##.##.####", ".#.##..#..#.###", "###..#####..###", "###..#.##..####", "#.##.####..#..#",
    "####..###..####", "####..####.####", "###..#..#.#..#.", "####.#####.####", "####.####..####",
};

static constexpr Rgb GLASS = {110, 130, 160};
static constexpr Rgb CHAMPAGNE = {230, 150, 0};
static constexpr Rgb FOAM = {255, 225, 150};
static constexpr Rgb BUBBLE = {255, 250, 220};
static constexpr Rgb GLINT = {255, 255, 255};
static constexpr Rgb GOLD = {255, 180, 0};
static constexpr Rgb WHITE_GOLD = {255, 240, 190};
// Colours of the fireworks and of the confetti.
static constexpr Rgb COLOURS[] = {{255, 30, 30}, {255, 180, 0}, {30, 255, 70}, {50, 110, 255}, {255, 50, 190}, {170, 90, 255}};
static constexpr int COLOUR_COUNT = sizeof(COLOURS) / sizeof(COLOURS[0]);

inline Rgb ink(char c) {
  switch (c) {
    case 'w':
      return GLASS;
    case 'f':
      return FOAM;
    case 'c':
      return CHAMPAGNE;
    case 'B':
      return {0, 110, 35};  // bottle
    case 'L':
      return {230, 200, 130};  // label
    case 'K':
      return {170, 100, 30};  // cork
    default:
      return BLACK;
  }
}

inline Rgb mix(Rgb a, Rgb b, float k) {
  if (k <= 0.0f)
    return a;
  if (k >= 1.0f)
    return b;
  return {(uint8_t) (a.r + (b.r - a.r) * k), (uint8_t) (a.g + (b.g - a.g) * k), (uint8_t) (a.b + (b.b - a.b) * k)};
}

enum Kind : uint8_t { NONE, FIREWORKS, CONFETTI, CORK, YEAR, TOAST, KIND_COUNT };

class Decor : public matrix_decor::Cast {
 public:
  Decor() : Cast(KIND_COUNT - 1, "L") {}

  // The year the clock wishes: the coming one in December, the current one after (0: unknown,
  // the year does not pass).
  void set_year(int year) {
    if (year == this->year_)
      return;
    this->year_ = year;
    if (year <= 0 || year > 9999)
      return;
    char digits[5];
    snprintf(digits, sizeof(digits), "%04d", year);
    // One letter per column ('a' + column), so the glint can sweep along the number.
    for (int y = 0; y < YEAR_H; y++) {
      for (int x = 0; x < YEAR_W; x++) {
        int d = x / 4, dx = x % 4;
        bool on = dx < 3 && DIGITS[digits[d] - '0'][y * 3 + dx] == '#';
        this->year_px_[y * YEAR_W + x] = on ? (char) ('a' + x) : '.';
      }
    }
    this->year_px_[YEAR_W * YEAR_H] = '\0';
  }

  // Starts a character now; NONE picks one at random, never the previous one.
  void start(uint32_t now, Kind kind = NONE) {
    int k = this->pick_(now, kind);
    if (k == YEAR && this->year_ <= 0 && kind == NONE)
      this->pick_(now, NONE);  // no year to show: another one
    for (auto &p : this->parts_)
      p.life = 0;
    this->emit_at_ = now;
    this->popped_ = false;
    this->clinked_ = false;
    // Three rockets in a row, of three colours, not too close to each other.
    uint32_t at = 0;
    int last_x = -10;
    for (auto &r : this->rockets_) {
      int x;
      do {
        x = 12 + (int) (this->next_() % 19);
      } while (std::abs(x - last_x) < 6);
      last_x = x;
      r.x = (int8_t) x;
      r.burst_y = (int8_t) (1 + this->next_() % 3);
      r.launch = (uint16_t) at;
      r.burst = false;
      at += this->between_(500, 900);
    }
    int c0 = (int) (this->next_() % COLOUR_COUNT);
    for (int i = 0; i < ROCKETS; i++)
      this->rockets_[i].colour = (uint8_t) ((c0 + 2 * i) % COLOUR_COUNT);
    at = 0;
    for (auto &c : this->confetti_) {
      c.x = (int8_t) (this->next_() % matrix_decor::WIDTH);
      c.born = (uint16_t) at;
      c.step = (uint16_t) this->between_(230, 380);
      c.phase = this->unit_() * TWO_PI;
      c.colour = (uint8_t) (this->next_() % COLOUR_COUNT);
      c.flip = (uint8_t) this->between_(90, 200);
      at += this->between_(100, 240);
    }
  }

  // Draws the flute at (0, 0) (it moves to clink, see draw_toast_()), then the current character.
  // `colon_x` (the column of the time's colon) is unused: same signature as the Halloween decor.
  template<class Put> void draw(Put &&raw, uint32_t now, int colon_x, bool night = false) {
    auto put = this->night_filter_(raw, night);
    (void) colon_x;
    if (this->due_(now))
      this->start(now);
    uint32_t t = now - this->start_at_;
    if (this->kind_ == TOAST)
      this->draw_flute_(put, now, toast_x_(t, true), toast_leaning_(t));
    else
      this->draw_flute_(put, now, 0, false);
    if (this->kind_ == NONE)
      return;
    bool running = false;
    switch (this->kind_) {
      case FIREWORKS:
        running = this->draw_fireworks_(put, now, t);
        break;
      case CONFETTI:
        running = this->draw_confetti_(put, t);
        break;
      case CORK:
        running = this->draw_cork_(put, now, t);
        break;
      case YEAR:
        running = this->draw_year_(put, now, t);
        break;
      case TOAST:
        running = this->draw_toast_(put, now, t);
        break;
      default:
        break;
    }
    if (!running)
      this->done_(now);
  }

 protected:
  static constexpr int ROCKETS = 3;
  static constexpr int YEAR_W = 15, YEAR_H = 5;

  // A spark (fireworks, foam, clink): thrown from (x, y) at (vx, vy) px/s, falling at g px/s²,
  // fading over its life. A crackling one flickers at the end of its life.
  struct Particle {
    float x, y, vx, vy, g;
    uint32_t born;
    uint16_t life;  // ms, 0 = free slot
    Rgb colour;
    bool crackle;
  };

  struct Rocket {
    int8_t x, burst_y;
    uint16_t launch;  // ms after the start
    uint8_t colour;
    bool burst;
  };

  struct Confetto {
    int8_t x;
    uint16_t born;  // ms after the start
    uint16_t step;  // ms per row
    float phase;    // of its sideways drift
    uint8_t colour;
    uint8_t flip;  // ms per side: it shows its bright side then its dim one
  };

  struct Bubble {
    int8_t x, y0;
    uint32_t born;
    uint16_t step;  // ms per row, 0 = free slot
  };

  void throw_(uint32_t now, float x, float y, float vx, float vy, float g, uint16_t life, Rgb colour, bool crackle) {
    for (auto &p : this->parts_) {
      if (p.life != 0)
        continue;
      p = {x, y, vx, vy, g, now, life, colour, crackle};
      return;
    }
  }

  // Returns true while a particle is alive.
  template<class Put> bool draw_particles_(Put &put, uint32_t now) {
    bool alive = false;
    for (auto &p : this->parts_) {
      if (p.life == 0)
        continue;
      uint32_t age = now - p.born;
      if (age >= p.life) {
        p.life = 0;
        continue;
      }
      alive = true;
      float f = (float) age / p.life;
      if (p.crackle && f > 0.55f && this->next_() % 3 == 0)
        continue;
      float s = age / 1000.0f;
      int x = (int) std::lround(p.x + p.vx * s);
      int y = (int) std::lround(p.y + p.vy * s + 0.5f * p.g * s * s);
      put_clipped(put, x, y, scale(p.colour, 1.0f - f * f));
    }
    return alive;
  }

  // Bubbles rise from the bottom of the glass, one row every 180-300 ms, and burst in the foam,
  // which flashes there. Now and then a glint runs down the glass. At night the champagne is lit
  // and its bubbles are holes; away from its place (to clink), the flute is ringed with unlit
  // pixels like the characters, not to melt into the time.
  template<class Put> void draw_flute_(Put &put, uint32_t now, int x0, bool leaning) {
    if ((int32_t) (now - this->bubble_at_) >= 0) {
      for (auto &b : this->bubbles_) {
        if (b.step != 0)
          continue;
        b.x = (int8_t) (2 + this->next_() % 3);
        b.y0 = (int8_t) (b.x == 3 ? 5 : 4);
        b.born = now;
        b.step = (uint16_t) this->between_(180, 300);
        break;
      }
      this->bubble_at_ = now + this->between_(250, 650);
    }
    if ((int32_t) (now - this->glint_at_) >= 0 && now - this->glint_at_ > 800)
      this->glint_at_ = now + this->between_(3000, 7000);
    int glint_row = (int32_t) (now - this->glint_at_) >= 0 ? (int) ((now - this->glint_at_) / 90) : -1;
    bool hole[8][7] = {};
    bool burst[7] = {};
    for (auto &b : this->bubbles_) {
      if (b.step == 0)
        continue;
      int y = b.y0 - (int) ((now - b.born) / b.step);
      if (y < 2) {
        this->foam_at_[b.x] = now;
        b.step = 0;
        continue;
      }
      hole[y][b.x] = true;
    }
    for (int x = 2; x <= 4; x++)
      burst[x] = now - this->foam_at_[x] < 160;
    const Sprite &s = leaning ? FLUTE_LEANING : FLUTE;
    if (this->night_ && x0 != 0) {
      for (int y = 0; y < s.h; y++)
        for (int x = 0; x < s.w; x++)
          if (s.px[y * s.w + x] != '.')
            for (int dy = -1; dy <= 1; dy++)
              for (int dx = -1; dx <= 1; dx++)
                put_clipped(put, x0 + x + dx, y + dy, BLACK);
    }
    for (int y = 0; y < s.h; y++) {
      int shift = leaning && y <= 3 ? 1 : 0;  // the bubbles and the glint lean with the glass
      for (int x = 0; x < s.w; x++) {
        char c = s.px[y * s.w + x];
        if (c == '.')
          continue;
        int ux = x - shift;  // column in the upright flute
        Rgb col = ink(c);
        if (ux >= 0 && hole[y][ux])
          col = this->night_ ? BLACK : BUBBLE;
        else if (c == 'f' && burst[ux] && !this->night_)
          col = BUBBLE;
        else if (c == 'w' && ux <= 2 && y == glint_row && !this->night_)
          col = GLINT;
        put_clipped(put, x0 + x, y, col);
      }
    }
  }

  // Three rockets rise over the time one after another and burst into sparks that fall.
  template<class Put> bool draw_fireworks_(Put &put, uint32_t now, uint32_t t) {
    bool running = false;
    for (auto &r : this->rockets_) {
      if (r.burst)
        continue;
      running = true;
      if (t < r.launch)
        continue;
      uint32_t climb = 110 * (7 - r.burst_y);
      uint32_t a = t - r.launch;
      if (a >= climb) {
        r.burst = true;
        Rgb c = COLOURS[r.colour];
        for (int k = 0; k < 14; k++) {
          float ang = k * TWO_PI / 14 + (this->unit_() - 0.5f) * 0.3f;
          float v = 5.0f + 2.5f * this->unit_();
          this->throw_(now, r.x, r.burst_y, std::cos(ang) * v, std::sin(ang) * v, 6.0f,
                       (uint16_t) this->between_(900, 1400), c, this->next_() % 2);
        }
        this->throw_(now, r.x, r.burst_y, 0, 0, 0, 90, GLINT, false);  // the flash
        continue;
      }
      float y = 7.0f - (7 - r.burst_y) * (float) a / climb;
      int yi = (int) std::lround(y);
      put_clipped(put, r.x, yi + 2, scale(WHITE_GOLD, 0.15f));
      put_clipped(put, r.x, yi + 1, scale(WHITE_GOLD, 0.45f));
      put_clipped(put, r.x, yi, WHITE_GOLD);
    }
    return this->draw_particles_(put, now) || running;
  }

  // Confetti fall one after another over the whole clock, drifting and fluttering.
  template<class Put> bool draw_confetti_(Put &put, uint32_t t) {
    bool falling = false;
    for (const auto &c : this->confetti_) {
      if (t < c.born) {
        falling = true;
        continue;
      }
      uint32_t a = t - c.born;
      int y = (int) (a / c.step) - 1;
      if (y >= matrix_decor::HEIGHT)
        continue;
      falling = true;
      int x = c.x + (int) std::lround(1.2f * std::sin(t * TWO_PI / 1300.0f + c.phase));
      bool bright = (a / c.flip) % 2 == 0;
      put_clipped(put, x, y, scale(COLOURS[c.colour], bright ? 1.0f : 0.45f));
    }
    return falling;
  }

  // A bottle slides in, shakes, pops its cork (which flies off ahead, with a spray of foam), then
  // slides out the other way.
  template<class Put> bool draw_cork_(Put &put, uint32_t now, uint32_t t) {
    const uint32_t in = 1300, shake = 800, stay = 1300, out = 1300;
    const int w = BOTTLE.w, y = 3;
    int stop = (matrix_decor::WIDTH - w) / 2 - this->dir_ * 3;
    int from = this->dir_ > 0 ? -w : matrix_decor::WIDTH;
    int to = this->dir_ > 0 ? matrix_decor::WIDTH : -w;
    uint32_t pop = in + shake, leave = pop + stay;
    int x;
    if (t < in) {
      float f = (float) t / in;
      x = from + (int) std::lround((stop - from) * (1.0f - (1.0f - f) * (1.0f - f)));
    } else if (t < pop) {
      x = stop + ((t / 70) % 2 ? this->dir_ : 0);
    } else if (t < leave) {
      x = stop;
    } else {
      float f = (float) (t - leave) / out;
      x = stop + (int) std::lround((to - stop) * f * f);
    }
    // Where the cork sits: in front of the neck.
    float neck_x = this->dir_ > 0 ? x + w - 1 : x;
    if (t >= pop && !this->popped_) {
      this->popped_ = true;
      this->cork_at_ = now;
      this->emit_at_ = now;
      this->throw_(now, neck_x + this->dir_, y + 1, 0, 0, 0, 90, GLINT, false);  // the pop
    }
    bool spraying = this->popped_ && now - this->cork_at_ < 1000;
    if (spraying && (int32_t) (now - this->emit_at_) >= 0) {
      this->emit_at_ = now + 30;
      bool white = this->next_() % 2;
      this->throw_(now, neck_x + this->dir_, y + 1 + (int) (this->next_() % 2), this->dir_ * (10.0f + 10.0f * this->unit_()),
                   -(2.0f + 6.0f * this->unit_()), 14.0f, (uint16_t) this->between_(400, 800), white ? WHITE_GOLD : FOAM, false);
    }
    bool sparks = this->draw_particles_(put, now);
    bool cork = false;
    if (this->popped_) {
      // The cork flies off ahead, up then down.
      float s = (now - this->cork_at_) / 1000.0f;
      int cx = (int) std::lround(neck_x + this->dir_ * (1.0f + 26.0f * s));
      int cy = (int) std::lround(y + 1 - 10.0f * s + 12.5f * s * s);
      cork = cx > -2 && cx < matrix_decor::WIDTH + 1 && cy < matrix_decor::HEIGHT;
      put_clipped(put, cx, cy, ink('K'));
      put_clipped(put, cx + this->dir_, cy, ink('K'));
    }
    bool bottle = t < leave + out;
    if (bottle)
      this->sprite_(put, this->popped_ ? BOTTLE_OPEN : BOTTLE, x, y, this->dir_ < 0, ink);
    return bottle || cork || sparks;
  }

  // The new year's number passes over the time, ringed with unlit pixels to stand out from it, a
  // glint sweeping along it and golden dust behind.
  template<class Put> bool draw_year_(Put &put, uint32_t now, uint32_t t) {
    const uint32_t dur = 4800;
    bool passing = t < dur;
    int x = this->across_(t, dur, YEAR_W);
    if (passing && (int32_t) (now - this->emit_at_) >= 0) {
      this->emit_at_ = now + 70;
      float dx = this->dir_ > 0 ? x - 1 : x + YEAR_W;
      bool white = this->next_() % 3 == 0;
      this->throw_(now, dx, 1 + (int) (this->next_() % 6), 0, 1.5f, 0, (uint16_t) this->between_(300, 700),
                   white ? WHITE_GOLD : GOLD, true);
    }
    bool dust = this->draw_particles_(put, now);
    if (passing) {
      float band = (float) (t % 1100) / 1100.0f * (YEAR_W + 8) - 4;
      Sprite s = {YEAR_W, YEAR_H, this->year_px_};
      matrix_decor::blit_outlined(put, s, x, 2, false, [band](char c) {
        float d = std::fabs((c - 'a') - band);
        return mix(GOLD, WHITE_GOLD, 1.0f - d / 2.5f);
      });
    }
    return passing || dust;
  }

  // The flute leaves its place to meet another one coming from the other side; they lean together
  // and clink (a burst of sparks), then each goes back.
  static constexpr uint32_t TOAST_IN = 1400, TOAST_LEAN = 400, TOAST_REST = 500, TOAST_OUT = 1400;
  static constexpr int TOAST_LEFT = 9, TOAST_RIGHT = 16;  // leaning, their rims touch (columns 15 and 16)

  // x of the flute (`mine`, from its place) or of the other one (from beyond the right edge).
  static int toast_x_(uint32_t t, bool mine) {
    const int from = mine ? 0 : matrix_decor::WIDTH, to = mine ? TOAST_LEFT : TOAST_RIGHT;
    const uint32_t back = TOAST_IN + TOAST_LEAN + TOAST_REST;
    float f;
    if (t < TOAST_IN) {
      f = (float) t / TOAST_IN;
      f = 1.0f - (1.0f - f) * (1.0f - f);
    } else if (t < back) {
      f = 1.0f;
    } else {
      f = (float) (t - back) / TOAST_OUT;
      f = f >= 1.0f ? 0.0f : 1.0f - f * f;
    }
    return from + (int) std::lround((to - from) * f);
  }
  static bool toast_leaning_(uint32_t t) { return t >= TOAST_IN && t < TOAST_IN + TOAST_LEAN; }

  template<class Put> bool draw_toast_(Put &put, uint32_t now, uint32_t t) {
    if (toast_leaning_(t) && !this->clinked_) {
      this->clinked_ = true;
      this->throw_(now, 15.5f, 0.0f, 0, 0, 0, 120, GLINT, false);  // the clink
      for (int k = 0; k < 14; k++) {
        float ang = this->unit_() * TWO_PI;
        float v = 4.0f + 4.0f * this->unit_();
        this->throw_(now, 15.5f, 0.5f, std::cos(ang) * v, std::sin(ang) * v - 2.0f, 12.0f,
                     (uint16_t) this->between_(400, 800), this->next_() % 2 ? GOLD : WHITE_GOLD, true);
      }
    }
    bool sparks = this->draw_particles_(put, now);
    bool glasses = t < TOAST_IN + TOAST_LEAN + TOAST_REST + TOAST_OUT;
    if (glasses)
      this->sprite_(put, toast_leaning_(t) ? FLUTE_LEANING : FLUTE, toast_x_(t, false), 0, true, ink);
    return glasses || sparks;
  }

  int year_{0};
  char year_px_[YEAR_W * YEAR_H + 1]{};
  Particle parts_[48]{};
  uint32_t emit_at_{0};
  Rocket rockets_[ROCKETS]{};
  Confetto confetti_[22]{};
  bool popped_{false};
  uint32_t cork_at_{0};
  bool clinked_{false};
  Bubble bubbles_[4]{};
  uint32_t bubble_at_{0};
  uint32_t foam_at_[7]{};
  uint32_t glint_at_{0};
};

}  // namespace matrix_reveillon

// The clock's instance, drawn from the display lambda.
inline matrix_reveillon::Decor reveillon_decor;
