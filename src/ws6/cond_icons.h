/* Condition and attendance icons (General Settings) as clean shapes (NikoLiberty4 2026-12-25): "?", the five condition arrows and
 * the star, in the game's own form, size and colours (read from the game's glyph, so the dull versions work too). Units are
 * the glyph's pixels (14 x 16, star 16 x 16); drawn with 4 x 4 samples per output pixel. */
typedef struct { float x, y; } CIV;
static const CIV civ_up[] = {{7.5f,2.5f},{12.9f,9.9f},{9.7f,9.9f},{9.7f,14.9f},{5.3f,14.9f},{5.3f,9.9f},{2.1f,9.9f}};
static const CIV civ_down[] = {{7.5f,15.1f},{2.1f,7.9f},{5.3f,7.9f},{5.3f,3.0f},{9.7f,3.0f},{9.7f,7.9f},{12.9f,7.9f}};
static const CIV civ_right[] = {{12.8f,9.0f},{6.4f,14.8f},{6.4f,11.2f},{1.7f,11.2f},{1.7f,6.8f},{6.4f,6.8f},{6.4f,3.2f}};
static const CIV civ_ur[] = {{12.9f,4.1f},{12.9f,13.0f},{10.1f,10.3f},{5.7f,14.7f},{2.4f,11.4f},{6.8f,7.0f},{4.1f,4.1f}};
static const CIV civ_dr[] = {{12.9f,13.9f},{4.1f,13.9f},{6.8f,11.0f},{2.4f,6.6f},{5.7f,3.3f},{10.1f,7.7f},{12.9f,5.0f}};
static const CIV civ_q[] = {{3.5f,6.0f},{3.6f,4.9f},{4.4f,3.9f},{5.8f,3.3f},{7.5f,3.1f},{9.3f,3.3f},{10.7f,3.9f},{11.5f,5.0f},{11.4f,6.3f},
                            {10.5f,7.5f},{9.0f,8.3f},{7.9f,9.0f},{7.5f,10.1f}};
static float civ_seg(CIV p, CIV a, CIV b)
{
    float dx = b.x - a.x, dy = b.y - a.y, t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / (dx * dx + dy * dy + 1e-9f);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    dx = p.x - a.x - t * dx; dy = p.y - a.y - t * dy;
    return sqrtf(dx * dx + dy * dy);
}
static float civ_poly(CIV p, const CIV *v, int n)       /* signed distance: negative inside */
{
    float d = 1e9f;
    int i, j, in = 0;
    for (i = 0, j = n - 1; i < n; j = i++) {
        float e = civ_seg(p, v[j], v[i]);
        if (e < d) d = e;
        if ((v[i].y > p.y) != (v[j].y > p.y) && p.x < (v[j].x - v[i].x) * (p.y - v[i].y) / (v[j].y - v[i].y) + v[i].x) in = !in;
    }
    return in ? -d : d;
}
/* which: 0 "?", 1 up, 2 up-right, 3 right, 4 down-right, 5 down, 6 star; a: the game's glyph (ARGB, w x h);
 * out: w*S x h*S, straight alpha */
