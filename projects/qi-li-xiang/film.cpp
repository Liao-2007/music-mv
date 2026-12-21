// 七里香 — 30 fps / BT.709. Frame space is 1920x1080 in logical units.
#include "motion.hpp"
vector<Shot> edit;
vector<int> frames;
set<string> requested;
void readTimeline() {
  ifstream is("timeline.txt");
  string line;
  while (getline(is, line)) {
    if (line.empty() || line[0] == '#')
      continue;
    istringstream ls(line);
    Shot s{};
    double seconds;
    if (!(ls >> seconds >> s.name >> s.trans >> s.x0 >> s.y0 >> s.z0 >> s.x1 >>
          s.y1 >> s.z1 >> s.fx))
      throw runtime_error(line);
    s.start = lround(seconds * 30.0);
    if (!edit.empty()) {
      auto &a = edit.back();
      a.end = s.start;
      a.duration = a.end - a.start;
      if (a.duration <= 0)
        throw runtime_error("Non-increasing timeline");
    }
    edit.push_back(s);
  }
}
void render(Frame &fr, Shot &s, int i, bool gather) {
  float t = i / 30.f, u = sat(float(i - s.start) / s.duration),
        sec = (i - s.start) / 30.f;
  float p = .64 * u + .36 * ease(u);
  auto has = [&](const string &fx) { return s.has(fx); };
  string id = s.name;
  bool soft = has("focus") || has("last") || has("intro");
  if (gather) {
    requested.insert(id);
    if (soft)
      requested.insert(id + "+");
    if (has("sketch"))
      requested.insert("paper1");
    return;
  }
  auto &im = plates.at(id);
  Cam cam = camera(im, s, p);
  if (has("run") || has("train")) {
    cam.dx =
        clamp(cam.dx + cam.ww * .0024f * sinf(t * 8), .002f, .998f - cam.ww);
    cam.dy =
        clamp(cam.dy + cam.hh * (has("run") ? .0095f : .002f) * sinf(t * 15),
              .002f, .998f - cam.hh);
  }
  sample(fr, im, cam, 0);
  if (soft) {
    float b = has("last")    ? sm(.67, .984, u)
              : has("intro") ? sm(1.98, .10, t)
                             : sm(.34, 0, u);
    if (b > .001) {
      sample(defocus, plates.at(id + "+"), cam, 0);
      cross(fr, defocus, b);
    }
  }
  if (has("sketch")) {
    Pic &dst = plates.at("paper1");
    sample(defocus, dst, camera(dst, s, p), 0);
    cross(fr, defocus, sm(.03, .84, u), &wipe, true);
  }
  if (has("drizzle"))
    rain(fr, t, false);
  if (has("pane"))
    rain(fr, t, true);
  if (has("pool"))
    pool(fr, t, 647);
  if (has("light"))
    helios(fr, t, has("west"), has("flare") ? 1.69 : .83);
  if (has("glint"))
    flies(fr, t, 175, false, 239);
  if (has("dusk"))
    flies(fr, t, 269, true);
  if (has("dust"))
    dust(fr, t, 128);
  if (has("bird"))
    birds(fr, t, u, false, false);
  if (has("gull"))
    birds(fr, t, u, true, true);
  if (has("garden"))
    florets(fr, t, 27);
  if (has("gust"))
    florets(fr, t, 115, 0, 1.61);
  if (has("breeze"))
    florets(fr, t, 17, 2, 1.4);
  if (has("gold"))
    florets(fr, t, 26, 3, .85, .8);
  if (has("fall"))
    florets(fr, t, 17, 3, 1.2);
  if (has("swarm"))
    flight(fr, t, u, 33, has("right"), .87);
  if (has("waltz"))
    flight(fr, t, u, 13, true, .79);
  if (has("blue"))
    flight(fr, t, u, 6, false, .66);
  if (has("hero")) {
    float q = u * 1.38 - .16;
    V pos{q * 1920, 608 - 285 * q + 102 * sinf(10 * q)};
    moth(fr, t, pos, 49 + 96 * powf(sin(PI * u), 2), .91 + .44 * cosf(10 * q),
         .24 * sin(t * 2), .97);
  }
  if (has("lake")) {
    V o = cam.pos(.459, .679);
    for (int j = 0; j < 3; j++) {
      float r = fract(.54 * t + j / 3.f);
      ripple(fr, o, 96 + 461 * r, 21 + 101 * r, sm(1, .20, r) * .62);
    }
  }
  if (has("ink"))
    letters(fr, cam, u, true);
  if (has("poem"))
    letters(fr, cam, u, false);
  if (has("fleet"))
    flotilla(fr, t, u);
  if (has("lantern"))
    lanterns(fr, t, u, has("close") ? 64 : 32, has("close") ? 746 : 472);
  if (id == "sky1")
    perseid(fr, t);
  if (has("intro"))
    wash(fr, dark, sm(1.25, .1, t));
  if (has("credits"))
    title(fr, t + .85f);
  if (has("flash"))
    wash(fr, champagne, .27 * sm(.50, 0, sec));
  if (has("burst"))
    wash(fr, white, .4 * sm(.41, 0, sec));
  if (has("last")) {
    if (u < .82) {
      float q = sm(.06, .83, u);
      V pos{1911 - 2150 * q, 345 + 178 * q - 96 * sinf(12 * q)};
      moth(fr, t, pos, 38 + 38 * sinf(q * PI), -.85 + .45 * cosf(10 * q),
           .3f * sin(t * 2), .94 * sm(0, .17, u));
    }
    wash(fr, dark, sm(295.03, 299.19, t));
  }
}
void compose(int i, bool gather) {
  int k = 0;
  while (edit[k].end <= i)
    k++;
  auto &s = edit[k];
  render(f, s, i, gather);
  int len = s.trans == "C" ? 0 : s.trans == "P" ? 19 : stoi(s.trans);
  if (i < s.start + len) {
    render(other, edit.at(k - 1), i - len / 2, gather);
    if (!gather && s.trans == "P")
      turn(f, other, (i + .5f - s.start) / len);
    else if (!gather)
      cross(f, other, 1 - sm(s.start, s.start + len, i + .5));
  }
}
void prepare() {
  string cmd = "python3 prepare.py " + to_string(W);
  for (auto &id : requested) {
    if (id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789+") !=
        string::npos)
      throw runtime_error("Bad plate id");
    cmd += " " + id;
  }
  FILE *in = popen(cmd.c_str(), "r");
  for (auto &id : requested) {
    auto &im = plates[id];
    if (fread(&im.w, 4, 1, in) != 1 || fread(&im.h, 4, 1, in) != 1)
      throw runtime_error("Missing plate " + id);
    size_t size = im.w * im.h * 3 / 2;
    im.b.resize(size + 128);
    if (fread(im.b.data(), 1, size, in) != size)
      throw runtime_error("Short read " + id);
  }
  if (pclose(in))
    throw runtime_error("Artwork preparation failed");
  wipe.resize(N + 128);
  rad.resize(N + 128);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float u = x * 1.f / W, v = y * 1.f / H;
      wipe[y * W + x] =
          clamp(int(36 + 158 * u + 41 * v + 16 * sinf(12 * v + 7 * u) +
                    7 * sinf(51 * u - 14 * v) + 7 * rnd(y * W + x, 8)),
                0, 255);
      rad[y * W + x] = clamp(
          int(446 * abs(.5f - u) + 17 * sinf(v * 9) + 11 * rnd(y * W + x, 92)),
          0, 255);
    }
}
int main(int argc, char **argv) {
  readTimeline();
  int count = edit.back().start;
  if (argc >= 2 && string(argv[1]) == "stills") {
    for (int i = 2; i < argc; i++)
      frames.push_back(clamp(int(lround(atof(argv[i]) * 30)), 0, count - 1));
  } else {
    int j0 = argc > 1 ? atoi(argv[1]) : 0,
        j1 = argc > 2 ? atoi(argv[2]) : count;
    for (int i = max(0, j0); i < min(j1, count); i++)
      frames.push_back(i);
  }
  for (int i : frames)
    compose(i, true);
  prepare();
  int n = 0;
  auto start = chrono::steady_clock::now();
  for (int i : frames) {
    compose(i, false);
    if (fwrite(f.b.data(), 1, N * 3 / 2, stdout) != N * 3 / 2)
      return 3;
    if (++n % 240 == 0)
      cerr << n << "/" << frames.size() << "   "
           << n / chrono::duration<double>(chrono::steady_clock::now() - start)
                      .count()
           << " fps" << endl;
  }
  return 0;
}
