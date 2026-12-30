/* Smooth 2x / 4x enlargement of small pictures (menu icons, emblems, kits), 2026-12-24. Directional cubic interpolation: the new
 * pixels are interpolated along the edge that runs through them (first the diagonals, then across / down), so slanted and round
 * outlines come out smooth instead of stepped; then the ramps are narrowed within their own minimum and maximum (no halos).
 * The method is DCCI (directional cubic convolution interpolation, D. Zhou, X. Shen and W. Dong, 2012), written anew here.
 * No Windows calls: also compiled by tools/upscale_test.c. Pixels are A8R8G8B8, w * h without padding */
#define UP_P 6
static float up_abs(float a) { return a < 0 ? -a : a; }
static void up_mix(float *o, const float *v1, const float *v2, float d1, float d2)
{
    float r = (1 + d1) / (1 + d2), w1, w2;
    int k;
    if (r > 1.15f) { for (k = 0; k < 4; k++) o[k] = v2[k]; return; }
    if (r < 1 / 1.15f) { for (k = 0; k < 4; k++) o[k] = v1[k]; return; }
    w1 = 1 / (1 + d1 * d1 * d1 * d1 * d1); w2 = 1 / (1 + d2 * d2 * d2 * d2 * d2);
    for (k = 0; k < 4; k++) o[k] = (w1 * v1[k] + w2 * v2[k]) / (w1 + w2);
}
static float up_l(const float *p) { return p[0] * 0.11f + p[1] * 0.59f + p[2] * 0.3f + p[3] * 0.8f; }
/* a: w * h * 4 floats 0..1, colour times alpha; returns 2w * 2h * 4 (malloc) */
static float *up_double(const float *a, int w, int h)
{
    static const float c[4] = {-1 / 16.0f, 9 / 16.0f, 9 / 16.0f, -1 / 16.0f};
    int H = h + 2 * UP_P, W = w + 2 * UP_P, W2 = 2 * W, H2 = 2 * H, x, y, i, j, k, q;
    float *o = calloc(W2 * H2 * 4, sizeof(float)), *L = calloc(W2 * H2, sizeof(float)), *r = malloc(4 * w * h * 4 * sizeof(float));
    if (!o || !L || !r) { free(o); free(L); free(r); return NULL; }
#define O(yy, xx) (o + ((yy) * W2 + (xx)) * 4)
#define LL(yy, xx) L[(yy) * W2 + (xx)]
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            int sx = x - UP_P, sy = y - UP_P;
            const float *p;
            sx = sx < 0 ? 0 : sx >= w ? w - 1 : sx; sy = sy < 0 ? 0 : sy >= h ? h - 1 : sy;
            p = a + (sy * w + sx) * 4;
            for (k = 0; k < 4; k++) O(2 * y, 2 * x)[k] = p[k];
            LL(2 * y, 2 * x) = up_l(p);
        }
    for (y = 1; y < H - 2; y++)                 /* the middle of four pixels: along one diagonal or the other */
        for (x = 1; x < W - 2; x++) {
            float d1 = 0, d2 = 0, v1[4] = {0}, v2[4] = {0};
            for (j = -1; j < 2; j++)
                for (i = -1; i < 2; i++) {
                    int yy = 2 * (y + j), xx = 2 * (x + i);
                    d1 += up_abs(LL(yy, xx) - LL(yy + 2, xx + 2));
                    d2 += up_abs(LL(yy + 2, xx) - LL(yy, xx + 2));
                }
            for (q = 0; q < 4; q++)
                for (k = 0; k < 4; k++) {
                    v1[k] += c[q] * O(2 * (y + q - 1), 2 * (x + q - 1))[k];
                    v2[k] += c[q] * O(2 * (y + 2 - q), 2 * (x + q - 1))[k];
                }
            up_mix(O(2 * y + 1, 2 * x + 1), v1, v2, d1 * 2, d2 * 2);
        }
    for (y = 1; y < H2; y += 2) for (x = 1; x < W2; x += 2) LL(y, x) = up_l(O(y, x));
    for (y = 6; y < H2 - 6; y++)                /* the rest: across or down */
        for (x = 6 + !(y & 1); x < W2 - 6; x += 2) {
            float d1 = 0, d2 = 0, v1[4] = {0}, v2[4] = {0};
            for (j = -2; j <= 2; j++)
                for (i = -2; i <= 0; i++)
                    if ((i + j) & 1) {
                        d1 += up_abs(LL(y + j, x + i) - LL(y + j, x + i + 2));
                        d2 += up_abs(LL(y + i, x + j) - LL(y + i + 2, x + j));
                    }
            for (q = 0; q < 4; q++)
                for (k = 0; k < 4; k++) { v1[k] += c[q] * O(y, x + 2 * q - 3)[k]; v2[k] += c[q] * O(y + 2 * q - 3, x)[k]; }
            up_mix(O(y, x), v1, v2, d1 * 1.5f, d2 * 1.5f);
        }
    for (y = 0; y < 2 * h; y++)                 /* half a pixel up and left: the picture keeps its place */
        for (x = 0; x < 2 * w; x++) {
            int yy = y + 2 * UP_P, xx = x + 2 * UP_P;
            for (k = 0; k < 4; k++) {
                float v = (O(yy, xx)[k] + O(yy - 1, xx)[k] + O(yy, xx - 1)[k] + O(yy - 1, xx - 1)[k]) * 0.25f;
                r[(y * 2 * w + x) * 4 + k] = v < 0 ? 0 : v > 1 ? 1 : v;
            }
        }
