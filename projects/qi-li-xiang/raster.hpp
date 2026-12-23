#pragma once
#include <bits/stdc++.h>
#include <immintrin.h>
using namespace std;
using B = unsigned char;
#ifndef WIDTH
#define WIDTH 2560
#endif
constexpr int W = WIDTH, H = W * 9 / 16, N = W * H;
const float PI = 3.14159265;
inline float sat(float v) { return max(0.f, min(1.f, v)); }
inline float ease(float t) {
  t = sat(t);
  return t * t * (3 - 2 * t);
}
inline float sm(float a, float b, float x) { return ease((x - a) / (b - a)); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float fract(float v) { return v - floorf(v); }
inline float cycle(float v, float m) { return v - m * floorf(v / m); }
inline int blend(int a, int b, int t) { return a + (((b - a) * t + 128) >> 8); }
unsigned hash1(unsigned x) {
  x ^= x >> 16;
  x *= 0x7feb352d;
  x ^= x >> 15;
  x *= 0x846ca68b;
  x ^= x >> 16;
  return x;
}
float rnd(int x, int n) {
  return ((hash1((unsigned)x * 3331u + 823u * n) >> 8) + .5f) *
         (1.f / 16777216);
}
struct V {
  float x, y;
  V operator+(V a) const { return {x + a.x, y + a.y}; }
  V operator-(V a) const { return {x - a.x, y - a.y}; }
  V operator*(float k) const { return {x * k, y * k}; }
  V norm() const {
    float l = sqrtf(x * x + y * y);
    return {x / l, y / l};
  }
  V rot(float a) const {
    float s = sinf(a), c = cosf(a);
    return {x * c - y * s, x * s + y * c};
  }
};
struct Col {
  int p[3];
};
Col frost{233, 134, 124}, white{235, 128, 128}, gold{211, 78, 151},
    fire{163, 54, 178}, scarlet{80, 98, 208}, black{26, 130, 128},
    pearl{218, 123, 136};
vector<B> load(string file, int n = 0, int skip = 0) {
  ifstream f(file, ios::binary | ios::ate);
  if (!f) {
    cerr << "Missing " << file << endl;
    exit(2);
  }
  if (!n)
    n = (int)f.tellg() - skip;
  f.seekg(skip);
  vector<B> v(n + 64);
  f.read((char *)v.data(), n);
  if (!f) {
    cerr << "corrupt " << file << endl;
    exit(3);
  }
  return v;
}
struct Pic {
  int w, h;
  vector<B> b;
  void init(string s) {
    ifstream f(s, ios::binary);
    f.read((char *)&w, 4);
    f.read((char *)&h, 4);
    b = load(s, 0, 8);
  }
  B *plane(int k) {
    return b.data() + (k == 0 ? 0 : (k == 1 ? w * h : w * h * 5 / 4));
  }
};
map<string, Pic> plates, sprites;
struct Frame {
  vector<B> b = vector<B>(N * 3 / 2 + 128);
  B *plane(int k) { return b.data() + (k == 0 ? 0 : (k == 1 ? N : N * 5 / 4)); }
};
Frame f, other, defocus;
vector<B> wipe, rad;
struct alignas(32) Pair {
  __m256i mask, weights;
  int x, y;
};
using M = __m256i;
inline M mload(const B *p) { return _mm256_loadu_si256((M *)p); }
inline void mstore(B *p, M x) { _mm256_storeu_si256((M *)p, x); }
inline M pixel(const B *p, const Pair &q) {
  M v = _mm256_inserti128_si256(
      _mm256_castsi128_si256(_mm_loadu_si128((__m128i *)(p + q.x))),
      _mm_loadu_si128((__m128i *)(p + q.y)), 1);
  return _mm256_maddubs_epi16(_mm256_shuffle_epi8(v, q.mask), q.weights);
}
struct Shot {
  int start, end, duration;
  string name, trans, fx;
  float x0, y0, z0, x1, y1, z1;
  bool has(const string &s) const { return fx.find(s) != string::npos; }
};
struct Cam {
  float dx, dy, ww, hh, zoom;
  V pos(float u, float v) const {
    return {(u - dx) * 1920 / ww, (v - dy) * 1080 / hh};
  }
};
Cam camera(Pic &img, Shot &s, float u) {
  float z = mix(s.z0, s.z1, u);
  float hh = .992 / z, ww = hh * img.h / img.w * 16 / 9;
  float x = mix(s.x0, s.x1, u), y = mix(s.y0, s.y1, u);
  return {clamp(x - ww * .5f, .002f, 1 - ww - .002f),
          clamp(y - hh * .5f, .002f, 1 - hh - .002f), ww, hh, z};
}
void sample(Frame &fr, Pic &img, Cam cam, float exposure) {
  alignas(32) Pair Q[W / 16];
  for (int k = 0; k < 3; k++) {
    const int r = k ? 2 : 1, w = W / r, h = H / r, iw = img.w / r,
              ih = img.h / r;
    float x0 = cam.dx * iw, y0 = cam.dy * ih, step = cam.ww * iw / w;
    B *p = img.plane(k), *out = fr.plane(k);
    for (int i = 0; i < w / 16; i++) {
      Pair &q = Q[i];
      q.x = int(x0 + 16 * i * step);
      q.y = int(x0 + (16 * i + 8) * step);
      alignas(32) B a[32], b[32];
      for (int j = 0; j < 16; j++) {
        float v = x0 + (16 * i + j) * step;
        int u = int(v);
        a[j * 2] = u - (j < 8 ? q.x : q.y);
        a[j * 2 + 1] = a[j * 2] + 1;
        int e = roundf((v - u) * 64);
        b[j * 2] = 64 - e;
        b[j * 2 + 1] = e;
      }
      q.mask = mload(a);
      q.weights = mload(b);
    }
    int light = k ? 0 : lround(exposure);
    for (int y = 0; y < h; y++) {
      float src = y0 + step * y;
      int shift = 0, lit = light;
      src = clamp(src, 0.f, ih - 1.03f);
      int row = src;
      B *s = p + row * iw + shift;
      M vy = _mm256_set1_epi16((int)((src - row) * 16384)),
        lv = _mm256_set1_epi8(abs(lit));
      auto calc = [&](const Pair &q) {
        M a = pixel(s, q), b = pixel(s + iw, q);
        M c = _mm256_mulhrs_epi16(_mm256_sub_epi16(b, a),
                                  _mm256_slli_epi16(vy, 1));
        return _mm256_srli_epi16(
            _mm256_add_epi16(_mm256_add_epi16(a, c), _mm256_set1_epi16(32)), 6);
      };
      for (int i = 0; i < w / 16; i += 2) {
        M q = _mm256_permute4x64_epi64(
            _mm256_packus_epi16(calc(Q[i]), calc(Q[i + 1])), 216);
        if (lit > 0)
          q = _mm256_adds_epu8(q, lv);
        else if (lit < 0)
          q = _mm256_subs_epu8(q, lv);
        mstore(out + y * w + i * 16, q);
      }
    }
  }
}
inline M weighted(M lo, M hi, M wt0, M wt1) {
  auto c = [](M a, M b, M u) {
    return _mm256_add_epi16(
        a, _mm256_srai_epi16(_mm256_mullo_epi16(_mm256_sub_epi16(b, a), u), 7));
  };
  M zero = _mm256_setzero_si256();
  return _mm256_packus_epi16(
      c(_mm256_unpacklo_epi8(lo, zero), _mm256_unpacklo_epi8(hi, zero), wt0),
      c(_mm256_unpackhi_epi8(lo, zero), _mm256_unpackhi_epi8(hi, zero), wt1));
}
void cross(Frame &fr, Frame &to, float t, vector<B> *mask = nullptr,
           bool inverse = false) {
  if (!mask) {
    M v = _mm256_set1_epi16(roundf(128 * t));
    for (int j = 0; j < N * 3 / 2; j += 32)
      mstore(fr.b.data() + j,
             weighted(mload(fr.b.data() + j), mload(to.b.data() + j), v, v));
  } else {
    int lv = roundf(-15 + t * 286);
    M z = _mm256_setzero_si256();
    auto amount = [&](M d) {
      M delta = _mm256_sub_epi16(_mm256_set1_epi16(lv + 15), d);
      return _mm256_min_epi16(_mm256_set1_epi16(128),
                              _mm256_max_epi16(z, _mm256_slli_epi16(delta, 2)));
    };
    for (int k = 0; k < 3; k++) {
      int w = k ? W / 2 : W, h = k ? H / 2 : H;
      B *a = fr.plane(k), *b = to.plane(k);
      for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x += 32) {
          int j = y * w + x;
          B *mp = mask->data() + (k ? 4 * y * w + 2 * x : j);
          M m;
          if (k)
            m = _mm256_permute4x64_epi64(
                _mm256_packus_epi16(
                    _mm256_and_si256(mload(mp), _mm256_set1_epi16(255)),
                    _mm256_and_si256(mload(mp + 32), _mm256_set1_epi16(255))),
                216);
          else
            m = mload(mp);
          if (inverse)
            m = _mm256_xor_si256(m, _mm256_set1_epi8(-1));
          mstore(a + j, weighted(mload(a + j), mload(b + j),
                                 amount(_mm256_unpacklo_epi8(m, z)),
                                 amount(_mm256_unpackhi_epi8(m, z))));
        }
    }
  }
}
void wash(Frame &fr, Col c, float t) {
  if (t < .004)
    return;
  M v = _mm256_set1_epi16(roundf(128 * sat(t)));
  for (int k = 0; k < 3; k++) {
    B *p = fr.plane(k);
    M a = _mm256_set1_epi8(c.p[k]);
    for (int j = 0; j < (k ? N / 4 : N); j += 32)
      mstore(p + j, weighted(mload(p + j), a, v, v));
  }
}
void spot(Frame &fr, V o, float rx, float ry, Col col, float alpha,
          int hard = 0) {
  if (alpha < .002 || o.x + rx < 0 || o.x - rx > 1920 || o.y + ry < 0 ||
      o.y - ry > 1080)
    return;
  for (int k = 0; k < 3; k++) {
    if (k && (alpha < .04 || rx < 1.4f))
      continue;
    float scale = W / (k ? 3840.f : 1920.f);
    int w = k ? W / 2 : W, h = k ? H / 2 : H;
    float x = o.x * scale - .5f, y = o.y * scale - .5f, xx = rx * scale,
          yy = ry * scale;
    float kx = 1.f / (xx * xx), ky = 1.f / (yy * yy);
    int x0 = max(0, int(x - xx)), x1 = min(w, int(x + xx + 1)),
        y0 = max(0, int(y - yy)), y1 = min(h, int(y + yy + 1)), co = col.p[k];
    float op = sat(alpha) * 256;
    for (int j = y0; j < y1; j++) {
      B *p = fr.plane(k) + j * w;
      float a = 1 - (j - y) * (j - y) * ky;
      if (!hard) {
#pragma omp simd
        for (int i = x0; i < x1; i++) {
          float d = max(0.f, a - (x - i) * (x - i) * kx);
          int r = int(op * d * d * d + .5f);
          p[i] = blend(p[i], co, r);
        }
      } else {
        for (int i = x0; i < x1; i++) {
          float d = a - (x - i) * (x - i) * kx;
          if (d > 0)
            p[i] = blend(p[i], co, int(op * min(1.f, hard * d)));
        }
      }
    }
  }
}
void glow(Frame &fr, V o, float r, Col c, float a) {
  spot(fr, o, r, r, c, a * .23);
  spot(fr, o, r * .42, r * .42, c, a * .34);
  spot(fr, o, r * .15, r * .15, white, a * .43);
}
void sprite(Frame &fr, const string &name, V origin, V U, V Vv,
            float opacity = 1, float ax = .5, float ay = .5,
            float progress = 1) {
  if (opacity < .004f)
    return;
  Pic &img = sprites[name];
  if (!img.w)
    img.init("fx/" + name);
  float det = U.x * Vv.y - U.y * Vv.x;
  if (fabs(det) < .1f)
    return;
  V o = origin - U * ax - Vv * ay;
  V mid = o + (U + Vv) * .5;
  float rx = (fabs(U.x) + fabs(Vv.x)) * .5f,
        ry = (fabs(U.y) + fabs(Vv.y)) * .5f;
  if (mid.x + rx < 0 || mid.x - rx > 1920 || mid.y + ry < 0 ||
      mid.y - ry > 1080)
    return;
  for (int k = 0; k < 3; k++) {
    float sc = W / (k ? 3840.f : 1920.f);
    int w = k ? W / 2 : W, h = k ? H / 2 : H;
    int l = max(0, int((mid.x - rx) * sc)),
        r = min(w, int((mid.x + rx) * sc + 1)),
        u = max(0, int((mid.y - ry) * sc)),
        b = min(h, int((mid.y + ry) * sc + 1));
    float dux = Vv.y * img.w / det / sc, duy = -Vv.x * img.w / det / sc,
          dvx = -U.y * img.h / det / sc, dvy = U.x * img.h / det / sc;
    for (int j = u; j < b; j++) {
      B *p = fr.plane(k) + j * w;
      float a = (l + .5f - o.x * sc) * dux + (j + .5f - o.y * sc) * duy - .5f,
            bb = (l + .5f - o.x * sc) * dvx + (j + .5f - o.y * sc) * dvy - .5f;
      for (int i = l; i < r; i++) {
        float x = a + dux * (i - l), y = bb + dvx * (i - l);
        if (x < 0 || y < 0 || x >= img.w - 1 || y >= img.h - 1)
          continue;
        int ix = x, iy = y, dx = (x - ix) * 256, dy = (y - iy) * 256;
        B *q = img.b.data() + (iy * img.w + ix) * 4;
        B *e = q + img.w * 4;
        auto channel = [&](int h) {
          return blend(blend(q[h], q[4 + h], dx), blend(e[h], e[4 + h], dx),
                       dy);
        };
        int al = channel(3);
        if (!al)
          continue;
        if (progress < 1) {
          float edge = y / img.h + .056f * sinf(x * .015 + y * .0023f) +
                       .015f * sinf(x * .08 + y * .035);
          al *= sat((progress * 1.13f - .053f - edge) * 23);
        }
        p[i] = blend(p[i], channel(k), int(al * opacity));
      }
    }
  }
}
void stroke(Frame &fr, V a, V b, float radius, Col co, float alpha) {
  if (alpha < .003f || (fabs(a.x - b.x) + fabs(a.y - b.y) < .0001))
    return;
  V v = b - a;
  float len = sqrtf(v.x * v.x + v.y * v.y) + .0001f;
  v = v * (1 / len);
  bool sw = abs(v.x) > abs(v.y);
  if (sw) {
    swap(v.x, v.y);
    swap(a.x, a.y);
    swap(b.x, b.y);
  }
  for (int k = 0; k < 3; k++) {
    float sc = W / (k ? 3840.f : 1920.f);
    int w = k ? W / 2 : W, h = k ? H / 2 : H;
    B *p = fr.plane(k);
    float rad = radius * sc + .55f, dx = v.x / v.y;
    V A = a * sc, Bb = b * sc;
    int b0 = max(0, int(min(A.y, Bb.y) - rad)),
        b1 = min(sw ? w : h, int(max(A.y, Bb.y) + rad) + 1);
    for (int y = b0; y < b1; y++) {
      float q = y + .5f - A.y, cx = A.x + dx * q;
      int l = max(0, int(cx - rad * 1.45f)),
          r = min(sw ? h : w, int(cx + rad * 1.45f) + 1);
      for (int x = l; x < r; x++) {
        float t = x + .5f - A.x, proj = t * v.x + q * v.y,
              ds = fabsf(v.y * t - v.x * q);
        if (proj < 0)
          ds = sqrtf(proj * proj + ds * ds);
        else if (proj > len * sc)
          ds = hypotf(proj - len * sc, ds);
        float f = sat(rad - ds);
        int off = sw ? x * w + y : y * w + x;
        p[off] = blend(p[off], co.p[k], int(alpha * 256 * f));
      }
    }
  }
}
