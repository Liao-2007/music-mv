// Writing strokes in a 100-unit grid, in the order the pencil touches the page.
using Glyph = vector<vector<V>>;
vector<Glyph> phrase{
    {{{39, 7}, {48, 11}, {57, 17}},
     {{26, 33}, {51, 26}, {51, 52}, {51, 81}, {47, 91}, {35, 81}},
     {{8, 52}, {34, 45}, {25, 62}, {9, 78}},
     {{81, 29}, {72, 39}, {56, 51}},
     {{54, 42}, {64, 58}, {77, 70}, {93, 78}}},
    {{{42, 19}, {78, 13}},
     {{32, 38}, {58, 34}, {88, 30}},
     {{50, 37}, {47, 50}, {41, 59}, {32, 66}},
     {{67, 35}, {64, 56}, {66, 63}, {78, 64}, {88, 61}, {89, 54}},
     {{12, 13}, {24, 25}},
     {{5, 47}, {23, 39}, {18, 57}, {25, 60}, {13, 75}},
     {{6, 79}, {23, 73}, {43, 77}, {70, 84}, {96, 83}}},
    {{{77, 7}, {50, 14}, {20, 17}},
     {{24, 25}, {32, 35}},
     {{46, 21}, {51, 31}},
     {{77, 16}, {64, 32}},
     {{14, 38}, {9, 53}},
     {{15, 41}, {89, 33}, {83, 45}},
     {{21, 56}, {76, 49}},
     {{42, 41}, {35, 59}, {25, 75}, {8, 87}},
     {{37, 65}, {69, 60}, {57, 75}, {43, 85}, {29, 92}},
     {{40, 67}, {58, 79}, {74, 86}, {92, 88}}},
    {{{34, 8}, {21, 29}, {5, 46}},
     {{24, 34}, {23, 91}},
     {{55, 9}, {47, 25}, {35, 41}},
     {{48, 31}, {91, 25}, {85, 39}},
     {{65, 35}, {65, 82}, {62, 90}, {52, 80}},
     {{47, 51}, {40, 63}, {31, 74}},
     {{80, 48}, {89, 59}, {95, 70}}}};
void letters(Frame &fr, Cam cam, float u, bool draw) {
  float tu = draw ? sm(.008, .95, u) : 1;
  float length = 0;
  for (auto &g : phrase)
    for (auto &v : g)
      for (int j = 1; j < v.size(); j++)
        length += hypot(v[j].x - v[j - 1].x, v[j].y - v[j - 1].y) +
                  ((j + 1) == v.size() ? 10 : 0);
  float budget = tu * length;
  V tip{};
  float z = cam.zoom;
  Col ink = {60, 145, 116};
  for (int c = 0; c < 4; c++) {
    auto at = [&](V p) {
      return cam.pos(.573 + .072 * c + (p.x - 50) * .000563,
                     .497 - .003 * c + (p.y - 50) * .001211);
    };
    for (auto &v : phrase[c]) {
      V a = at(v[0]);
      if (budget >= 0)
        tip = a;
      for (int j = 1; j < v.size(); j++) {
        V b = at(v[j]);
        float l = hypot(v[j].x - v[j - 1].x, v[j].y - v[j - 1].y);
        if (budget >= 0) {
          V end = a + (b - a) * sat(budget / l);
          float w = z * (2.35 + .41 * cosf(c + j * .77 + v[0].x));
          stroke(fr, a, end, w, ink, .94);
          spot(fr, a, w, w, ink, .93, 6);
          spot(fr, end, w, w, ink, .91, 6);
          tip = end;
        }
        a = b;
        budget -= l;
      }
      budget -= 10;
    }
  }
  if (draw && u < .99) {
    float angle = .74 + .042 * sin(46 * u),
          a = sm(.995, .93, u) * sm(0, .041, u);
    V h = V{1, 0}.rot(angle), v1{-h.y, h.x};
    if (u > .91)
      tip = tip + V{141, -89} * sm(.91, 1, u);
    spot(fr, tip + V{53, 13}, 139, 23, black, .19 * a);
    sprite(fr, "pencil", tip, h * 108, v1 * 910, a, .50, .99);
  }
}
