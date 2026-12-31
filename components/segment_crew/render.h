#pragma once
// Zeichnet die 320x240-Szene von SegmentCrew (MIT, github.com/pcupit/segmentcrew) in einen RGB565-Puffer.
#include <initializer_list>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "Crew.hpp"

namespace esphome::segment_crew {

using scene::Point;
using scene::Face;
constexpr int W = 320, H = 240;
constexpr uint16_t BACK = 0x0000, DARK = 0x10e4, GREEN = 0x3fee, INK = 0x0842, STEEL = 0x7410, BLUE = 0x2b71,
                   YELLOW = 0xff05, ORANGE = 0xfba0, CREAM = 0xe73c, WHITE = 0xffff, SKIN = 0xfe0f, SHINE = 0xfff4;

struct Canvas {
  uint16_t *px;
  int dx = 0;  // waagerechte Verschiebung

  void set(int x, int y, uint16_t c) {
    x += dx;
    if (x >= 0 && x < W && y >= 0 && y < H) px[y * W + x] = c;
  }
  void rect(int x, int y, int w, int h, uint16_t c) {
    for (int j = y; j < y + h; ++j)
      for (int i = x; i < x + w; ++i) set(i, j, c);
  }
  void line(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) {
      set(x0, y0, c);
      if (x0 == x1 && y0 == y1) break;
      int e = 2 * err;
      if (e >= dy) { err += dy; x0 += sx; }
      if (e <= dx) { err += dx; y0 += sy; }
    }
  }
  static int edge(Point a, Point b, int x, int y) { return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x); }
  void triangle(Point a, Point b, Point c, uint16_t color) {
    int x0 = a.x, x1 = a.x, y0 = a.y, y1 = a.y;
    for (Point p : {b, c}) {
      if (p.x < x0) x0 = p.x;
      if (p.x > x1) x1 = p.x;
      if (p.y < y0) y0 = p.y;
      if (p.y > y1) y1 = p.y;
    }
    for (int y = y0; y <= y1; ++y)
      for (int x = x0; x <= x1; ++x) {
        int u = edge(a, b, x, y), v = edge(b, c, x, y), w = edge(c, a, x, y);
        if ((u >= 0 && v >= 0 && w >= 0) || (u <= 0 && v <= 0 && w <= 0)) set(x, y, color);
      }
  }
  void circle(int cx, int cy, int r, uint16_t c) {
    for (int y = -r; y <= r; ++y)
      for (int x = -r; x <= r; ++x)
        if (x * x + y * y <= r * r + r) set(cx + x, cy + y, c);
  }
};

inline void bar(Canvas &out, const Point *v, int x, int y) {
  auto at = [&](int i) { return Point{x + v[i].x, y + v[i].y}; };
  for (int i = 1; i < 5; ++i) out.triangle(at(0), at(i), at(i + 1), WHITE);
  for (int i = 0; i < 6; ++i) {
    Point a = at(i), b = at((i + 1) % 6);
    out.line(a.x, a.y, b.x, b.y, GREEN);
  }
}

// Kopfzeile: nur Ziffern, ':', '.' und '-'
inline void text(Canvas &out, int x, const char *s) {
  static const uint8_t glyphs[][7] = {
      {14, 17, 17, 17, 17, 17, 14}, {4, 12, 4, 4, 4, 4, 14}, {14, 17, 1, 2, 4, 8, 31}, {30, 1, 1, 14, 1, 1, 30},
      {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30}, {14, 16, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},
      {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 1, 14}, {0, 0, 4, 0, 4, 0, 0}, {0, 0, 0, 0, 0, 0, 4},
      {0, 0, 0, 14, 0, 0, 0}};
  for (; *s; ++s, x += 14) {
    int id = *s == ':' ? 10 : *s == '.' ? 11 : *s == '-' ? 12 : *s - '0';
    for (int row = 0; row < 7; ++row)
      for (int col = 0; col < 5; ++col)
        if (glyphs[id][row] & (16 >> col)) out.rect(x + 2 * col, 11 + 3 * row, 2, 3, WHITE);
  }
}

inline void ladder(Canvas &out, const crew::Job &j, const crew::Pose &p) {
  if (p.ladder >= p.ground) return;
  int x = j.ladderX();
  for (int side : {-7, 7}) out.rect(x + side, p.ladder, 2, p.ground - p.ladder, STEEL);
  for (int y = p.ground - 5; y >= p.ladder; y -= 9) out.rect(x - 5, y, 12, 2, STEEL);
}

