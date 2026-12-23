#include "raster.hpp"
Col champagne{233, 104, 138}, night{30, 151, 119}, aqua{180, 161, 86},
    sky{213, 144, 103}, dark{16, 128, 128};
void birds(Frame &fr, float t, float u, bool light, bool large) {
  int n = large ? 10 : 13;
  for (int k = n - 1; k >= 0; k--) {
    float q = (k + 1) / 2 * 1.f;
    float size = (large ? 58 : 16) * (.93 + .24 * rnd(k, 5)) / (1 + q * .23);
    float x = (large ? -185 : 150) + u * (large ? 2740 : 1830) -
              q * (large ? 177 : 73) + (rnd(k, 7) - .5) * 65;
    float y = (large ? 840 : 649) - u * (large ? 693 : 395) +
              q * (k % 2 ? 1 : -1) * (large ? 71 : 29) + sinf(2 * t + k) * 9 +
              32 * rnd(k, 12);
    V p{x, y};
    Col c = light ? pearl : black;
    auto at = [&](float a, float b) { return p + V{a, b}.rot(-.18) * size; };
    float alpha = .84f - .046 * q,
          phase = t * (10.75 + .2 * rnd(k, 123)) + k * 1.79f;
    float angle = .98f * sinf(phase);
    float s = sinf(angle), h = cosf(angle);
    for (int side : {-1, 1}) {
      float up = s - h * .31f * side;
      V root = at(-.08, 0), j = at(.16 + side * h * .19, -.52 * up),
        tip = at(-.41 + side * .46 * h, -up + .17f * cosf(phase));
      stroke(fr, root, j, size * .116, c, alpha);
      stroke(fr, j, tip, size * .082, c, alpha);
      for (int g = 0; g < 6; g++) {
        float a = g / 5.f;
        V start = tip + (j - tip) * (a * .76f);
        V end =
            start + V{-.30f + .12f * a, .13f * a + .07f * cosf(phase)} * size;
        stroke(fr, start, end, size * .038, black, alpha);
      }
    }
    stroke(fr, at(-.85, 0), at(-.26, .04), size * .023, black, alpha);
    stroke(fr, at(-.43, .01), at(.34, -.02), size * .107, c, alpha);
    stroke(fr, at(.26, -.01), at(.89, -.05), size * .043, c, alpha);
    stroke(fr, at(.79, -.046), at(1.17, -.03), size * .034, black, alpha);
    spot(fr, at(.84, -.095), size * .084, size * .044, scarlet, alpha, 6);
  }
}
void moth(Frame &fr, float t, V o, float sz, float roll, float yaw, float a,
          int seed = 0) {
  float phase =
      t * (19.0 + 1.2f * sinf(seed)) + seed * 2.1f + .65f * sinf(5 * t);
  float flap = .64f + .76f * sinf(phase);
  o.y += sz * .041f * cosf(phase);
  float bank = sin(t * 4.8 + seed) * .1 + roll;
  V h = V{1, 0}.rot(bank), v = V{0, 1}.rot(bank);
  glow(fr, o, sz * 1.68f, aqua, .38f * a);
  for (int side : {-1, 1}) {
    float proj = cosf(flap + side * yaw);
    V x = h * (sz * side * proj) + v * (-sz * .26f * sinf(flap));
    V y = v * (sz * 1.21f) + h * (.12f * side * sz * sinf(flap));
    sprite(fr, "wing", o, x, y, a, .026, .476);
  }
  sprite(fr, "body", o, h * (sz * .18f), v * (sz * .59f), a, .5, .47);
}
void dust(Frame &fr, float t, int count, bool cool = false) {
  for (int i = 0; i < count; i++) {
    float z = rnd(i, 10), phase = rnd(i, 19) * 6.28f;
    float s = .8 + z * z * 2.7;
    float x =
        cycle(1920 * rnd(i, 20) + sin(t * .61f + phase) * 29 + t * (z * 18 + 8),
              1980) -
        30;
    float y =
        cycle(1130 * rnd(i, 21) - t * (12 + 23 * z) + 17 * sin(.89f * t + i),
              1140) -
        30;
    spot(fr, {x, y}, s, s, cool ? frost : champagne,
         (.14 + .38 * rnd(i, 5)) * (.56 + .44 * sin(i + t * .9)), 3);
  }
}
void rain(Frame &fr, float t, bool window) {
  if (window) {
    for (int i = 1; i < 137; i++) {
      float x = 1920 * rnd(i, 21), sp = 90 + 360 * rnd(i, 2);
      float y =
          cycle(1400 * rnd(i, 18) + sp * t + 45 * sin(t * 2 + i), 1400) - 190;
      x += 3 * sin(y / 80 + i);
      float k = rnd(i, 12);
      stroke(fr, {x, y}, {x + 1.1f, y - k * 57}, .4 + .96 * k, frost, .10 * k);
      spot(fr, {x, y}, k * 4 + 1, k * 7 + 1, night, .47);
      spot(fr, {x - .5f, y + 1.7f}, k * 2.7 + .4, k * 3 + .6, pearl, .55);
    }
    return;
  }
  for (int i = 1; i < 1100; i++) {
    float k = powf(rnd(i, 114), 3);
    float speed = 620 + 1460 * k;
    float y = cycle(1400 * rnd(i, 18) + t * speed, 1400) - 140;
    float x = cycle(2450 * rnd(i, 29) - .093 * y - 20 * t, 2050) - 30;
    stroke(fr, {x, y}, {x + 2 + 5 * k, y - 15 - 53 * k}, .25 + .6 * k, frost,
           .048 + .21 * rnd(i, 54));
  }
}
void florets(Frame &fr, float t, int n, int col = 0, float sp = 1,
             float a = 1) {
  t *= sp;
  for (int i = 0; i < n; i++) {
    float z = rnd(i, 61);
    z = z * z * z;
    float s = 8 + z * (col == 0 ? 80 : 110), w = sin(.86 * t + i * 2.1);
    float x = cycle(2380 * rnd(i, 5) + (89 + 327 * z) * t + w * (80 + 110 * z),
                    2400) -
              240;
    float y = cycle(1530 * rnd(i, 7) + (51 + 143 * z) * t +
                        87 * sin(.87 * t + i) + 19 * cos(2.84 * t + 4 * i),
                    1500) -
              224;
    float l = cosf(3.8 * t + i * .4),
          theta = t * (.82 + 2 * rnd(i, 36)) + sin(1.6 * t + i) * .67;
    V h = V{1, 0}.rot(theta), v{-h.y, h.x};
    int c = col == 2 ? 2 + int(i % 5 == 0) : col == 3 ? 3 : i % 2;
    sprite(fr, (z > .72 ? "near" : "petal") + to_string(c), {x, y}, h * s,
           v * (s * (.06 + .58 * abs(l))) + h * (s * .19 * w),
           a * (.98 - .31 * z));
  }
}
void flight(Frame &fr, float t, float u, int n, bool reverse = false,
            float scale = 1) {
  for (int i = 0; i < n; i++) {
    float v = (u - .4f * rnd(i, 19)) * 1.67f;
    if (v < 0 || v > 1)
      continue;
    float z = pow(rnd(i, 35), 3), s = (16 + z * 94) * scale;
    float x = -145 + v * 2340 + 118 * sin(t * 1.86 + i * .66),
          y = 220 + 770 * rnd(i, 40) - v * 460 + 143 * sinf(2.1 * t + i);
    moth(fr, t, {reverse ? 1920 - x : x, y}, s,
         reverse ? -.92f + .6f * cos(2.1 * t + i)
                 : .81f + .66f * cos(2.1 * t + i),
         .27 * sin(t * 3 + i), .91, i);
  }
}
void spark(Frame &fr, V p, float sz, Col c, float a) {
  if (a < .02)
    return;
  glow(fr, p, sz * 3, c, a);
  spot(fr, p, sz * .16, sz, white, a);
  spot(fr, p, sz * 1.55, sz * .08, white, a);
  spot(fr, p, sz * .18, sz * .18, white, a, 2);
}
void flies(Frame &fr, float t, int count, bool blue = false, float bottom = 0) {
  for (int j = 0; j < count; j++) {
    float d = rnd(j, 72), size = 1.5 + 7 * pow(d, 4);
    float x =
        cycle(rnd(j, 68) * 2040 + (12 + 37 * d) * t + 54 * sin(t * 1.6 + j),
              2040) -
        60;
    float y =
        cycle(rnd(j, 64) * 1190 - t * (12 + 81 * d) + 43 * sin(.97 * t + j),
              1190) -
        55;
    float a = .9 * powf(.5 + .5 * cos(t * 2.7 + j), 2) *
              sm(bottom - 90, bottom + 80, y);
    if (a < .02)
      continue;
    V p{x, y};
    glow(fr, p, size * 7, blue ? aqua : gold, a * 1.35);
    spot(fr, p, size, size, blue ? sky : champagne, a, 4);
    if (j % 9 == 0)
      spark(fr, p, size * 4, blue ? sky : champagne, a);
  }
}
void helios(Frame &fr, float t, bool left = false, float strength = 1) {
  V p{float(1630 + 350 * sin(.9 * t)), float(-60 + 85 * cos(1.3 * t))};
  if (left)
    p.x = 1920 - p.x;
  V center{960, 540};
  V d = p - center;
  float w = (.78 + .2 * sin(.78 * t)) * strength;
  spot(fr, p, 900, 730, champagne, w * .32);
  for (int i = 0; i < 7; i++) {
    float q = 1.68 - 2.81 * rnd(i, 12), s = 19 + 151 * powf(rnd(i, 1), 2);
    spot(fr, center + d * q, s, s, i % 2 ? sky : champagne, w * .084, 2);
  }
}
void ripple(Frame &fr, V p, float r, float h, float a) {
  for (int n = 0; n < 50; n++) {
    if (n == 9 || n == 24 || n == 32 || n == 33 || n == 46)
      continue;
    float q = n * (2 * PI / 50), v = (n + 1) * (2 * PI / 50);
    stroke(fr, p + V{r * cosf(q), h * sinf(q)}, p + V{r * cosf(v), h * sinf(v)},
           1.04, white, a * (.76 + .24 * sin(11 * q)));
  }
}
void pool(Frame &fr, float t, float y0) {
  for (int i = 2; i < 27; i++) {
    float d = rnd(i, 31), ph = fract(t * (.77 + .86 * d) + rnd(i, 29));
    int id = floor(t * (.77 + .86 * d) + rnd(i, 29)) + i * 357;
    V p{1920 * rnd(id, 2), y0 + (1080 - y0) * rnd(id, 82)};
    float r = (11 + d * 51) * sqrt(ph);
    ripple(fr, p, r, r * .21, .62 * (1 - ph));
    if (ph < .35)
      for (int j = 0; j < 4; j++) {
        float v = ph / .35, dx = 21 * (j - 1.5) * v;
        spot(fr, p + V{dx, -v * (1 - v) * (66 + rnd(j, 42) * 68)}, 1.6, 3,
             white, 1 - v);
      }
  }
}
#include "brush.h"
// Turning paper, projection of a rolling cylindrical surface and its cast
// shadow.
void turn(Frame &f, Frame &old, float t) {
  float m = ease(t), s = sinf(PI * m);
  for (int k = 0; k < 3; k++) {
    int w = k ? W / 2 : W, h = k ? H / 2 : H;
    for (int j = 0; j < h; j++) {
      int off = j * w;
      B *a = f.plane(k) + off, *b = old.plane(k) + off;
      float y = (j + .5f) / h;
      float edge = w * (1.02f - 1.05f * m + (.5 - y) * .228 * s +
                        .071f * y * y * s),
            len = .12f * w * s + 1;
      int start = clamp(int(edge - len), 0, w),
          end = clamp(int(edge + len * .72), 0, w);
      memcpy(a, b, start);
      for (int x = start; x < end; x++) {
        float q = (x - edge) / len;
        if (q < 0) {
          float l = -q;
          float shading =
              .78 + .20 * sin(3.4 * l) + .06 * l - .24 * expf(-l * 25);
          int paper = k == 0 ? int(232 * shading) : k == 1 ? 117 : 135;
          a[x] = blend(paper, b[clamp(int(edge + l * len * 1.18), 0, w - 1)],
                       int(21 + l * 8));
        } else
          a[x] = blend(a[x], k == 0 ? 16 : 128, 124 * powf(1 - q / .72, 2));
      }
    }
  }
}
void lanterns(Frame &fr, float t, float u, int n, float base) {
  for (int j = 0; j < n; j++) {
    float z = powf(float(j + 1) / n, 4), sp = 18 + z * 86;
    float x =
        cycle(2320 * rnd(j, 78) + (18 + 52 * z) * t + 40 * sin(.79 * t + j),
              2320) -
        200;
    float y =
        cycle(1510 * rnd(j, 49) - sp * t + 27 * sin(j + .58 * t), 1510) - 216;
    float a = sm(base + 140, base - 80, y) * sm(-30, .18, u * 140);
    // Keep the front lantern layer outside the two silhouettes.
    float constraint = base > 600 ? sm(487, 650, y) : sm(148, 356, y);
    a *= 1 - (1 - sm(435, 621, fabs(x - 947))) * constraint;
    if (a < .005)
      continue;
    float r = 5 + z * 117;
    V p{x, y}, h = V{r, 0}.rot(.13 * sin(t + j)), v{-h.y, h.x};
    glow(fr, p, r * 1.56, fire, a * (.71 + .24 * sin(7 * t + j)));
    sprite(fr, "sky", p, h, v * 1.16, a);
  }
}
void flotilla(Frame &fr, float t, float u) {
  for (int k = 0; k < 13; k++) {
    float z = fract(rnd(k, 17) + u * .37), s = z * z * 287 + 15;
    V p{float(963 + (rnd(k, 41) - .5) * 3700 * (.4 + z) + u * 188),
        float(598 + z * z * 590 + sin(k + t * 2.6) * 7)};
    V h = V{s, 0}.rot(.047 * sin(t * 2.8 + k));
    V v{-h.y * .35f, h.x * .35f};
    float a = sm(0, .15, z);
    glow(fr, p, s * 1.09, champagne, a * .55);
    sprite(fr, "boat", p + V{0, s * .27f}, h, v * (-.88f), a * .24);
    sprite(fr, "boat", p, h, v, a);
    ripple(fr, p + V{0, s * .137f}, s * .75, s * .056, a * .42);
  }
}
void title(Frame &fr, float t) {
  float u = sat((t - 4) / 8);
  float a = sm(11.37, 10.25, t);
  if (a < .001)
    return;
  for (int j = 0; j < 3; j++) {
    float p = sm(4.34 + j * .43, 5.28 + j * .43, t);
    V pos{float(960 + (j - 1) * (285 + 19 * u)),
          float(358 + 21 * (1 - p) - u * 29 + (j == 1 ? 13 : 0))};
    float r = (354 + 18 * u) * (j == 0 ? 1.09 : 1);
    sprite(fr, "title" + to_string(j), pos, {r, 0}, {0, r}, a, .5, .5, p);
  }
  float b = sm(5.95, 6.82, t) * a;
  sprite(fr, "credit", {960, 610 - 23 * u}, {275, 0}, {0, 108}, b);
  for (int dir : {-1, 1}) {
    stroke(fr, {960 + dir * 128.f, 610 - 23 * u},
           {960 + dir * (130 + 85 * b), 610 - 23 * u}, 1, white, .87 * b);
  }
}

void perseid(Frame &fr, float t) {
  for (int i = 0; i < 4; i++) {
    float v = (t - 277.42 - i * 1.33) / 1.58;
    if (v < 0 || v > 1)
      continue;
    float a = sm(.0, .18, v) * sm(1, .52, v);
    V pos = V{float(759 + 292 * i), float(-55 + 114 * rnd(i, 46))} +
            V{-627, 372} * v;
    for (int j = 0; j < 26; j++) {
      V d = V{12, -7.12};
      stroke(fr, pos + d * j, pos + d * (j + 1), 1.28 - .88f * j / 26, sky,
             a * powf(1 - j / 26.f, 2));
    }
    spark(fr, pos, 14, aqua, a);
  }
}
