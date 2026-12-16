#include <bits/stdc++.h>
#include <immintrin.h>
using namespace std;
using B = unsigned char;
// 4K YUV420p output. Screen-space effects use 1920 × 1080 logical coordinates.
constexpr int W = 3840, H = 2160, N = W * H;
const float PI = 3.14159265;
inline float sat(float v) {
    return max(0.f, min(1.f, v));
}
inline float ease(float t) {
    t = sat(t);
    return t * t * (3 - 2 * t);
}
inline float sm(float a, float b, float x) {
    return ease((x - a) / (b - a));
}
inline float mix(float a, float b, float t) {
    return a + (b - a) * t;
}
inline float fract(float v) {
    return v - floorf(v);
}
inline float cycle(float v, float m) {
    return v - m * floorf(v / m);
}
inline int blend(int a, int b, int t) {
    return a + (((b - a) * t + 128) >> 8);
}
unsigned hash1(unsigned x) {
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x;
}
float rnd(int x, int n) {
    return ((hash1((unsigned)x * 3331u + 823u * n) >> 8) + .5f) * (1.f / 16777216);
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
Col frost{233, 134, 124}, white{235, 128, 128}, gold{211, 78, 151}, fire{163, 54, 178},
    scarlet{80, 98, 208}, black{26, 130, 128}, pearl{218, 123, 136};
vector<B> load(string file, int n = 0, int skip = 0) {
    ifstream f(file, ios::binary | ios::ate);
    if (!f) {
        cerr << "Missing " << file << endl;
        exit(2);
    }
    if (f.tellg() < skip || f.tellg() > 128 * 1024 * 1024) {
        cerr << "Invalid asset size: " << file << endl;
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
    int w = 0, h = 0;
    vector<B> b;
    void init(string s) {
        ifstream f(s, ios::binary);
        f.read((char *)&w, 4);
        f.read((char *)&h, 4);
        b = load(s, 0, 8);
        bool plate = s.rfind("plates/", 0) == 0;
        if (!f || w <= 0 || h <= 0 || w > 8192 || h > 8192 ||
            (plate && (w != 4992 || h < 2260 || h > 2596 || h % 2)) ||
            b.size() != size_t(plate ? w * h * 3 / 2 : w * h * 4) + 64) {
            cerr << "Invalid picture: " << s << endl;
            exit(2);
        }
    }
    B *plane(int k) { return b.data() + (k == 0 ? 0 : (k == 1 ? w * h : w * h * 5 / 4)); }
};
map<string, Pic> plates, sprites;
struct Frame {
    vector<B> b = vector<B>(N * 3 / 2 + 128);
    B *plane(int k) { return b.data() + (k == 0 ? 0 : (k == 1 ? N : N * 5 / 4)); }
};
Frame f, other;
vector<B> paper, rad, wipe;
struct alignas(32) Pair {
    __m256i mask, weights;
    int x, y;
};
using M = __m256i;
inline M mload(const B *p) {
    return _mm256_loadu_si256((M *)p);
}
inline void mstore(B *p, M x) {
    _mm256_storeu_si256((M *)p, x);
}
inline M pixel(const B *p, const Pair &q) {
    M v = _mm256_inserti128_si256(_mm256_castsi128_si256(_mm_loadu_si128((__m128i *)(p + q.x))),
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
    V pos(float u, float v) const { return {(u - dx) * 1920 / ww, (v - dy) * 1080 / hh}; }
};
Cam camera(Pic &img, Shot &s, float u) {
    float z = mix(s.z0, s.z1, u);
    float hh = .992 / z, ww = hh * img.h / img.w * 16 / 9;
    float x = mix(s.x0, s.x1, u), y = mix(s.y0, s.y1, u);
    return {clamp(x - ww * .5f, .002f, 1 - ww - .002f), clamp(y - hh * .5f, .002f, 1 - hh - .002f), ww,
            hh, z};
}
// One lookup table per plane and frame. Two 128-bit shuffle lanes
// interpolate 16 adjacent horizontal samples before vertical interpolation.
void sample(Frame &fr, Pic &img, Cam cam, float wl, float tm, float exposure) {
    alignas(32) Pair Q[W / 16];
    for (int k = 0; k < 3; k++) {
        const int r = k ? 2 : 1, w = W / r, h = H / r, iw = img.w / r, ih = img.h / r;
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
            float depth = src / ih - wl;
            int shift = 0;
            int lit = light;
            if (depth > 0) {
                float wave = depth * 180;
                float sp = tm * 2.2;
                float a = sinf(wave * 2.41 - sp) + .6f * sinf(wave * 4.3 + sp * 1.6f) +
                          .37f * sinf(wave * 9.6f - sp * 1.4f);
                float b = sinf(wave * 4.5 + sp * .92f) + .7f * sinf(wave * 8.8f - sp * 1.4f);
                shift = roundf(a * min(4.f, depth * 22) / r);
                shift = clamp(shift, -int(x0) + 1, max(0, iw - Q[w / 16 - 1].y - 16));
                src += b * min(1.25f, depth * 11) / r;
                if (!k)
                    lit += roundf(a * min(3.f, depth * 24.f));
            }
            src = clamp(src, 0.f, ih - 1.03f);
            int row = src;
            B *s = p + row * iw + shift;
            M vy = _mm256_set1_epi16((int)((src - row) * 16384)), lv = _mm256_set1_epi8(abs(lit));
            auto calc = [&](const Pair &q) {
                M a = pixel(s, q), b = pixel(s + iw, q);
                M c = _mm256_mulhrs_epi16(_mm256_sub_epi16(b, a), _mm256_slli_epi16(vy, 1));
                return _mm256_srli_epi16(
                    _mm256_add_epi16(_mm256_add_epi16(a, c), _mm256_set1_epi16(32)), 6);
            };
            for (int i = 0; i < w / 16; i += 2) {
                M q = _mm256_permute4x64_epi64(_mm256_packus_epi16(calc(Q[i]), calc(Q[i + 1])), 216);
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
        return _mm256_add_epi16(a, _mm256_srai_epi16(_mm256_mullo_epi16(_mm256_sub_epi16(b, a), u), 7));
    };
    M zero = _mm256_setzero_si256();
    return _mm256_packus_epi16(c(_mm256_unpacklo_epi8(lo, zero), _mm256_unpacklo_epi8(hi, zero), wt0),
                               c(_mm256_unpackhi_epi8(lo, zero), _mm256_unpackhi_epi8(hi, zero), wt1));
}
void cross(Frame &fr, Frame &to, float t, vector<B> *mask = nullptr, bool inverse = false) {
    if (!mask) {
        M v = _mm256_set1_epi16(roundf(128 * t));
        for (int j = 0; j < N * 3 / 2; j += 32)
            mstore(fr.b.data() + j, weighted(mload(fr.b.data() + j), mload(to.b.data() + j), v, v));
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
                    mstore(a + j,
                           weighted(mload(a + j), mload(b + j), amount(_mm256_unpacklo_epi8(m, z)),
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
void spot(Frame &fr, V o, float rx, float ry, Col col, float alpha, int hard = 0) {
    if (alpha < .002 || o.x + rx < 0 || o.x - rx > 1920 || o.y + ry < 0 || o.y - ry > 1080)
        return;
    for (int k = 0; k < 3; k++) {
        if (k && (alpha < .04 || rx < 1.4f))
            continue;
        int scale = k ? 1 : 2, w = 1920 * scale, h = 1080 * scale;
        float x = o.x * scale - .5f, y = o.y * scale - .5f, xx = rx * scale, yy = ry * scale;
        float kx = 1.f / (xx * xx), ky = 1.f / (yy * yy);
        int x0 = max(0, int(x - xx)), x1 = min(w, int(x + xx + 1)), y0 = max(0, int(y - yy)),
            y1 = min(h, int(y + yy + 1)), co = col.p[k];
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
void sprite(Frame &fr, const string &name, V origin, V U, V Vv, float opacity = 1, float ax = .5,
            float ay = .5, float progress = 1) {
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
    float rx = (fabs(U.x) + fabs(Vv.x)) * .5f, ry = (fabs(U.y) + fabs(Vv.y)) * .5f;
    if (mid.x + rx < 0 || mid.x - rx > 1920 || mid.y + ry < 0 || mid.y - ry > 1080)
        return;
    for (int k = 0; k < 3; k++) {
        int sc = k ? 1 : 2, w = 1920 * sc, h = 1080 * sc;
        int l = max(0, int((mid.x - rx) * sc)), r = min(w, int((mid.x + rx) * sc + 1)),
            u = max(0, int((mid.y - ry) * sc)), b = min(h, int((mid.y + ry) * sc + 1));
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
                    return blend(blend(q[h], q[4 + h], dx), blend(e[h], e[4 + h], dx), dy);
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
    if (alpha < .003f)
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
        int sc = k ? 1 : 2, w = 1920 * sc, h = 1080 * sc;
        B *p = fr.plane(k);
        float rad = radius * sc + .55f, dx = v.x / v.y;
        V A = a * sc, Bb = b * sc;
        int b0 = max(0, int(min(A.y, Bb.y) - rad)), b1 = min(sw ? w : h, int(max(A.y, Bb.y) + rad) + 1);
        for (int y = b0; y < b1; y++) {
            float q = y + .5f - A.y, cx = A.x + dx * q;
            int l = max(0, int(cx - rad * 1.45f)), r = min(sw ? h : w, int(cx + rad * 1.45f) + 1);
            for (int x = l; x < r; x++) {
                float t = x + .5f - A.x, proj = t * v.x + q * v.y, ds = fabsf(v.y * t - v.x * q);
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
void birds(Frame &fr, float t, float u, bool light, bool large) {
    int n = large ? 10 : 13;
    for (int k = n - 1; k >= 0; k--) {
        float q = (k + 1) / 2 * 1.f;
        float size = (large ? 58 : 16) * (.93 + .24 * rnd(k, 5)) / (1 + q * .23);
        float x = (large ? -185 : 150) + u * (large ? 2740 : 1830) - q * (large ? 177 : 73) +
                  (rnd(k, 7) - .5) * 65;
        float y = (large ? 840 : 649) - u * (large ? 693 : 395) +
                  q * (k % 2 ? 1 : -1) * (large ? 71 : 29) + sinf(2 * t + k) * 9 + 32 * rnd(k, 12);
        V p{x, y};
        Col c = light ? pearl : black;
        auto at = [&](float a, float b) { return p + V{a, b}.rot(-.18) * size; };
        float alpha = .84f - .046 * q, phase = t * (4.75 + .2 * rnd(k, 123)) + k * 1.79f;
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
                V end = start + V{-.30f + .12f * a, .13f * a + .07f * cosf(phase)} * size;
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
void moth(Frame &fr, float t, V o, float sz, float roll, float yaw, float a, int seed = 0) {
    float phase = t * (19.0 + 1.2f * sinf(seed)) + seed * 2.1f + .65f * sinf(5 * t);
    float flap = .64f + .76f * sinf(phase);
    o.y += sz * .041f * cosf(phase);
    float bank = sin(t * 4.8 + seed) * .1 + roll;
    V h = V{1, 0}.rot(bank), v = V{0, 1}.rot(bank);
    glow(fr, o, sz * 1.68f, fire, .38f * a);
    for (int side : {-1, 1}) {
        float proj = cosf(flap + side * yaw);
        V x = h * (sz * side * proj) + v * (-sz * .26f * sinf(flap));
        V y = v * (sz * 1.21f) + h * (.12f * side * sz * sinf(flap));
        sprite(fr, "wing", o, x, y, a, .026, .476);
    }
    sprite(fr, "body", o, h * (sz * .18f), v * (sz * .59f), a, .5, .47);
}
void wingpass(Frame &fr, float t, float u, int which) {
    float x, y, r, rot, a = 1;
    if (which == 1) {
        x = -170 + 2260 * u;
        y = 713 - 466 * u - 140 * sinf(3 * PI * u) + 29 * cosf(t * 3.2);
        r = 31 + 59 * powf(sinf(PI * sat(u)), 2);
        rot = .9f + .5 * cosf(3 * PI * u);
    } else if (which == 2) {
        x = 890 + 320 * sinf(2 * PI * u + .25) * (1 - u);
        y = 1210 - 1150 * u + 37 * sinf(20 * u);
        r = 175 * (1 - u) + 13;
        rot = .52f * cosf(2 * PI * u + .25) - .2f * sinf(9 * u);
        a = 1 - sm(.72, .86, u);
    } else if (which == 3) {
        x = 1960 - 2160 * u;
        y = 311 + 223 * u + 148 * sinf(3 * PI * u);
        r = 24 + 29 * sinf(PI * u);
        rot = -1.1f + .4f * sinf(9 * u);
    } else {
        x = 1050 + 210 * cosf(7 * u);
        y = 1140 - 635 * u + 83 * sinf(PI * 3 * u);
        r = mix(57, 241, ease(u));
        rot = -.6f * sinf(7 * u);
        a = sm(.0, .17, u);
    }
    for (int k = 1; k < 42; k++) {
        float q = k / 42.f, span = which == 2 ? 120 : 210;
        V pp{x - (which == 3 ? -1 : 1) * span * q * sinf(rot * (which == 3 ? -1 : 1)) +
                 q * (rnd(k, 8) - .5f) * 125,
             y + span * q * cosf(rot) + q * (rnd(k, 2) - .5f) * 141};
        spot(fr, pp, 4, 4, gold, a * (1 - q) * (.55 + .45 * sinf(t * 9 + k * 2.1f)));
    }
    moth(fr, t, {x, y}, r, rot, .25 * sinf(t * 3), a);
}
void snow(Frame &fr, float t, int count, float wind, float speed, int seed, bool lit = false) {
    for (int j = 0; j < count; j++) {
        int k = j + seed;
        float d = rnd(k, 1), z = .48 + 4.3f * d * d;
        float u = t * speed, q = t * 1.3f + rnd(k, 5) * 6.28f;
        float vy = (157 + 123 * rnd(k, 6)) / z;
        float x = cycle(rnd(k, 2) * 2210 + (wind * u + 51 * sinf(q * .74f) + 37 * cosf(q + u * .86f) +
                                            35 * cosf(t * .9f) + 29 * u * (rnd(k, 18) - .5f)) /
                                               z,
                        2190) -
                  130;
        float y = cycle(rnd(k, 3) * 1390 + vy * u + 29 * sinf(q) / z, 1390) - 150;
        float rad = (1.6f + 4.7f * rnd(k, 11)) / z + .77f,
              alpha = (.35 + .6 * rnd(k, 9)) * (.82 + .18 * sinf(q * 1.47));
        bool near = d < .108f;
        if (near) {
            rad *= 2.7f;
            alpha *= .64;
        }
        Col c = lit && j % 4 == 0 ? gold : (j % 2 ? white : frost);
        spot(fr, {x, y}, rad * (1 + abs(wind) * .0009), rad * 1.15, c, alpha, (j % 3 && !near) ? 2 : 0);
        if (!near && j % 19 == 0)
            spot(fr, {x, y}, rad * 3.8, rad * 3.8, c, alpha * .24f);
    }
}
void petals(Frame &fr, float t, int count, float wind, float speed, int mode, int seed) {
    for (int j = count - 1; j >= 0; j--) {
        int k = seed + j;
        float q = j / (float)count, z = .55f + 4.82f * powf(q, .89f);
        float a = rnd(k, 31), r = rnd(k, 32), p = rnd(k, 33), b = rnd(k, 34), g = rnd(k, 35);
        float tt = t * speed, phase = tt * (1.8f + .79f * r) + p * 6.28;
        float x = cycle(2800 * a +
                            ((wind * (.72f + .52f * b) + 60 * (p - .5)) * tt + 96 * sinf(phase * .62f) +
                             56 * cosf(.95f * tt) + 36 * sinf(phase * .91f)) /
                                z,
                        2790) -
                  395;
        float y = cycle(1720 * r + (tt * (138 + 135 * b) + 81 * cosf(phase * .95f) +
                                    41 * sinf(tt * 2 + p * 6.28f)) /
                                       z,
                        1700) -
                  310;
        float length = (23 + 39 * b) / z;
        bool near = q < .082f;
        if (near)
            length *= 2.45f;
        if (x + length < 0 || x - length > 1920 || y + length < 0 || y - length > 1080)
            continue;
        float ang = (g - .5) * 5.2f + 1.1f * cosf(phase * .83f) + .55f * phase;
        float pitch = phase * 1.64f + g * 6.28f;
        int color = mode == 0 ? (g < .61 ? 0 : 1) : mode == 1 ? (g < .56 ? 3 : 2) : 2;
        V X = V{length * (.62f + .36f * cosf(pitch * .82)), 0}.rot(ang);
        V Y = V{length * .19f * sinf(pitch), length * (.08f + .63f * fabsf(cosf(pitch)))}.rot(ang);
        sprite(fr, string(near ? "near" : "petal") + to_string(color), {x, y}, X, Y,
               (near ? .82f : .93f));
    }
}
void motes(Frame &fr, float t, int n, bool rise, bool firefly, int seed) {
    for (int i = 0; i < n; i++) {
        int k = i + seed;
        float a = rnd(k, 2), b = rnd(k, 5), c = rnd(k, 8), r = rnd(k, 9), p = 6.28f * r;
        float z = .49f + 2.5f * c * c, ph = t * (.6f + r) + p;
        float x =
            cycle(2220 * a + (t * (firefly ? 29 : 10) + 45 * cosf(ph) + 23 * sinf(p + t * .7)) / z,
                  2200) -
            140;
        float y =
            cycle(1321 * b + ((rise ? -58 : 22) * (r + .65f) * t + 31 * sinf(ph * .74)) / z, 1320) -
            119;
        float size = (1.8 + 4 * r) / z;
        float alpha = (.31f + .69f * rnd(k, 18)) * (.55f + .45f * sinf(p + ph * 2.6f));
        V pos{x, y};
        if (firefly) {
            spot(fr, pos, size * 5, size * 5, fire, alpha * .3);
            spot(fr, pos, size * 2, size * 2, gold, alpha * .75);
        } else if (c < .13f) {
            size *= 3.3f;
            alpha *= .31f;
        }
        spot(fr, pos, size, size, pearl, alpha);
    }
}
void rainfall(Frame &fr, float t, int n, float wind, int seed, bool window) {
    for (int i = 0; i < n; i++) {
        int k = i + seed;
        float z = .64f + rnd(k, 1) * 2.7f;
        float x = cycle(rnd(k, 2) * 2090 - wind * t / z, 2150) - 70;
        float y = cycle(rnd(k, 3) * 1420 + t * (1840 + 820 * rnd(k, 6)) / z, 1420) - 191;
        if (window && (x > 1130 || y > 370))
            continue;
        float intensity = (.17f + .34f * rnd(k, 11)) / sqrtf(z);
        float l = (42 + 82 * rnd(k, 9)) / z;
        stroke(fr, {x, y}, {x - l * (wind / 2300), y + l}, 1 / z, frost, intensity * .72f);
    }
}
void lanterns(Frame &fr, float t, int n, int seed) {
    for (int i = n - 1; i >= 0; i--) {
        int k = i + seed;
        float z = .67f + 6.5f * i / n, p = 6.28f * rnd(k, 1);
        float x = cycle(2330 * rnd(k, 2) + (34 * t + 47 * sinf(t * .77f + p)) / z, 2270) - 170;
        float y = cycle(1620 * rnd(k, 6) - (113 + 45 * rnd(k, 8)) * t / z, 1630) - 260;
        if (i > n * .3f && y > 645)
            continue;
        float a = i > n * .3f ? sm(645, 429, y) : 1;
        if (y > 200 && x > 680 && x < 1740)
            a *= .01f;
        float L = (61 + 90 * rnd(k, 3)) / z, tilt = .115f * sinf(.85 * t + p) + .07f;
        V o{x, y};
        sprite(fr, "sky", o, V{L, 0}.rot(tilt), V{0, L * 1.25f}.rot(tilt), a);
        glow(fr, {x, y + .15f * L}, L * 1.35f, fire, a * (.64f + .13f * cosf(p + 7 * t)));
    }
}
void ripples(Frame &fr, V o, float tm, float rate, float rmax, Col c, float a) {
    for (int j = 0; j < 6; j++) {
        float t = fract(tm * rate + j / 6.f), r = rmax * (.05f + .95f * t),
              opacity = a * sm(0, .12, t) * (1 - t);
        V prev;
        for (int k = 0; k <= 140; k++) {
            float q = 2 * PI * k / 140;
            V p = o + V{r * cosf(q), r * .229f * sinf(q)};
            if (k)
                stroke(fr, prev, p, 1.14f, c, opacity * (.6 + .4 * sinf(4 * q + tm * 1.6f)));
            prev = p;
        }
    }
}
void glint(Frame &fr, V o, float r, float a) {
    if (a < .01)
        return;
    glow(fr, o, r * 1.5f, gold, a);
    spot(fr, o, r * 1.7f, r * .042f, white, a);
    spot(fr, o, r * .045f, r, white, a);
    spot(fr, o, r * .19, r * .19, white, a);
}
void hairs(Frame &fr, V root, float side, float t, float length, Col col, int n) {
    for (int i = 0; i < n; i++) {
        float p = rnd(i, 1) * 6.28f, y = rnd(i, 2), r = rnd(i, 5);
        V last;
        float len = length * (.47f + .63f * r);
        for (int j = 0; j <= 64; j++) {
            float f = j / 64.f;
            float q = 5.6f * f - 1.6f * t + p;
            V v = root + V{side * f * len,
                           length * ((y - .48f) * .19f + f * (.32f * (y - .48f) + .072f * sinf(q) +
                                                              .022f * sinf(q * 1.72f)))};
            if (j)
                stroke(fr, last, v, .4f + .53f * r, col, (.26f + .38f * r) * sinf(PI * f));
            last = v;
        }
    }
}
void opening(Frame &fr, float t, Cam cam) {
    if (t < 6.1f) {
        // Two moving fronts separate the wet edge and the pigment left on the paper.
        int op[256], dark[256];
        float edge = 3 + max(0.f, t - 1.46f) * 58, back = edge - (9 + 13 * sm(1.4, 3.9, t));
        for (int j = 0; j < 256; j++) {
            float wet = sm(j - 1.8f - .06f * j, j + 2 + .06f * j, edge) * sm(1.46, 1.58, t);
            float dry = sm(j - 6 - .05f * j, j + 11 + .06f * j, back);
            op[j] = wet * 256;
            dark[j] = min(.98f, (1 - dry) * (.964f - .23f * sm(1, 100, j))) * 256 * (1 - sm(5, 6.1, t));
        }
        if (t < 1.46f) {
            memcpy(fr.b.data(), paper.data(), N);
            memset(fr.plane(1), 117, N / 4);
            memset(fr.plane(2), 135, N / 4);
        } else
            for (int k = 0; k < 3; k++) {
                B *p = fr.plane(k);
                int w = k ? W / 2 : W, h = k ? H / 2 : H;
                for (int j = 0; j < h; j++) {
                    const B *rw = rad.data() + j * (k ? 2 : 1) * W;
                    for (int i = 0; i < w; i++) {
                        int m = rw[k ? i * 2 : i], ix = j * w + i,
                            val = k ? (k == 1 ? 117 : 135) : paper[ix];
                        int ink = k ? (k == 1 ? 131 : 128) : (21 + (val - 207) / 3);
                        p[ix] = blend(val, blend(p[ix], ink, dark[m]), op[m]);
                    }
                }
            }
        if (t < 1.54f) {
            float u = sat(t / 1.46f);
            float y = -95 + 635 * (u * u * .83f + u * .17f);
            V o{960, y};
            float s = 39 - 12 * u;
            spot(fr, {960, 548}, 115 - 61 * u, 36 - 13 * u, black, .25f * u);
            spot(fr, o, s, s * (1.11f + .38f * u), black, 1, 85);
            spot(fr, o + V{-s * .3f, -s * .57f}, s * .54f, s * .48f, Col{104, 131, 123}, .9);
            spot(fr, o + V{-s * .36f, -s * .64f}, s * .16f, s * .14f, white, .92);
            spot(fr, {953, y - 132 + 65 * u}, 6, 10, black, .96f, 7);
        }
        if (t > 1.46f && t < 3.72f) {
            float q = t - 1.46f;
            for (int i = 0; i < 90; i++) {
                float a = 6.283f * rnd(i, 20), speed = 190 + 670 * rnd(i, 2);
                float d = q * speed / (1 + .67f * q), r = 1 + 8 * powf(rnd(i, 19), 3);
                V pt{960 + d * cosf(a), 540 + .74f * d * sinf(a) + .18f * d * q};
                spot(fr, pt, r, r, black, .9f * sm(1.85f, .45f, q), 5);
            }
        }
    }
    if (t >= 4.5) {
        V pt = cam.pos(.489, .465);
        float h = 749 * cam.zoom;
        sprite(fr, "title", pt, {h * .477f, 0}, {0, h}, sm(4.6, 5.4, t), .5f, .5f, sm(4.6, 9.2, t));
        sprite(fr, "stamp", pt + V{-h * .206f, h * .318f}, {h * .064f, 0}, {0, h * .107f},
               sm(9.18, 9.58, t));
    }
}
float pulse(float t) {
    return expf(-5.5f * cycle(t - 13.68f, 120.f / 116.f));
}
void texturelight(Frame &fr, Cam c, string n, float t, float u) {
    auto at = [&](float x, float y) { return c.pos(x, y); };
    auto flame = [&](float x, float y, float r, float off) {
        float z = t + off;
        float a = .81f + .09f * sinf(z * 18) + .09f * cosf(z * 11) + .13f * sinf(z * 4.2f);
        V o = at(x, y);
        o.x += r * .014f * cosf(z * 15);
        o.y += r * .019f * sinf(16 * z);
        glow(fr, o, r * c.zoom, fire, a);
        spot(fr, o, r * .093f, r * (.19f + .07f * sinf(z * 9.4f)), white, a * .93f);
    };
    auto spec = [&](float x, float y, float scale, float when) {
        float a = sm(when - .12f, when, u) * sm(when + .16f, when, u);
        glint(fr, at(x, y), scale * c.zoom, .91f * a);
    };
    if (n == "night0") {
        flame(.033, .594, 227, .3);
        flame(.109, .85, 203, .8);
        spec(.81, .082, 72, .34);
        spec(.468, .242, 32, .61);
        hairs(fr, at(.646, .41), 1, t, 925 * c.zoom, black, 21);
        hairs(fr, at(.65, .41), 1, t + .1, 953 * c.zoom, gold, 4);
    } else if (n == "night1") {
        flame(.115, .421, 142, .1);
        flame(.143, .492, 115, .7);
        flame(.164, .597, 144, .4);
        flame(.903, .85, 158, .86);
        spec(.632, .261, 35, .53);
        hairs(fr, at(.62, .296), 1, t, 600 * c.zoom, gold, 12);
    } else if (n == "objects0") {
        flame(.042, .277, 315, .3);
        spec(.777, .405, 88, .62);
        spec(.64, .48, 49, .74);
    } else if (n == "objects1") {
        spec(.482, .423, 162, .60);
    } else if (n == "longing0") {
        flame(.425, .437, 111, .8);
        spec(.47, .697, 56, .48);
        spec(.404, .393, 51, .78);
    } else if (n == "ink1") {
        flame(.783, .623, 79, .23);
        V pos = at(.34, .74);
        for (int i = 0; i < 98; i++) {
            float q = rnd(i, 4);
            V p = pos + V{(rnd(i, 5) - .5f) * (92 + 153 * q) + 13 * cosf(3.1f * t + i), q * 296};
            spot(fr, p, 5 + 43 * rnd(i, 6), .9f + 3 * q, pearl,
                 .84f * powf(.5f + .5f * sinf((1.4f + rnd(i, 7)) * t + i * 7), 3));
        }
    } else if (n == "man0") {
        flame(.8, .694, 169, .7);
        spec(.463, .396, 33, .3);
        hairs(fr, at(.32, .321), -1, t, 750 * c.zoom, black, 15);
    } else if (n == "seasons0") {
        ripples(fr, at(.383, .609), t, .18f, 275 * c.zoom, pearl, .65f);
        spec(.44, .735, 50, .59);
    } else if (n == "lanterns1") {
        flame(.531, .49, 234, .3);
        ripples(fr, at(.52, .746), t, .098f, 680 * c.zoom, gold, .65f);
    } else if (n == "longing1") {
        glow(fr, at(.951, .127), 271, gold, .62 + .15 * cosf(5 * t));
        hairs(fr, at(.682, .278), 1, t, 793 * c.zoom, black, 18);
    } else if (n == "peach1" || n == "red0") {
        float a = .6f + .18f * sinf(t * 1.4f) + .15f * pulse(t);
        glow(fr, at(.49, .51), 393, pearl, a);
        spec(.826, .17, 52, .56);
    } else if (n == "snow0" || n == "join1") {
        hairs(fr, at(.504, .32), 1, t, 740 * c.zoom, pearl, 16);
    } else if (n == "snow1" || n == "winter1" || n == "winter0") {
        bool silver = n != "winter0";
        V p = n == "snow1" ? at(.681, .33) : at(.65, .31);
        hairs(fr, p, 1, t, 1095 * c.zoom, silver ? pearl : black, 23);
        if (n == "snow1") {
            spec(.54, .181, 34, .48);
            spec(.846, .242, 57, .72);
        }
        if (n == "winter1")
            spec(.671, .157, 65, .51);
    } else if (n == "rain1") {
        hairs(fr, at(.714, .316), 1, t, 420 * c.zoom, black, 14);
    } else if (n == "join0") {
        glow(fr, at(.534, .23), 474, pearl, .71f + .2f * sinf(t * 1.9f));
        hairs(fr, at(.601, .434), 1, t, 916 * c.zoom, pearl, 21);
    } else if (n == "red1")
        glow(fr, at(.522, .43), 520, gold, .65f + .27f * pulse(t));
    else if (n == "travel0" || n == "travel1")
        glow(fr, at(.693, .39), 312, gold, .39f + .16f * sinf(1.7f * t));
    else if (n == "heaven0")
        glow(fr, at(.848, .16), 385, pearl, .71f + .21f * sinf(1.9f * t));
    else if (n == "river0")
        spec(.605, .542, 84, .52);
}
void mist(Frame &fr, float t, float power, int seed) {
    for (int j = 0; j < 9; j++) {
        float x = cycle(4000 * rnd(j, seed) + t * (25 + 60 * rnd(j, 19)), 4110) - 1080;
        float y = 590 + 492 * rnd(j, seed + 5) + 26 * sinf(t * .35f + j * 6);
        spot(fr, {x, y}, 910 + 76 * (j % 2), 105 + 220 * rnd(j, seed + 43), frost,
             power * (.6f + .4f * sinf(t * .31f + j)));
    }
}
#include "layer.inc"
void scene(Frame &fr, Shot &s, int frame) {
    auto &n = s.name;
    auto &img = plates[n];
    if (!img.w)
        img.init("plates/" + n + ".yuv");
    float t = frame / 30.f, local = (frame - s.start) / 30.f;
    float u = sat((frame - s.start) / float(s.end - s.start)), p = .48f * u + .52f * ease(u);
    auto has = [&](string a) { return s.has(a); };
    if (has("rush"))
        p = 1 - powf(1 - u, 2.35f);
    if (has("build"))
        p = u * u;
    Cam cam = camera(img, s, p);
    float water = n == "ink1"        ? .712f
                  : n == "seasons0"  ? .827f
                  : n == "lanterns1" ? .77f
                  : n == "alone0"    ? .81f
                  : n == "join1"     ? .71f
                  : n == "travel0"   ? .827f
                                     : 2.f;
    float ex = has("fire") ? 1.9f * sinf(t * 3.33f) + .97f * cosf(t * 7.8f) : 0;
    sample(fr, img, cam, water, t, ex);
    if (n == "ink0")
        opening(fr, t, cam);
    texturelight(fr, cam, n, t, u);
    if (has("mist"))
        mist(fr, t, .128f, s.start);
    if (has("flock"))
        birds(fr, t, u, true, true);
    if (has("geese"))
        birds(fr, t, u, false, false);
    if (has("lamps"))
        lanterns(fr, t, 47, s.start);
    if (has("dust"))
        motes(fr, t, 149, false, false, s.start);
    if (has("fire"))
        motes(fr, t, 125, true, true, s.start);
    if (has("sparks"))
        motes(fr, t, 610, true, true, s.start);
    if (has("drip"))
        rainfall(fr, t, 510, 130, s.start, true);
    if (has("rain"))
        rainfall(fr, t, has("storm") ? 2050 : 1010, has("storm") ? 771 : 326, s.start, false);
    if (has("buds"))
        petals(fr, t, 65, 174, .78f, 0, s.start);
    if (has("bloom"))
        petals(fr, t, 205, 273, 1.18f, 0, s.start);
    if (has("gale"))
        petals(fr, t, 399, 532, 1.04f, 0, s.start);
    if (has("maple"))
        petals(fr, t, 111, -219, 1.07f, 1, s.start);
    if (has("red"))
        petals(fr, t, has("whirl") ? 360 : 77, has("whirl") ? 482 : 146, has("whirl") ? 1.14f : .85f, 2,
               s.start);
    if (has("flake"))
        snow(fr, t, 345, 88, .71f, 33, has("light"));
    if (has("snow"))
        snow(fr, t, 922, 221, 1, 39, has("light"));
    if (has("blast"))
        snow(fr, t, 2175, 487, 1.21f, 85, has("light"));
    if (has("fairy"))
        snow(fr, t, 667, -51, -.51f, 51, true);
    if (has("fly"))
        wingpass(fr, t, u, 1);
    if (has("back"))
        wingpass(fr, t, u, 3);
    if (has("close"))
        wingpass(fr, t, u, 4);
    if (has("away"))
        wingpass(fr, t, u, 2);
    stage(fr, s, t, u, p, cam);
    if (has("fadein"))
        wash(fr, pearl, .57f * sm(.69f, 0, local));
    if (has("fadeout"))
        wash(fr, white, .79f * sm(.87f, 1, u));
    if (has("dark"))
        wash(fr, Col{16, 128, 128}, sm(.69f, 1, u));
    if (has("exit")) {
        wash(fr, Col{16, 128, 128}, sm(295.30f, 299.19f, t));
    }
}
vector<Shot> shots;
void init() {
    rad = load("fx/rad");
    wipe = load("fx/wipe");
    paper = load("fx/paper");
    if (rad.size() != N + 64 || wipe.size() != N + 64 || paper.size() != N + 64) {
        cerr << "Invalid 4K maps" << endl;
        exit(2);
    }
    ifstream in("cuts");
    Shot s;
    double t, tr;
    // The outgoing camera keeps moving during the incoming transition.
    while (in >> t >> s.name >> s.x0 >> s.y0 >> s.z0 >> s.x1 >> s.y1 >> s.z1 >> s.trans >> tr >> s.fx) {
        s.start = lround(t * 30);
        s.duration = lround(tr * 30);
        if ((shots.empty() ? s.start != 0 : s.start <= shots.back().start) || s.start < 0 ||
            s.start >= 8978 || s.duration < 0 || s.duration + s.start >= 8978 || s.z0 < 1 || s.z1 < 1 ||
            s.name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789") != string::npos) {
            cerr << "Invalid shot near " << t << endl;
            exit(2);
        }
        if (shots.size())
            shots.back().end = s.start + s.duration;
        s.end = 8978;
        shots.push_back(s);
    }
    if (shots.empty() || !in.eof()) {
        cerr << "Missing or malformed cuts" << endl;
        exit(2);
    }
}
void render(int frame) {
    int i = 0;
    while (i + 1 < shots.size() && shots[i + 1].start <= frame)
        i++;
    Shot &s = shots[i];
    scene(f, s, frame);
    if (i && frame < s.start + s.duration) {
        float q = ease(float(frame - s.start) / s.duration);
        string tr = s.trans;
        if (tr == "flash") {
            if (q < .5f)
                scene(f, shots[i - 1], frame);
            wash(f, pearl, 1 - fabsf(2 * q - 1));
        } else if (tr == "black") {
            if (q < .5f)
                scene(f, shots[i - 1], frame);
            wash(f, Col{16, 128, 128}, 1 - fabsf(2 * q - 1));
        } else {
            scene(other, shots[i - 1], frame);
            cross(f, other, 1 - q,
                  tr == "soft" ? nullptr : (tr == "iris" || tr == "sink" ? &rad : &wipe),
                  tr == "iris" || tr == "brush");
        }
    }
}
#ifndef MV_POSTER
int main(int argc, char **argv) {
    init();
    int start = 0, end = 8978, step = 1;
    if (argc > 1)
        start = atoi(argv[1]);
    if (argc > 2)
        end = atoi(argv[2]);
    if (argc > 3)
        step = atoi(argv[3]);
    if (start < -1 || start >= end || end > 8978 || step < 1 || step > 8978) {
        cerr << "Usage: build/movie [start|-1] [end-exclusive] [step]" << endl;
        return 2;
    }
    vector<int> nums;
    if (start < 0)
        for (int i = 0; i < shots.size(); i++) {
            auto &s = shots[i];
            nums.push_back((s.start + s.end) / 2);
            cerr << i << " " << s.name << " " << nums.back() << endl;
        }
    else
        for (int i = start; i < end; i += step)
            nums.push_back(i);
    auto timer = chrono::steady_clock::now();
    int at = 0;
    for (int num : nums) {
        render(num);
        if (fwrite(f.b.data(), 1, N * 3 / 2, stdout) != N * 3 / 2)
            return 2;
        at++;
        if (at % 150 == 0 || at == nums.size()) {
            double seconds = chrono::duration<double>(chrono::steady_clock::now() - timer).count();
            cerr << "frame " << num << " (" << at << "/" << nums.size() << "), " << seconds << " s, "
                 << at / seconds << " fps\n";
        }
    }
    return 0;
}
#endif