// kind: 0 Frosch mit Rucksack, 1 runder Roboter, 2 Maulwurf mit Grubenlampe, 3 Yeti mit Schal
inline void worker(Canvas &out, const crew::Pose &p, int kind) {
  int x = p.x, y = p.feet;
  if (x < -14 || x > 334) return;
  const int d = p.direction;
  const bool walking = y == p.ground && p.step != 0;
  if (walking && p.step == 1) y -= 3;  // kleiner Huepfer
  const uint16_t body[] = {0x4e68, 0xad75, 0x7a85, 0xef7d};
  const uint16_t limb[] = {0x3566, STEEL, 0x5a03, 0xbe1b};
  for (int s : {-1, 1}) {
    int f = y - (p.step * s > 0 ? 3 : 0);
    out.rect(x + s * 3 - 2, y - 8, 4, f - y + 8, limb[kind]);
    out.rect(x + s * 3 - 3 + (d > 0 ? 1 : 0), f - 2, 6, 3, kind == 1 ? INK : limb[kind]);
  }
  if (kind == 0) out.rect(x - 8 * d - 3, y - 18, 6, 10, ORANGE);  // Rucksack hinten
  if (kind == 1) {
    out.circle(x, y - 13, 7, body[1]);
    out.rect(x - 3, y - 14, 6, 4, INK);
    out.rect(x - 2, y - 13, 2, 2, p.step > 0 ? GREEN : YELLOW);
    out.rect(x - 5, y - 27, 11, 8, body[1]);
    out.rect(x - 4 + d, y - 25, 8, 4, INK);
    out.rect(x - 2 + 2 * d, y - 24, 3, 2, 0x07ff);
    out.rect(x, y - 31, 1, 4, STEEL);
    out.rect(x - 1, y - 33, 3, 3, p.step < 0 ? ORANGE : YELLOW);
  } else {
    out.rect(x - 6, y - 17, 12, 11, body[kind]);
    out.circle(x, y - 22, 6, body[kind]);
    if (kind == 0) {
      out.rect(x - 3, y - 14, 7, 7, 0xd7f0);  // heller Bauch
      for (int s : {-4, 4}) {
        out.circle(x + s + d, y - 28, 2, WHITE);
        out.rect(x + s + 2 * d, y - 29, 2, 2, INK);
      }
      out.rect(x - 4 + d, y - 20, 9, 1, INK);
    } else if (kind == 2) {
      out.rect(x - 6, y - 29, 12, 4, YELLOW);  // Helm mit Lampe
      out.rect(x + 5 * d - 1, y - 28, 3, 3, WHITE);
      out.rect(x + 2 * d - 2, y - 23, 2, 2, INK);
      out.rect(x + 2 * d + 2, y - 23, 2, 2, INK);
      out.circle(x + 5 * d, y - 19, 2, 0xfbb6);  // rosa Nase
    } else {
      for (int s : {-5, 4}) out.rect(x + s, y - 30, 2, 4, STEEL);  // Hoerner
      out.rect(x - 4 + d, y - 25, 9, 6, 0x9ebf);
      out.rect(x + d - 2, y - 24, 2, 2, INK);
      out.rect(x + d + 2, y - 24, 2, 2, INK);
      out.rect(x - 6, y - 17, 12, 3, 0xd8a7);  // Schal
      out.rect(x - 8 * d - 1, y - 16, 3, 8, 0xd8a7);
    }
  }
  for (int s : {-1, 1}) {
    int hand = p.carrying ? y - 17 : (y < p.ground && !walking ? y - 16 + s * p.step * 4 : y - 12 + s * p.step);
    int end = x + 7 * s;
    if (s * p.reach > 0) {
      end += p.reach;
      hand = y - 19;
    }
    for (int k = 0; k < 3; ++k) out.line(x + 4 * s, y - 15 + k, end, hand + k, limb[kind]);
    out.rect(end - 1, hand, 3, 3, body[kind]);
  }
}

