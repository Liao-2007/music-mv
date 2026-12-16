void silks(Frame &fr, float t, float action, int ribbon) {
    float phase = 4.7 * t + ribbon * .73;
    float rise = 1195 - 1280 * action + 126 * ribbon;
    float maxWidth = ribbon ? 44 : 113;
    for (int k = 0; k < 3; k++) {
        int scale = k ? 1 : 2, w = 1920 * scale, h = 1080 * scale;
        B *p = fr.plane(k);
        for (int x = 0; x < w; x++) {
            float u = float(x) / w;
            float aim =
                rise - 272 * u + 111 * sinf(7.2f * u - phase * .61f) + 95 * cosf(11 * u - phase * .84f);
            float twist = phase * .72f - 9 * u + .5f * sinf(6 * u + phase * .2f);
            float light = cosf(twist),
                  d = 2 + maxWidth * abs(sinf(twist)) * (.87f + .24f * cosf(6 * u - phase * .66f));
            float o = aim * scale, hi = d * scale;
            int mat[3] = {int(79 + 28 * light + 6 * sinf(6 * twist)), 97, 204};
            for (int y = max(0, int(o - hi)); y < min(h, int(o + hi) + 1); y++) {
                float b = (y - o) / hi, dist = fabsf(b);
                int v = mat[k];
                float a = (.61 + .23 * dist * dist - .16f * ribbon) * sat((1 - dist) * hi);
                if (k == 0)
                    v += int(b * light * 21 + 4 * sinf(twist + 21 * b));
                if (dist > .939f && dist < .966f) {
                    v = gold.p[k];
                    a *= .86;
                }
                p[y * w + x] = blend(p[y * w + x], v, int(256 * a));
            }
        }
    }
}
void stage(Frame &fr, Shot &s, float t, float u, float p, Cam cam) {
    string n = s.name;
    auto at = [&](float a, float b) { return cam.pos(a, b); };
    if (n == "night1" || n == "letters0" || n == "longing1") {
        float start = n == "letters0" ? 149 : 227;
        sprite(fr, "screen", {start - 830 * (1 - powf(1 - p, 3)), 519}, {526, 0}, {0, 1450}, .88f);
    }
    if (n == "peach0" || n == "spring0" || n == "spring1" || n == "man0" || n == "peach1") {
        bool right = n == "spring1";
        float sign = right ? -1 : 1;
        float left = n == "man0" ? -475 : (n == "peach1" ? -448 : -238);
        float drift = s.z1 > s.z0 ? p : 1 - p;
        float pos = left - drift * 639, drop = (n == "man0" ? -291 : -163) - 125 * drift;
        sprite(fr, "blossom", {(right ? 1920 - pos : pos), drop}, {sign * 982, 36 * sinf(t * 1.2f)},
               {19 * cosf(t * 1.4f), 582}, .94f, 0, 0);
    }
    if (n == "rain1" || n == "seasons0" || n == "rain0") {
        float dx = (n == "rain0" ? -426 : -149);
        float atx = dx + (u - .6f) * 612 * (s.x1 > s.x0 ? -1 : 1);
        sprite(fr, "willow", {atx, -205}, {720, 21 * sinf(t * 1.34f)}, {66 * sinf(t * 1.72f), 605},
               .78f, 0, 0);
    }
    if (n == "letters0")
        glow(fr, at(.937, .596), 237, fire, .73f + .13f * sinf(11 * t));
    if (n == "letters1") {
        glow(fr, at(.978, .54), 326, fire, .77f + .2f * sinf(12.8f * t));
        glow(fr, at(.913, .715), 190, gold, .67f + .25f * cosf(8 * t));
        hairs(fr, at(.52, .452), -1, t, 840 * cam.zoom, gold, 10);
    }
    if (n == "snow1") {
        float q = sm(.09f, .88f, u);
        V a = at(.546, .203);
        V b = at(.546f - .017f * q, .203f + .317f * q * q);
        stroke(fr, a, b, 1.53, pearl, .53f * sm(.09f, .29f, u));
        spot(fr, b, 7.5, 10.5, white, .74f * sm(.1, .26, u));
        glint(fr, b, 22, .88f * sm(.51, .75, u));
    }
    if (n == "red1" || n == "join1") {
        int total = n == "red1" ? 49 : 26;
        for (int i = 0; i < total; i++) {
            float q = fract(.75f * u + rnd(i, 33)), a = rnd(i, 34) * 6.28f + .83f * q;
            float r = 70 + 1490 * q * q;
            V o = at(.5, .485) + V{r * cosf(a), r * .69f * sinf(a) - 130 * q};
            moth(fr, t, o, 6 + 56 * q * q * (.5f + rnd(i, 82)), a + PI * .5f, .35f * cosf(i),
                 .9f * sm(.04, .45, q) * sm(1, .84, q), i);
        }
    }
    if ((t > 155.47f && t < 157.96f) || (t > 224.85f && t < 227.32f) || (t > 266.8f && t < 269.33f)) {
        float q = t < 200   ? (t - 155.47f) / 2.49f
                  : t < 250 ? (t - 224.85f) / 2.47f
                            : (t - 266.8f) / 2.53f;
        silks(fr, t, 1.95f * q - .48f, 0);
        silks(fr, t, 1.86f * q - .39f, 1);
    }
}
