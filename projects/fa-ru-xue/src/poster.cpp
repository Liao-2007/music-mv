#define MV_POSTER
#include "movie.cpp"

int main(int argc, char **argv) {
    init();
    Shot s = {0, 180, 0, "snow1", "cut", "", .446, .50, 1, .446, .50, 1};
    if (argc > 1)
        s.name = argv[1];
    if (s.name != "snow0" && s.name != "snow1")
        return 2;
    scene(f, s, 11);
    for (int k = 0; k < 3; k++) {
        int sc = k ? 1 : 2, w = 1920 * sc, h = 1080 * sc;
        B *p = f.plane(k);
        int val = k ? (k == 1 ? 144 : 120) : 24;
        for (int j = 0; j < h; j++)
            for (int i = 0; i < 810 * sc; i++) {
                float x = i / float(sc), y = j / float(sc);
                float opacity =
                    (.72f + .054f * cosf((y - 500) * .004)) * (1 - sm(170, 706, x + .033f * (y - 540)));
                p[j * w + i] = blend(p[j * w + i], val, opacity * 256);
            }
    }
    motes(f, 3.71, 105, true, false, 78);
    sprite(f, "title_gold", {303, 531}, {388, 0}, {0, 826});
    sprite(f, "credit", {119, 583}, {66, 0}, {0, 360});
    sprite(f, "stamp", {116, 805}, {40, 0}, {0, 69});
    moth(f, 1.18, {462, 310}, 39, .59, .19, 1);
    glint(f, {1550, 211}, 51, .84);
    fwrite(f.b.data(), 1, N * 3 / 2, stdout);
    return 0;
}