// die urspruenglichen Bauarbeiter
inline void builder(Canvas &out, const crew::Pose &p) {
  int x = p.x, y = p.feet;
  if (x < -14 || x > 334) return;
  for (int s : {-1, 1}) {
    int f = y - (p.step * s > 0 ? 3 : 0);
    int leg = x + s * 3 + (y == p.ground ? s * p.step : 0);
    out.rect(leg - 2, y - 9, 4, f - y + 9, BLUE);
    out.rect(leg - 2 + (p.direction < 0 ? -1 : 0), f - 2, 5, 3, INK);
    out.rect(leg - 2, f - 2, 4, 1, CREAM);
  }
  y -= p.step == 1;
  out.rect(x - 6, y - 17, 12, 11, INK);
  out.rect(x - 5, y - 17, 10, 9, ORANGE);
  for (int s : {-3, 2}) out.rect(x + s, y - 16, 2, 8, YELLOW);
  out.rect(x - 5, y - 12, 10, 2, CREAM);
  out.rect(x - 5, y - 24, 10, 7, INK);
  out.rect(x - 4 + p.direction, y - 23, 8, 5, SKIN);
  out.rect(x + 2 * p.direction - 1, y - 23, 2, 3, INK);
  out.rect(x - 5, y - 27, 10, 4, YELLOW);
  out.rect(x - 3, y - 29, 6, 3, YELLOW);
  out.rect(x - 1, y - 28, 2, 3, SHINE);
  out.rect(x - 6 + p.direction, y - 25, 12, 2, ORANGE);
  for (int s : {-1, 1}) {
    int hand = p.carrying ? y - 17 : (y < p.ground ? y - 16 + s * p.step * 4 : y - 12 + s * p.step);
    int end = x + 7 * s;
    if (s * p.reach > 0) {
      end += p.reach;
      hand = y - 19;
    }
    for (int k = 0; k < 3; ++k) out.line(x + 4 * s, y - 16 + k, end, hand + k, BLUE);
    out.rect(end - 1, hand, 3, 3, CREAM);
  }
}

inline void cargo(Canvas &out, const crew::Pose &p) {
  if (!p.carrying) return;
  float c = cosf(p.angle), s = sinf(p.angle);
  const Point shape[] = {{-16, -5}, {16, -5}, {21, 0}, {16, 4}, {-16, 4}, {-21, 0}};
  Point v[6];
  for (int i = 0; i < 6; ++i) {
    int x = shape[i].x, y = shape[i].y;
    v[i] = {p.load.x + int(roundf(c * x - s * y)), p.load.y + int(roundf(s * x + c * y))};
  }
  bar(out, v, 0, 0);
}

// Eine fuehrende "1" leuchtet nur rechts: dann 20 px nach links, damit die Zeit mittig wirkt
inline int center_shift(Face f) { return f.digits[0] == scene::masks[1] ? -20 : 0; }

// plan == nullptr: ruhende Uhr ohne Arbeiter
inline void draw(uint16_t *pixels, Face face, bool dots, const crew::Plan *plan, int t, const char *clock,
                 const char *date, bool heroes = false) {
  Canvas out{pixels};
  memset(pixels, 0, W * H * sizeof(uint16_t));
  text(out, 22, clock);
  text(out, 162, date);
  // beim Wechsel (z. B. 09:59 -> 10:00) weich mitschieben
  const int shift = plan ? crew::mix(center_shift(plan->before), center_shift(plan->after), crew::ramp(t, 9000, 11000))
                         : center_shift(face);
  out.dx = shift;
  for (int d = 0; d < 4; ++d)
    for (int i = 0; i < 7; ++i)
      if (face.digits[d] & (1 << i)) bar(out, scene::crewBars[i], scene::origins[d], 65);
  for (int y : {100, 130}) {
    out.circle(160, y, 4, dots ? GREEN : DARK);
    if (dots) out.circle(160, y, 3, WHITE);
  }
  out.dx = 0;
  out.rect(0, 225, W, 2, STEEL);
  for (int x = 0; x < W; x += 16)
    for (int k = 0; k < 4; ++k) out.rect(x + 3 - k, 228 + k, 8, 1, 0x62e5);
  if (!plan) return;
  out.dx = shift;
  crew::Pose actors[28];
  for (int i = 0; i < plan->count; ++i) actors[i] = crew::pose(*plan, i, t);
  for (int i = 0; i < plan->count; ++i) ladder(out, plan->jobs[i], actors[i]);
  for (int lane = 2; lane >= 0; --lane)
    for (int i = 0; i < plan->count; ++i)
      if (plan->jobs[i].lane == lane) {
        cargo(out, actors[i]);
        if (heroes) worker(out, actors[i], i % 4);
        else builder(out, actors[i]);
      }
}

}  // namespace esphome::segment_crew