#undef O
#undef LL
    free(o); free(L);
    return r;
}
static int up_sharp(float *a, int w, int h)
{
    float *s = malloc(w * h * 4 * sizeof(float));
    int x, y, i, j, k;
    if (!s) return 0;
    memcpy(s, a, w * h * 4 * sizeof(float));
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            for (k = 0; k < 4; k++) {
                float lo = 9, hi = -9, m = 0, c = s[(y * w + x) * 4 + k], v;
                for (j = -1; j < 2; j++)
                    for (i = -1; i < 2; i++) {
                        int yy = y + j < 0 ? 0 : y + j >= h ? h - 1 : y + j, xx = x + i < 0 ? 0 : x + i >= w ? w - 1 : x + i;
                        v = s[(yy * w + xx) * 4 + k];
                        if (v < lo) lo = v;
                        if (v > hi) hi = v;
                        m += v;
                    }
                v = c + (c - m / 9) * 1.6f;
                a[(y * w + x) * 4 + k] = v < lo ? lo : v > hi ? hi : v;
            }
    free(s);
    return 1;
}
/* scale 2 or 4; returns (w * scale) * (h * scale) pixels (malloc) or NULL */
static unsigned *up_scale(const unsigned *px, int w, int h, int scale)
{
    float *a = malloc(w * h * 4 * sizeof(float)), *b;
    unsigned *out;
    int i, k, n;
    if (!a) return NULL;
    for (i = 0; i < w * h; i++) {
        float al = (px[i] >> 24) / 255.0f;
        for (k = 0; k < 3; k++) a[i * 4 + k] = (px[i] >> (8 * k) & 255) / 255.0f * al;
        a[i * 4 + 3] = al;
    }
    for (; scale > 1; scale /= 2) {
        b = up_double(a, w, h);
        free(a);
        if (!(a = b)) return NULL;
        w *= 2; h *= 2;
        if (!up_sharp(a, w, h)) { free(a); return NULL; }
    }
    n = w * h;
    if ((out = malloc(n * 4)))
        for (i = 0; i < n; i++) {
            float al = a[i * 4 + 3];
            out[i] = (unsigned)(al * 255 + 0.5f) << 24;
            for (k = 0; k < 3; k++) {
                float v = al > 0.002f ? a[i * 4 + k] / al : 0;
                out[i] |= (unsigned)((v > 1 ? 1 : v) * 255 + 0.5f) << (8 * k);
            }
        }
    free(a);
    return out;
}