static void civ_draw(int which, const unsigned *a, int w, int h, unsigned *out, int S)
{
    static const struct { const CIV *v; int n; } P[] = {{0,0},{civ_up,7},{civ_ur,7},{civ_right,7},{civ_dr,7},{civ_down,7}};
    CIV st[10];
    int x, y, i, j, k, fx = which == 0 ? 7 : which == 6 ? 8 : 8, fy = which == 0 ? 8 : 9, best = 1000;
    unsigned fill, edge = 0xFF000000u;
    float f[3], e[3];
    fill = fx < w && fy < h ? a[fy * w + fx] : 0xFFFFFFFFu;
    if (which == 6) edge = w > 5 && h > 9 ? a[9 * w + 5] : fill;
    else for (i = 0; i < w * h; i++) {                  /* the outline: the darkest solid colour */
        int s = (a[i] & 255) + ((a[i] >> 8) & 255) + ((a[i] >> 16) & 255);
        if (a[i] >> 24 > 200 && s < best) { best = s; edge = a[i]; }
    }
    for (k = 0; k < 3; k++) { f[k] = (float)((fill >> (16 - 8 * k)) & 255); e[k] = (float)((edge >> (16 - 8 * k)) & 255); }
    for (i = 0; i < 10; i++) {
        float t = i * 3.14159265f / 5, r = i & 1 ? 3.15f : 6.2f;
        st[i].x = 8.5f + r * sinf(t) * 0.94f; st[i].y = 8.3f - r * cosf(t);
    }
    for (y = 0; y < h * S; y++) for (x = 0; x < w * S; x++) {
        float acc[4] = {0, 0, 0, 0};
        for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) {
            CIV p;
            float d, al, c[3], m;
            p.x = (x + (i + 0.5f) / 4) / S; p.y = (y + (j + 0.5f) / 4) / S;
            if (which == 6) {
                d = civ_poly(p, st, 10);
                /* a solid line as the arrows have, in a dark shade of the game's golden edge (NikoLiberty4 2026-12-30: not as crisp
                 * as the condition icons; until then the edge faded out over a pixel). Small enough that the stars of a row,
                 * drawn 15 % bigger, do not touch */
                al = d < 0.95f ? 1.0f : 0;
                m = d < -1.35f ? 0 : d < -0.65f ? (d + 1.35f) / 0.7f * 0.9f : 0.9f;
                for (k = 0; k < 3; k++) c[k] = d < 0 ? f[k] + (e[k] - f[k]) * m : e[k] * 0.28f;
            } else {
                if (which == 0) {
                    CIV dot = {7.5f, 13.6f};
                    float q;
                    d = 1e9f;
                    for (k = 0; k + 1 < (int)(sizeof civ_q / sizeof *civ_q); k++) { q = civ_seg(p, civ_q[k], civ_q[k + 1]); if (q < d) d = q; }
                    d -= 1.35f;
                    q = sqrtf((p.x - dot.x) * (p.x - dot.x) + (p.y - dot.y) * (p.y - dot.y)) - 1.4f;
                    if (q < d) d = q;
                } else d = civ_poly(p, P[which].v, P[which].n);
                al = d < 1.0f ? 1.0f : 0;
                /* inside: the game's darker rim, a little light from the top left */
                m = 1.06f - 0.02f * (p.y - 3.0f);
                if (d > -1.1f) m *= 1.0f - 0.24f * (d + 1.1f) / 1.1f;
                for (k = 0; k < 3; k++) { c[k] = d < 0 ? f[k] * m : e[k]; if (c[k] > 255) c[k] = 255; }
            }
            for (k = 0; k < 3; k++) acc[k] += c[k] * al;
            acc[3] += al;
        }
        out[y * w * S + x] = acc[3] > 0 ? (unsigned)(acc[3] / 16 * 255 + 0.5f) << 24 | (unsigned)(acc[0] / acc[3] + 0.5f) << 16 |
                             (unsigned)(acc[1] / acc[3] + 0.5f) << 8 | (unsigned)(acc[2] / acc[3] + 0.5f) : 0;
    }
}
/* A yellow / red card (NikoLiberty4 2026-12-27) as a clean shape: the box of the picture's solid pixels with small round corners and the game's
 * border, one of its pixels wide. Fill = the middle's colour, border = the darkest solid one. a: the game's card (ARGB, w x h);
 * out: w*S x h*S, straight alpha. Returns 0 when there is no card in the picture */
static int crd_draw(const unsigned *a, int w, int h, unsigned *out, int S)
{
    int x, y, i, j, k, x0 = w, y0 = h, x1 = -1, y1 = -1, best = 1000;
    unsigned fill, edge = 0;
    float cx, cy, hx, hy;
    const float R = 1.3f, B = 1.0f;                     /* corner radius and border, in the game's pixels */
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
        unsigned v = a[y * w + x];
        int s = (int)((v & 255) + (v >> 8 & 255) + (v >> 16 & 255));
        if (v >> 24 < 200) continue;
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
        if (s < best) { best = s; edge = v; }
    }
    if (x1 - x0 < 4 || y1 - y0 < 4) return 0;
    fill = a[(y0 + y1) / 2 * w + (x0 + x1) / 2];
    cx = (x0 + x1 + 1) * 0.5f; cy = (y0 + y1 + 1) * 0.5f; hx = (x1 + 1 - x0) * 0.5f; hy = (y1 + 1 - y0) * 0.5f;
    for (y = 0; y < h * S; y++) for (x = 0; x < w * S; x++) {
        int in = 0, bd = 0;
        for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) {
            float dx = (x + (i + 0.5f) / 4) / S - cx, dy = (y + (j + 0.5f) / 4) / S - cy, qx, qy, d;
            qx = (dx < 0 ? -dx : dx) - hx + R; qy = (dy < 0 ? -dy : dy) - hy + R;
            d = qx > 0 && qy > 0 ? sqrtf(qx * qx + qy * qy) - R : (qx > qy ? qx : qy) - R;     /* distance to the round box */
            if (d < 0) { in++; if (d > -B) bd++; }
        }
        out[y * w * S + x] = in ? (unsigned)(in * 255 / 16) << 24 : edge & 0xFFFFFF;
        if (in) for (k = 0; k < 24; k += 8)
            out[y * w * S + x] |= (unsigned)(((fill >> k & 255) * (in - bd) + (edge >> k & 255) * bd + in / 2) / in) << k;
    }
    return 1;
}
