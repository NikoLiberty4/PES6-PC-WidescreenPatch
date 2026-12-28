/* PES6 PC widescreen - built-in sound effects engine (2026-12-16).
 *
 * Why: PES6 plays music and commentary with CRI ADX on DirectSound, but its sound effects (menu sounds, ball kicks,
 * whistles, crowd effects) go through DirectMusic, which Wine / Proton (Mac, Linux, Steam Deck) has never implemented
 * well (WineHQ bug 55998: no effects at all). The usual fix, winetricks directmusic dsdmo, installs Microsoft's own
 * DLLs (cannot be shipped here) and still glitches.
 *
 * What the game does with DirectMusic (PES6.exe 875830..876CC0): CoCreateInstance Loader8 + Performance8, InitAudio
 * on its own DirectSound8 (stereo + reverb path, 128 pchannels), GetDefaultAudioPath, the 3D listener and the
 * WavesReverb DMO from that path, PChannelInfo(0) -> port -> IDirectMusicPortDownload, QI IDirectMusicGraph. Then it
 * downloads its own DLS data: one wave per sound (16-bit mono PCM) and one instrument per sound (one region over the
 * whole key / velocity range, optional forward loop, volume envelope), and plays them with raw MIDI PMsgs
 * (AllocPMsg / StampPMsg / SendPMsg): patch changes, note on / off, CC7 volume, CC10 pan, CC91 reverb send, RPN 0
 * pitch-bend range, pitch bend. It never loads music files.
 *
 * So the engine here replaces just that: CoCreateInstance (the exe's import) returns our objects for the two
 * DirectMusic classes, they take the downloads and the MIDI messages, and a mixer thread plays the voices (DLS
 * volume envelope, pitch, pan, loops, reverb send) into one streaming DirectSound buffer on the game's DirectSound
 * device, which works under Wine. Lives in the loader (d3d8.dll / widescreen6.dll), never in the hot-reloaded core:
 * the game keeps our object pointers for its whole run.
 *
 * [Sound] Effects = Auto (built-in under Wine / Proton, DirectMusic on Windows) | BuiltIn | DirectMusic;
 * EffectsVolume = percent (built-in engine). Read at game start. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <math.h>
#include <stdio.h>
#include <share.h>
#include <string.h>

static char dmx_ini[MAX_PATH];
static int dmx_logn;
static void dlog(const char *fmt, ...)
{
    char path[MAX_PATH], *s;
    FILE *f;
    va_list ap;
    if (dmx_logn > 400 || !GetPrivateProfileIntA("Debug", "Log", 0, dmx_ini)) return;   /* never flood the log; off with [Debug] Log 0 */
    dmx_logn++;
    GetModuleFileNameA(NULL, path, MAX_PATH);
    s = strrchr(path, '\\');
    strcpy(s ? s + 1 : path, "widescreen6.log");
    if (!(f = _fsopen(path, "a", _SH_DENYNO))) return;
    va_start(ap, fmt);
    fputs("SOUND: ", f);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fclose(f);
}

/* ---- GUIDs -------------------------------------------------------------------------------------- */
static const GUID X_CLSID_DMLoader = {0xd2ac2892, 0xb39b, 0x11d1, {0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd}};
static const GUID X_CLSID_DMPerformance = {0xd2ac2881, 0xb39b, 0x11d1, {0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd}};
static const GUID X_IID_DMGraph = {0x2befc277, 0x5497, 0x11d2, {0xbc, 0xcb, 0x00, 0xa0, 0xc9, 0x22, 0xe6, 0xeb}};
static const GUID X_IID_DMPortDownload = {0xd2ac287a, 0xb39b, 0x11d1, {0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd}};
static const GUID X_IID_DS3DListener = {0x279afa84, 0x4981, 0x11ce, {0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};
static const GUID X_IID_WavesReverb8 = {0x46858c3a, 0x0dc6, 0x45e3, {0xb7, 0x60, 0xd4, 0xee, 0xf1, 0x6c, 0xb3, 0x25}};

/* ---- COM plumbing: every method the game does not use is a stub with the right argument count ---- */
static void stub_log(int n, void *ret) { dlog("unimplemented DirectMusic call (%d args) from %p\n", n, ret); }
#define STUB(n, ...) static HRESULT WINAPI stub##n(void *t __VA_ARGS__) \
    { (void)t; stub_log(n, __builtin_return_address(0)); return E_NOTIMPL; }
STUB(0) STUB(1, , DWORD a) STUB(2, , DWORD a, DWORD b) STUB(3, , DWORD a, DWORD b, DWORD c)
STUB(4, , DWORD a, DWORD b, DWORD c, DWORD d) STUB(5, , DWORD a, DWORD b, DWORD c, DWORD d, DWORD e)
STUB(6, , DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f)
STUB(7, , DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f, DWORD g)
STUB(8, , DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f, DWORD g, DWORD h)
STUB(9, , DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f, DWORD g, DWORD h, DWORD i)
STUB(10, , DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f, DWORD g, DWORD h, DWORD i, DWORD j)
static void *const stubs[11] = {stub0, stub1, stub2, stub3, stub4, stub5, stub6, stub7, stub8, stub9, stub10};
static void vt_fill(void **vt, const BYTE *nargs, int n)
{
    int i;
    for (i = 0; i < n; i++) vt[i] = stubs[nargs[i]];
}

typedef struct { void **vt; LONG ref; } OBJ;
static ULONG WINAPI o_AddRef(OBJ *o) { return InterlockedIncrement(&o->ref); }
static ULONG WINAPI o_Release(OBJ *o) { LONG r = InterlockedDecrement(&o->ref); return r > 0 ? r : 0; }   /* singletons */

/* ---- synth state ---------------------------------------------------------------------------------- */
#define OUT_RATE 48000
#define MAX_VOICES 64
#define NCH 256
typedef struct {
    float attack, decay, release, sus_db;       /* seconds; sustain in dB (0 .. -96) */
} ART;
typedef struct {
    BYTE klo, khi, vlo, vhi;
    WORD unity;
    short fine;
    float atten;                                /* gain from lAttenuation */
    DWORD wave;                                 /* wave DLId */
    int loop;
    DWORD ls, ll;
    ART art;
} REGION;
typedef struct INSTR {
    DWORD patch, dlid;
    int nreg;
    REGION reg[8];
    struct INSTR *next;                         /* hash chain */
} INSTR;
typedef struct {
    const BYTE *data;
    DWORD frames, rate;
    int bits, chans;
} WAVE;
typedef struct {
    BYTE vol, expr, pan, rev, rpn_msb, rpn_lsb;
    int bend, bend_range;                       /* 14-bit; semitones */
    DWORD patch;
} CHAN;
typedef struct {
    int on, ch, key, released, stage;           /* stage 0 attack, 1 decay, 2 sustain, 3 release */
    const REGION *rg;
    const WAVE *wv;
    double pos, step;
    float lin, db, amp, vgain;
    unsigned age;
} VOICE;

static CRITICAL_SECTION cs;
static CHAN chans[NCH];
static VOICE voices[MAX_VOICES];
static unsigned voice_age;
#define IHASH 4096
static INSTR *ihash[IHASH];
static WAVE **waves;
static DWORD nwaves, next_dlid = 1;
static float master = 1.0f, path_gain = 1.0f;
static struct { float in_gain, mix, time, hf; } rvb_par = {0, 0, 1000, 0.001f};

static float tc_sec(LONG tc)                    /* DLS time cents -> seconds (0x80000000 = 0) */
{
    if (tc == (LONG)0x80000000) return 0;
    return (float)pow(2.0, tc / (1200.0 * 65536.0));
}
static void chan_reset(CHAN *c)
{
    c->vol = 100; c->expr = 127; c->pan = 64; c->rev = 40; c->rpn_msb = c->rpn_lsb = 127;
    c->bend = 8192; c->bend_range = 2;
}
static void synth_reset(void)
{
    int i;
    for (i = 0; i < NCH; i++) { chan_reset(&chans[i]); chans[i].patch = 0; }
    memset(voices, 0, sizeof voices);
}
static INSTR *instr_find(DWORD patch)
{
    INSTR *p;
    for (p = ihash[(patch ^ (patch >> 8) ^ (patch >> 16)) & (IHASH - 1)]; p; p = p->next)
        if (p->patch == patch) return p;
    return NULL;
}
static void instr_add(INSTR *n)
{
    INSTR **h = &ihash[(n->patch ^ (n->patch >> 8) ^ (n->patch >> 16)) & (IHASH - 1)], *p;
    for (p = *h; p; p = p->next)
        if (p->patch == n->patch) {             /* replaced by a newer download */
            INSTR *keep = p->next;
            *p = *n;
            p->next = keep;
            free(n);
            return;
        }
    n->next = *h;
    *h = n;
}

/* ---- download parsing (dmdls.h layouts) --------------------------------------------------------- */
#define RD(p, o) (*(const DWORD *)((const BYTE *)(p) + (o)))
#define RW(p, o) (*(const WORD *)((const BYTE *)(p) + (o)))
static const BYTE *dl_part(const BYTE *b, DWORD size, DWORD idx, DWORD need)
{
    DWORD n = RD(b, 8), off;
    if (idx >= n) return NULL;
    off = RD(b, 16 + idx * 4);
    return off + need <= size ? b + off : NULL;
}
static void art_parse(ART *a, const BYTE *b, DWORD size, DWORD art_idx)
{
    const BYTE *ar = art_idx ? dl_part(b, size, art_idx, 8) : NULL, *p;
    a->attack = a->decay = a->release = 0;
    a->sus_db = 0;
    if (!ar || !(p = dl_part(b, size, RD(ar, 0), 0x50))) return;
    /* DMUS_ARTICPARAMS: LFO 0x00..0x17, VolEG 0x18: attack, decay, sustain, release */
    a->attack = tc_sec(RD(p, 0x18));
    a->decay = tc_sec(RD(p, 0x1c));
    {
        float s = (LONG)RD(p, 0x20) / 65536.0f / 1000.0f;      /* 0.1% units */
        if (s < 0) s = 0;
        if (s > 1) s = 1;
        a->sus_db = -96.0f * (1.0f - s);
    }
    a->release = tc_sec(RD(p, 0x24));
}
static int dl_instrument(const BYTE *b, DWORD size, DWORD dlid)
{
    static int logged;
    const BYTE *in = dl_part(b, size, 0, 24), *r;
    INSTR *n;
    ART glob;
    DWORD ri, guard = 0;
    if (!in) return 0;
    n = calloc(1, sizeof *n);
    n->patch = RD(in, 0);
    n->dlid = dlid;
    art_parse(&glob, b, size, RD(in, 8));
    for (ri = RD(in, 4); ri && n->nreg < 8 && guard++ < 64; ri = RD(r, 0x10)) {
        REGION *g = &n->reg[n->nreg];
        if (!(r = dl_part(b, size, ri, 0x48))) break;
        g->klo = (BYTE)RW(r, 0); g->khi = (BYTE)RW(r, 2); g->vlo = (BYTE)RW(r, 4); g->vhi = (BYTE)RW(r, 6);
        if (RD(r, 0xc)) art_parse(&g->art, b, size, RD(r, 0xc)); else g->art = glob;
        g->wave = RD(r, 0x20);                  /* WaveLink.ulTableIndex */
        g->unity = RW(r, 0x28);                 /* WSMPL at 0x24 */
        g->fine = (short)RW(r, 0x2a);
        g->atten = (float)pow(10.0, ((LONG)RD(r, 0x2c) / 655360.0) / 20.0);
        g->loop = RD(r, 0x34) && RD(r, 0x3c) == 0;      /* one forward loop (WLOOP at 0x38) */
        if (RD(r, 0x34)) { g->ls = RD(r, 0x40); g->ll = RD(r, 0x44); }
        if (g->ll == 0) g->loop = 0;
        n->nreg++;
    }
    if (logged++ < 12)
        dlog("instrument %lu patch %06lX: %d region(s), wave %lu, unity %u fine %d, loop %d (%lu+%lu), "
             "env A %.3f D %.3f S %.1f dB R %.3f\n", dlid, n->patch, n->nreg, n->nreg ? n->reg[0].wave : 0,
             n->nreg ? n->reg[0].unity : 0, n->nreg ? n->reg[0].fine : 0, n->nreg ? n->reg[0].loop : 0,
             n->nreg ? n->reg[0].ls : 0, n->nreg ? n->reg[0].ll : 0, glob.attack, glob.decay, glob.sus_db,
             glob.release);
    instr_add(n);
    return 1;
}
static int dl_wave(const BYTE *b, DWORD size, DWORD dlid)
{
    static int logged;
    const BYTE *w = dl_part(b, size, 0, 0x1e), *d, *fx;
    WAVE *v;
    if (!w) return 0;
    fx = w + 0xc;                               /* DMUS_WAVE: ext, copyright, data idx, WAVEFORMATEX */
    if (!(d = dl_part(b, size, RD(w, 8), 4))) return 0;
    if (RW(fx, 0) != WAVE_FORMAT_PCM) { dlog("wave %lu: format %u not supported\n", dlid, RW(fx, 0)); return 0; }
    v = calloc(1, sizeof *v);
    v->chans = RW(fx, 2) ? RW(fx, 2) : 1;
    v->rate = RD(fx, 4);
    v->bits = RW(fx, 14);
    v->data = d + 4;
    v->frames = RD(d, 0) / (v->chans * v->bits / 8);
    if (v->data + RD(d, 0) > b + size) v->frames = (DWORD)(b + size - v->data) / (v->chans * v->bits / 8);
    if (logged++ < 6) dlog("wave %lu: %lu Hz, %d bit, %d ch, %lu frames\n", dlid, v->rate, v->bits, v->chans, v->frames);
    if (dlid >= nwaves) {
        DWORD nn = dlid + 1024;
        waves = realloc(waves, nn * sizeof *waves);
        memset(waves + nwaves, 0, (nn - nwaves) * sizeof *waves);
        nwaves = nn;
    }
    waves[dlid] = v;                            /* an older one stays allocated: a voice may still play it */
    return 1;
}

/* ---- voices ----------------------------------------------------------------------------------------- */
static float sq127(int v) { float f = v / 127.0f; return f * f; }
static double voice_step(const VOICE *v)
{
    const CHAN *c = &chans[v->ch];
    double cents = (v->key - (int)v->rg->unity) * 100.0 + v->rg->fine +
                   (c->bend - 8192) / 8192.0 * c->bend_range * 100.0;
    return pow(2.0, cents / 1200.0) * v->wv->rate / OUT_RATE;
}
static void note_off(int ch, int key)
{
    int i;
    for (i = 0; i < MAX_VOICES; i++) {
        VOICE *v = &voices[i];
        if (v->on && !v->released && v->ch == ch && v->key == key) {
            if (v->stage == 0) v->db = v->lin > 0.0000158f ? 20.0f * log10f(v->lin) : -96.0f;
            v->released = 1;
            v->stage = 3;
        }
    }
}
static void note_on(int ch, int key, int vel)
{
    static int missing;
    CHAN *c = &chans[ch];
    DWORD patch = c->patch | ((ch & 15) == 9 ? 0x80000000u : 0);   /* channel 10 of a group plays drum sets */
    INSTR *in = instr_find(patch);
    VOICE *v = NULL;
    const REGION *rg = NULL;
    int i;
    if (in)
        for (i = 0; i < in->nreg; i++)
            if (key >= in->reg[i].klo && key <= in->reg[i].khi && vel >= in->reg[i].vlo && vel <= in->reg[i].vhi) {
                rg = &in->reg[i];
                break;
            }
    if (!rg || rg->wave >= nwaves || !waves[rg->wave] || !waves[rg->wave]->frames) {
        if (missing++ < 10) dlog("note %d on pchannel %d: no instrument for patch %08lX\n", key, ch, patch);
        return;
    }
    for (i = 0; i < MAX_VOICES; i++) if (!voices[i].on) { v = &voices[i]; break; }
    if (!v) {                                   /* steal: the quietest released voice, else the oldest */
        float best = 2;
        for (i = 0; i < MAX_VOICES; i++)
            if (voices[i].released && voices[i].amp < best) { best = voices[i].amp; v = &voices[i]; }
        if (!v) {
            unsigned old = ~0u;
            for (i = 0; i < MAX_VOICES; i++) if (voices[i].age < old) { old = voices[i].age; v = &voices[i]; }
        }
    }
    memset(v, 0, sizeof *v);
    v->on = 1; v->ch = ch; v->key = key; v->rg = rg; v->wv = waves[rg->wave];
    v->vgain = sq127(vel) * rg->atten;
    v->age = ++voice_age;
    v->step = voice_step(v);
    if (rg->art.attack <= 0) { v->stage = 1; v->lin = 1; v->db = 0; v->amp = 0; }
}
static void chan_update(int ch)                 /* pitch changed: playing voices follow */
{
    int i;
    for (i = 0; i < MAX_VOICES; i++) if (voices[i].on && voices[i].ch == ch) voices[i].step = voice_step(&voices[i]);
}
static void midi(int ch, BYTE st, BYTE b1, BYTE b2)
{
    CHAN *c;
    int i;
    if (ch < 0 || ch >= NCH) return;
    c = &chans[ch];
    switch (st & 0xF0) {
    case 0x90: if (b2) { note_on(ch, b1 & 127, b2 & 127); break; } /* fall through: velocity 0 = off */
    case 0x80: note_off(ch, b1 & 127); break;
    case 0xC0: c->patch = (c->patch & 0xFFFF00) | (b1 & 127); break;
    case 0xE0: c->bend = (b1 & 127) | ((b2 & 127) << 7); chan_update(ch); break;
    case 0xB0:
        switch (b1) {
        case 0: c->patch = (c->patch & 0x00FFFF) | ((DWORD)(b2 & 127) << 16); break;
        case 32: c->patch = (c->patch & 0xFF00FF) | ((DWORD)(b2 & 127) << 8); break;
        case 7: c->vol = b2; break;
        case 10: c->pan = b2; break;
        case 11: c->expr = b2; break;
        case 91: c->rev = b2; break;
        case 101: c->rpn_msb = b2; break;
        case 100: c->rpn_lsb = b2; break;
        case 6: if (c->rpn_msb == 0 && c->rpn_lsb == 0) { c->bend_range = b2; chan_update(ch); } break;
        case 120: for (i = 0; i < MAX_VOICES; i++) if (voices[i].ch == ch) voices[i].on = 0; break;
        case 121: { DWORD p = c->patch; chan_reset(c); c->patch = p; chan_update(ch); break; }
        case 123: for (i = 0; i < MAX_VOICES; i++) if (voices[i].on && voices[i].ch == ch) note_off(ch, voices[i].key); break;
        }
        break;
    }
}

/* ---- reverb (WavesReverb stand-in: a small Freeverb) ------------------------------------------------ */
#define NCOMB 4
static const int comb_len[NCOMB] = {1116, 1188, 1277, 1356}, ap_len[2] = {556, 441};
static float *comb_buf[2][NCOMB], comb_filt[2][NCOMB], comb_g[NCOMB], *ap_buf[2][2];
static int comb_pos[2][NCOMB], comb_n[2][NCOMB], ap_pos[2][2], ap_n[2][2];
static float rvb_damp, rvb_wet;
static void rvb_setup(void)
{
    int s, i;
    for (s = 0; s < 2; s++) {
        for (i = 0; i < NCOMB; i++) {
            comb_n[s][i] = (comb_len[i] + s * 23) * OUT_RATE / 44100;
            if (!comb_buf[s][i]) comb_buf[s][i] = calloc(comb_n[s][i], sizeof(float));
        }
        for (i = 0; i < 2; i++) {
            ap_n[s][i] = (ap_len[i] + s * 23) * OUT_RATE / 44100;
            if (!ap_buf[s][i]) ap_buf[s][i] = calloc(ap_n[s][i], sizeof(float));
        }
    }
}
static void rvb_params(void)
{
    float t = rvb_par.time / 1000.0f;
    int i;
    if (t < 0.001f) t = 0.001f;
    for (i = 0; i < NCOMB; i++) comb_g[i] = (float)pow(10.0, -3.0 * comb_n[0][i] / (t * OUT_RATE));
    rvb_damp = 1.0f - rvb_par.hf;
    if (rvb_damp < 0) rvb_damp = 0;
    if (rvb_damp > 0.7f) rvb_damp = 0.7f;
    rvb_wet = rvb_par.mix <= -95 ? 0 : 0.12f * (float)pow(10.0, (rvb_par.mix + rvb_par.in_gain) / 20.0);
}
static void rvb_run(const float *in, float *out, int n)   /* mono in, adds stereo */
{
    int k, s, i;
    if (rvb_wet <= 0) return;
    for (k = 0; k < n; k++)
        for (s = 0; s < 2; s++) {
            float x = in[k], y = 0;
            for (i = 0; i < NCOMB; i++) {
                float *b = comb_buf[s][i], o = b[comb_pos[s][i]];
                comb_filt[s][i] = o * (1 - rvb_damp) + comb_filt[s][i] * rvb_damp;
                b[comb_pos[s][i]] = x + comb_filt[s][i] * comb_g[i];
                if (++comb_pos[s][i] >= comb_n[s][i]) comb_pos[s][i] = 0;
                y += o;
            }
            for (i = 0; i < 2; i++) {
                float *b = ap_buf[s][i], o = b[ap_pos[s][i]];
                b[ap_pos[s][i]] = y + o * 0.5f;
                if (++ap_pos[s][i] >= ap_n[s][i]) ap_pos[s][i] = 0;
                y = o - y;
            }
            out[k * 2 + s] += y * rvb_wet;
        }
}

/* ---- mixer ---------------------------------------------------------------------------------------- */
#define BLOCK 32
static float sample_at(const WAVE *w, DWORD i)
{
    const BYTE *p = w->data + (size_t)i * w->chans * (w->bits / 8);
    return w->bits == 16 ? *(const short *)p / 32768.0f : (*p - 128) / 128.0f;
}
static void env_step(VOICE *v, float dt)
{
    const ART *a = &v->rg->art;
    switch (v->stage) {
    case 0:
        v->lin += a->attack > 0 ? dt / a->attack : 1;
        if (v->lin >= 1) { v->lin = 1; v->stage = 1; v->db = 0; }
        v->amp = v->lin;
        return;
    case 1:
        v->db -= a->decay > 0 ? 96.0f * dt / a->decay : 96;
        if (v->db <= a->sus_db) { v->db = a->sus_db; v->stage = 2; }
        break;
    case 3:
        v->db -= a->release > 0 ? 96.0f * dt / a->release : 96;
        break;
    }
    v->amp = v->db <= -96 ? 0 : (float)pow(10.0, v->db / 20.0);
    if (v->stage == 3 && v->db <= -96) v->on = 0;
    if (v->stage == 2 && v->db <= -96) v->on = 0;   /* sustain at silence */
}
static void mix(float *out, int n)               /* out: n stereo frames, zeroed by the caller */
{
    static float rin[4096];
    int i, k0;
    memset(rin, 0, n * sizeof(float));
    for (i = 0; i < MAX_VOICES; i++) {
        VOICE *v = &voices[i];
        if (!v->on) continue;
        for (k0 = 0; k0 < n && v->on; k0 += BLOCK) {
            int k, m = n - k0 < BLOCK ? n - k0 : BLOCK;
            const CHAN *c = &chans[v->ch];
            float a0 = v->amp, a1, g, p, gl, gr, sl, sr, sv, da;
            const WAVE *w = v->wv;
            DWORD end = v->rg->loop ? v->rg->ls + v->rg->ll : w->frames;
            if (end > w->frames) end = w->frames;
            env_step(v, (float)m / OUT_RATE);
            a1 = v->on ? v->amp : 0;
            g = v->vgain * sq127(c->vol) * sq127(c->expr) * master * path_gain;
            p = c->pan <= 64 ? c->pan / 128.0f : 0.5f + (c->pan - 64) / 126.0f;
            gl = g * cosf(p * 1.5707963f); gr = g * sinf(p * 1.5707963f);
            sv = g * sq127(c->rev);
            da = (a1 - a0) / m;
            for (k = 0; k < m; k++) {
                DWORD ip = (DWORD)v->pos, nx = ip + 1;
                float fr = (float)(v->pos - ip), s, amp = a0 + da * k;
                if (nx >= end) nx = v->rg->loop ? v->rg->ls : ip;
                s = sample_at(w, ip) + (sample_at(w, nx) - sample_at(w, ip)) * fr;
                s *= amp;
                sl = s * gl; sr = s * gr;
                out[(k0 + k) * 2] += sl;
                out[(k0 + k) * 2 + 1] += sr;
                rin[k0 + k] += s * sv;
                v->pos += v->step;
                if (v->pos >= end) {
                    if (v->rg->loop && v->rg->ll) {
                        while (v->pos >= end) v->pos -= v->rg->ll;
                    } else { v->on = 0; break; }
                }
            }
        }
    }
    rvb_run(rin, out, n);
}

static LPDIRECTSOUND8 out_ds;
static LPDIRECTSOUNDBUFFER out_buf;
static HANDLE mix_thread;
static volatile LONG mix_stop;
#define BUF_FRAMES 16384
#define LAT_FRAMES (OUT_RATE * 30 / 1000)      /* written ahead of DirectSound's write cursor */
static DWORD WINAPI mix_main(LPVOID unused)
{
    static float f[2 * 4096];
    DWORD wpos = 0, play, write;                /* in frames */
    int started = 0, under = 0;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    while (!mix_stop) {
        DWORD ahead, fill, need, i;
        HRESULT hr = IDirectSoundBuffer_GetCurrentPosition(out_buf, &play, &write);
        if (hr == DSERR_BUFFERLOST) { IDirectSoundBuffer_Restore(out_buf); Sleep(20); continue; }
        if (FAILED(hr)) { Sleep(10); continue; }
        play /= 4; write /= 4;
        if (!started) { wpos = write; started = 1; }
        /* frames from play to our write position, and from play to DirectSound's write cursor */
        ahead = (wpos - play + BUF_FRAMES) % BUF_FRAMES;
        need = (write - play + BUF_FRAMES) % BUF_FRAMES;
        if (ahead < need || ahead > BUF_FRAMES / 2) {           /* fell behind: restart just past the cursor */
            if (under++ < 5) dlog("mixer: underrun (ahead %lu, cursor gap %lu)\n", ahead, need);
            wpos = write;
            ahead = need;
        }
        fill = need + LAT_FRAMES > ahead ? need + LAT_FRAMES - ahead : 0;
        if (fill > 4096) fill = 4096;
        if (fill >= 64) {
            void *p1, *p2;
            DWORD n1, n2;
            memset(f, 0, fill * 2 * sizeof(float));
            EnterCriticalSection(&cs);
            mix(f, fill);
            LeaveCriticalSection(&cs);
            if (SUCCEEDED(IDirectSoundBuffer_Lock(out_buf, wpos * 4, fill * 4, &p1, &n1, &p2, &n2, 0))) {
                short *d;
                for (i = 0; i < fill * 2; i++) {
                    float s = f[i] * 32767.0f;
                    short v = s > 32767 ? 32767 : s < -32768 ? -32768 : (short)s;
                    d = i * 2 < n1 ? (short *)p1 + i : (short *)p2 + (i - n1 / 2);
                    *d = v;
                }
                IDirectSoundBuffer_Unlock(out_buf, p1, n1, p2, n2);
            }
            wpos = (wpos + fill) % BUF_FRAMES;
        }
        Sleep(3);
    }
    return 0;
}
static int out_start(LPDIRECTSOUND8 ds)
{
    DSBUFFERDESC d;
    WAVEFORMATEX wf;
    void *p1, *p2;
    DWORD n1, n2;
    HRESULT hr;
    if (out_buf) return 1;
    memset(&wf, 0, sizeof wf);
    wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = OUT_RATE; wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4; wf.nAvgBytesPerSec = OUT_RATE * 4;
    memset(&d, 0, sizeof d);
    d.dwSize = sizeof d;
    d.dwFlags = DSBCAPS_GETCURRENTPOSITION2;
    d.dwBufferBytes = BUF_FRAMES * 4;
    d.lpwfxFormat = &wf;
    if (FAILED(hr = IDirectSound8_CreateSoundBuffer(ds, &d, &out_buf, NULL))) {
        dlog("output buffer failed (%08lX): no sound effects\n", hr);
        out_buf = NULL;
        return 0;
    }
    if (SUCCEEDED(IDirectSoundBuffer_Lock(out_buf, 0, 0, &p1, &n1, &p2, &n2, DSBLOCK_ENTIREBUFFER))) {
        memset(p1, 0, n1);
        IDirectSoundBuffer_Unlock(out_buf, p1, n1, p2, n2);
    }
    IDirectSound8_AddRef(ds);
    out_ds = ds;
    rvb_setup();
    rvb_params();
    IDirectSoundBuffer_Play(out_buf, 0, 0, DSBPLAY_LOOPING);
    mix_stop = 0;
    mix_thread = CreateThread(NULL, 0, mix_main, NULL, 0, NULL);
    dlog("output: %d Hz stereo stream on the game's DirectSound device, %d ms ahead\n", OUT_RATE,
         LAT_FRAMES * 1000 / OUT_RATE);
    return 1;
}
static void out_stop(void)
{
    if (mix_thread) {
        mix_stop = 1;
        WaitForSingleObject(mix_thread, 500);
        CloseHandle(mix_thread);
        mix_thread = NULL;
    }
    if (out_buf) { IDirectSoundBuffer_Stop(out_buf); IDirectSoundBuffer_Release(out_buf); out_buf = NULL; }
    if (out_ds) { IDirectSound8_Release(out_ds); out_ds = NULL; }
}

/* ---- objects ---------------------------------------------------------------------------------------- */
static void *vt_loader[15], *vt_perf[53], *vt_graph[7], *vt_path[7], *vt_port[26], *vt_pdl[9], *vt_dlbuf[4],
            *vt_listener[18], *vt_reverb[5];
static OBJ o_loader = {vt_loader, 1}, o_perf = {vt_perf, 1}, o_graph = {vt_graph, 1}, o_path = {vt_path, 1},
           o_port = {vt_port, 1}, o_pdl = {vt_pdl, 1}, o_listener = {vt_listener, 1}, o_reverb = {vt_reverb, 1};

static HRESULT WINAPI simple_QI(OBJ *o, REFIID r, void **pp)
{
    *pp = o;
    o_AddRef(o);
    return S_OK;
}
static HRESULT WINAPI ok0(void *t) { return S_OK; }
static HRESULT WINAPI ok1(void *t, DWORD a) { return S_OK; }
static HRESULT WINAPI ok2(void *t, DWORD a, DWORD b) { return S_OK; }
static HRESULT WINAPI ok3(void *t, DWORD a, DWORD b, DWORD c) { return S_OK; }
static HRESULT WINAPI ok4(void *t, DWORD a, DWORD b, DWORD c, DWORD d) { return S_OK; }

/* performance */
static HRESULT WINAPI perf_QI(OBJ *o, REFIID r, void **pp)
{
    if (IsEqualGUID(r, &X_IID_DMGraph)) { *pp = &o_graph; o_AddRef(&o_graph); return S_OK; }
    *pp = o;
    o_AddRef(o);
    return S_OK;
}
static HRESULT WINAPI perf_InitAudio(OBJ *o, void **dm, LPDIRECTSOUND8 *ds, HWND w, DWORD type, DWORD nch, DWORD flags,
                                     void *params)
{
    LPDIRECTSOUND8 d = ds ? *ds : NULL;
    dlog("InitAudio: path type %lu, %lu pchannels, flags %lX, DirectSound %p\n", type, nch, flags, d);
    if (dm) *dm = NULL;
    if (!d) {
        HRESULT (WINAPI *create)(LPCGUID, LPDIRECTSOUND8 *, LPUNKNOWN);
        HMODULE m = LoadLibraryA("dsound.dll");
        create = m ? (void *)GetProcAddress(m, "DirectSoundCreate8") : NULL;
        if (!create || FAILED(create(NULL, &d, NULL))) { dlog("no DirectSound device\n"); return E_FAIL; }
        IDirectSound8_SetCooperativeLevel(d, w ? w : GetDesktopWindow(), DSSCL_PRIORITY);
        if (ds) { *ds = d; IDirectSound8_AddRef(d); }
    }
    EnterCriticalSection(&cs);
    synth_reset();
    LeaveCriticalSection(&cs);
    out_start(d);
    return S_OK;
}
static HRESULT WINAPI perf_Init(OBJ *o, void **dm, LPDIRECTSOUND8 ds, HWND w)
{
    LPDIRECTSOUND8 d = ds;
    return perf_InitAudio(o, dm, &d, w, 0, 0, 0, NULL);
}
static HRESULT WINAPI perf_AllocPMsg(OBJ *o, ULONG cb, BYTE **pp)
{
    if (!pp || cb < 0x38) return E_INVALIDARG;
    if (!(*pp = calloc(1, cb))) return E_OUTOFMEMORY;
    *(DWORD *)*pp = cb;
    return S_OK;
}
static HRESULT WINAPI perf_FreePMsg(OBJ *o, BYTE *p) { free(p); return S_OK; }
static HRESULT WINAPI perf_SendPMsg(OBJ *o, BYTE *p)
{
    static int logged, types;
    DWORD type, ch;
    if (!p) return E_POINTER;
    type = RD(p, 0x28);
    ch = RD(p, 0x18);
    EnterCriticalSection(&cs);
    if (type == 0) {                            /* DMUS_PMSGT_MIDI */
        if ((p[0x38] & 0xF0) != 0xB0 && logged++ < 40) dlog("midi pch %lu: %02X %02X %02X\n", ch, p[0x38], p[0x39], p[0x3a]);
        midi((int)ch, p[0x38], p[0x39], p[0x3a]);
    } else if (type == 7) {                     /* DMUS_PMSGT_PATCH: instrument, MSB, LSB */
        if (ch < NCH) chans[ch].patch = ((DWORD)(p[0x39] & 127) << 16) | ((DWORD)(p[0x3a] & 127) << 8) | (p[0x38] & 127);
        if (logged++ < 40) dlog("patch pch %lu: %06lX\n", ch, ch < NCH ? chans[ch].patch : 0);
    } else if (!(types & (1 << (type & 31)))) {
        types |= 1 << (type & 31);
        dlog("PMsg type %lu ignored\n", type);
    }
    LeaveCriticalSection(&cs);
    free(p);
    return S_OK;
}
static HRESULT WINAPI perf_PChannelInfo(OBJ *o, DWORD pch, OBJ **port, DWORD *group, DWORD *mch)
{
    if (port) { *port = &o_port; o_AddRef(&o_port); }
    if (group) *group = 1 + pch / 16;
    if (mch) *mch = pch % 16;
    return S_OK;
}
static HRESULT WINAPI perf_GetDefaultAudioPath(OBJ *o, OBJ **pp) { *pp = &o_path; o_AddRef(&o_path); return S_OK; }
static HRESULT WINAPI perf_CreateStandardAudioPath(OBJ *o, DWORD t, DWORD n, BOOL a, OBJ **pp)
{
    *pp = &o_path; o_AddRef(&o_path); return S_OK;
}
static HRESULT WINAPI perf_Stop(OBJ *o, void *seg, void *st, DWORD mt, DWORD fl)
{
    if (!seg && !st) {
        int i;
        EnterCriticalSection(&cs);
        for (i = 0; i < MAX_VOICES; i++) if (voices[i].on) note_off(voices[i].ch, voices[i].key);
        LeaveCriticalSection(&cs);
    }
    return S_OK;
}
static HRESULT WINAPI perf_CloseDown(OBJ *o) { dlog("CloseDown\n"); out_stop(); return S_OK; }
static HRESULT WINAPI perf_GetTime(OBJ *o, LONGLONG *rt, LONG *mt)
{
    if (rt) *rt = (LONGLONG)timeGetTime() * 10000;
    if (mt) *mt = 0;
    return S_OK;
}
static HRESULT WINAPI perf_GetLatency(OBJ *o, LONGLONG *rt) { return perf_GetTime(o, rt, NULL); }

/* audio path */
static HRESULT WINAPI path_GetObjectInPath(OBJ *o, DWORD pch, DWORD stage, DWORD buf, REFGUID obj, DWORD idx,
                                          REFIID iid, void **pp)
{
    if (IsEqualGUID(iid, &X_IID_DS3DListener)) { *pp = &o_listener; o_AddRef(&o_listener); return S_OK; }
    if (IsEqualGUID(iid, &X_IID_WavesReverb8)) { *pp = &o_reverb; o_AddRef(&o_reverb); return S_OK; }
    dlog("GetObjectInPath stage %lX: interface not offered\n", stage);
    *pp = NULL;
    return E_NOINTERFACE;
}
static HRESULT WINAPI path_SetVolume(OBJ *o, LONG vol, DWORD dur)
{
    path_gain = vol <= -9600 ? 0 : (float)pow(10.0, vol / 2000.0);
    return S_OK;
}
static HRESULT WINAPI path_ConvertPChannel(OBJ *o, DWORD in, DWORD *out) { *out = in; return S_OK; }

/* port */
static HRESULT WINAPI port_QI(OBJ *o, REFIID r, void **pp)
{
    if (IsEqualGUID(r, &X_IID_DMPortDownload)) { *pp = &o_pdl; o_AddRef(&o_pdl); return S_OK; }
    *pp = o;
    o_AddRef(o);
    return S_OK;
}
static HRESULT WINAPI port_GetCaps(OBJ *o, BYTE *c)
{
    static const WCHAR name[] = L"Microsoft Synthesizer";
    DWORD sz = c ? *(DWORD *)c : 0;
    if (sz < 0x34) return E_INVALIDARG;
    memset(c + 4, 0, sz - 4);
    *(DWORD *)(c + 0x04) = 0x1 | 0x8 | 0x20;   /* DLS, software synth, shared */
    *(DWORD *)(c + 0x18) = 1;                   /* output class */
    *(DWORD *)(c + 0x1c) = 1;                   /* user mode synth */
    *(DWORD *)(c + 0x20) = 0xFFFFFFFF;          /* system memory */
    *(DWORD *)(c + 0x24) = 1000;                /* channel groups */
    *(DWORD *)(c + 0x28) = MAX_VOICES;
    *(DWORD *)(c + 0x2c) = 2;
    if (sz >= 0x34 + sizeof name) memcpy(c + 0x34, name, sizeof name);
    return S_OK;
}

/* download buffers */
typedef struct { void **vt; LONG ref; BYTE *mem; DWORD size, dlid; int loaded; } DLBUF;
static HRESULT WINAPI dlbuf_QI(DLBUF *o, REFIID r, void **pp) { *pp = o; InterlockedIncrement(&o->ref); return S_OK; }
static ULONG WINAPI dlbuf_AddRef(DLBUF *o) { return InterlockedIncrement(&o->ref); }
static ULONG WINAPI dlbuf_Release(DLBUF *o)
{
    LONG r = InterlockedDecrement(&o->ref);
    if (r <= 0 && !o->loaded) { free(o->mem); free(o); return 0; }
    return r > 0 ? r : 0;
}
static HRESULT WINAPI dlbuf_GetBuffer(DLBUF *o, void **pp, DWORD *size)
{
    if (pp) *pp = o->mem;
    if (size) *size = o->size;
    return S_OK;
}
static HRESULT WINAPI pdl_AllocateBuffer(OBJ *o, DWORD size, DLBUF **pp)
{
    DLBUF *b;
    if (!pp || !size) return E_INVALIDARG;
    b = calloc(1, sizeof *b);
    b->vt = vt_dlbuf; b->ref = 1; b->size = size;
    if (!(b->mem = calloc(1, size))) { free(b); return E_OUTOFMEMORY; }
    *pp = b;
    return S_OK;
}
static HRESULT WINAPI pdl_GetDLId(OBJ *o, DWORD *start, DWORD count)
{
    EnterCriticalSection(&cs);
    *start = next_dlid;
    next_dlid += count;
    LeaveCriticalSection(&cs);
    return S_OK;
}
static HRESULT WINAPI pdl_GetAppend(OBJ *o, DWORD *app) { *app = 0; return S_OK; }
static HRESULT WINAPI pdl_GetBuffer(OBJ *o, DWORD dlid, void **pp) { *pp = NULL; return E_NOTIMPL; }
static HRESULT WINAPI pdl_Download(OBJ *o, DLBUF *b)
{
    static int counts[8];
    DWORD type, dlid;
    int ok = 0;
    if (!b || b->size < 16 || 16 + RD(b->mem, 8) * 4 > b->size) return E_INVALIDARG;
    type = RD(b->mem, 0);
    dlid = RD(b->mem, 4);
    EnterCriticalSection(&cs);
    if (type == 1 || type == 3) ok = dl_instrument(b->mem, b->size, dlid);
    else if (type == 2) ok = dl_wave(b->mem, b->size, dlid);
    LeaveCriticalSection(&cs);
    if (!ok) { dlog("download %lu type %lu not taken\n", dlid, type); return E_FAIL; }
    if (!b->loaded) { b->loaded = 1; InterlockedIncrement(&b->ref); }   /* the wave data stays in the buffer */
    b->dlid = dlid;
    if (type < 8 && (++counts[type] & 1023) == 0) dlog("%d downloads of type %lu\n", counts[type], type);
    return S_OK;
}
static HRESULT WINAPI pdl_Unload(OBJ *o, DLBUF *b)
{
    return S_OK;                                /* kept: a playing voice may still read it */
}

/* listener / reverb */
static HRESULT WINAPI lis_GetAllParameters(OBJ *o, BYTE *p)
{
    DWORD sz = *(DWORD *)p;
    if (sz < 0x40) return E_INVALIDARG;
    memset(p + 4, 0, sz - 4);
    ((float *)p)[9] = 1.0f;                     /* front z */
    ((float *)p)[11] = 1.0f;                    /* top y */
    ((float *)p)[13] = 1.0f; ((float *)p)[14] = 1.0f; ((float *)p)[15] = 1.0f;   /* distance, rolloff, doppler */
    return S_OK;
}
static HRESULT WINAPI rvb_Set(OBJ *o, const float *p)
{
    EnterCriticalSection(&cs);
    rvb_par.in_gain = p[0]; rvb_par.mix = p[1]; rvb_par.time = p[2]; rvb_par.hf = p[3];
    if (out_buf) rvb_params();
    LeaveCriticalSection(&cs);
    dlog("reverb: in %.1f dB, mix %.1f dB, time %.0f ms, HF ratio %.3f\n", p[0], p[1], p[2], p[3]);
    return S_OK;
}
static HRESULT WINAPI rvb_Get(OBJ *o, float *p)
{
    p[0] = rvb_par.in_gain; p[1] = rvb_par.mix; p[2] = rvb_par.time; p[3] = rvb_par.hf;
    return S_OK;
}

static void vt_setup(void)
{
    static const BYTE n_loader[15] = {2, 0, 0, 3, 1, 3, 3, 1, 1, 1, 2, 3, 0, 1, 4};
    static const BYTE n_perf[53] = {2, 0, 0, 3, 5, 4, 2, 1, 1, 1, 1, 1, 2, 3, 2, 2, 2, 1, 1, 1, 3, 1, 1, 1, 1, 1, 3,
                                    4, 4, 8, 2, 6, 5, 3, 3, 1, 1, 2, 0, 4, 5, 5, 6, 6, 7, 9, 4, 2, 3, 4, 1, 1, 7};
    static const BYTE n_graph[7] = {2, 0, 0, 1, 4, 2, 1};
    static const BYTE n_path[7] = {2, 0, 0, 7, 1, 2, 2};
    static const BYTE n_port[26] = {2, 0, 0, 1, 1, 1, 4, 1, 1, 1, 0, 1, 7, 1, 1, 1, 3, 3, 2, 3, 4, 1, 10, 4, 1, 1};
    static const BYTE n_pdl[9] = {2, 0, 0, 2, 2, 2, 1, 1, 1};
    static const BYTE n_dlbuf[4] = {2, 0, 0, 2};
    static const BYTE n_listener[18] = {2, 0, 0, 1, 1, 1, 2, 1, 1, 1, 2, 2, 2, 7, 4, 2, 4, 0};
    static const BYTE n_reverb[5] = {2, 0, 0, 1, 1};
    void **all[] = {vt_loader, vt_perf, vt_graph, vt_path, vt_port, vt_pdl, vt_listener, vt_reverb};
    int i;
    vt_fill(vt_loader, n_loader, 15);
    vt_fill(vt_perf, n_perf, 53);
    vt_fill(vt_graph, n_graph, 7);
    vt_fill(vt_path, n_path, 7);
    vt_fill(vt_port, n_port, 26);
    vt_fill(vt_pdl, n_pdl, 9);
    vt_fill(vt_dlbuf, n_dlbuf, 4);
    vt_fill(vt_listener, n_listener, 18);
    vt_fill(vt_reverb, n_reverb, 5);
    for (i = 0; i < 8; i++) { all[i][0] = simple_QI; all[i][1] = o_AddRef; all[i][2] = o_Release; }
    vt_dlbuf[0] = dlbuf_QI; vt_dlbuf[1] = dlbuf_AddRef; vt_dlbuf[2] = dlbuf_Release; vt_dlbuf[3] = dlbuf_GetBuffer;
    /* performance (IDirectMusicPerformance8 slots) */
    vt_perf[0] = perf_QI;
    vt_perf[3] = perf_Init;
    vt_perf[5] = perf_Stop;
    vt_perf[7] = ok1; vt_perf[9] = ok1;         /* SetPrepareTime, SetBumperLength */
    vt_perf[11] = perf_SendPMsg;
    vt_perf[15] = perf_GetTime;
    vt_perf[16] = perf_AllocPMsg;
    vt_perf[17] = perf_FreePMsg;
    vt_perf[22] = ok1; vt_perf[23] = ok1;       /* Add / RemoveNotificationType */
    vt_perf[24] = ok1; vt_perf[25] = ok1;       /* Add / RemovePort */
    vt_perf[26] = ok3; vt_perf[27] = ok4;       /* AssignPChannelBlock / AssignPChannel */
    vt_perf[28] = perf_PChannelInfo;
    vt_perf[35] = perf_GetLatency; vt_perf[36] = perf_GetLatency;
    vt_perf[37] = ok2;                          /* AdjustTime */
    vt_perf[38] = perf_CloseDown;
    vt_perf[44] = perf_InitAudio;
    vt_perf[49] = perf_CreateStandardAudioPath;
    vt_perf[50] = ok1;                          /* SetDefaultAudioPath */
    vt_perf[51] = perf_GetDefaultAudioPath;
    vt_graph[3] = ok1;                          /* StampPMsg */
    vt_path[3] = path_GetObjectInPath;
    vt_path[4] = ok1;                           /* Activate */
    vt_path[5] = path_SetVolume;
    vt_path[6] = path_ConvertPChannel;
    vt_port[0] = port_QI;
    vt_port[10] = ok0;                          /* Compact */
    vt_port[11] = port_GetCaps;
    vt_port[13] = ok1;                          /* SetNumChannelGroups */
    vt_port[15] = ok1;                          /* Activate */
    vt_pdl[3] = pdl_GetBuffer;
    vt_pdl[4] = pdl_AllocateBuffer;
    vt_pdl[5] = pdl_GetDLId;
    vt_pdl[6] = pdl_GetAppend;
    vt_pdl[7] = pdl_Download;
    vt_pdl[8] = pdl_Unload;
    vt_listener[3] = lis_GetAllParameters;
    vt_listener[17] = ok0;                      /* CommitDeferredSettings */
    vt_reverb[3] = rvb_Set;
    vt_reverb[4] = rvb_Get;
}

/* ---- CoCreateInstance hook ---------------------------------------------------------------------------- */
static HRESULT (WINAPI *real_CoCreateInstance)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
/* ---- sound pause (NikoLiberty4 2026-12-24): the freeze (F9 / L3 + R3) stops the sound too --------------------------------
 * The game's DirectSound device (CoCreateInstance) gets a CreateSoundBuffer hook, the buffers' shared method table hooks for
 * Play / Stop / GetStatus / Release. snd_pause(1) stops every playing buffer where it is, snd_pause(0) plays them on from
 * there. Meanwhile a stopped buffer still reports "playing", so the streaming code neither restarts nor refills it. */
static const GUID X_CLSID_DS8 = {0x3901cc3f, 0x84b5, 0x4fa4, {0xba, 0x35, 0xaa, 0x81, 0x72, 0xb8, 0xa0, 0x9b}};
#define SB_MAX 256
static struct { IDirectSoundBuffer *b; DWORD prio, flags; int held; } sb[SB_MAX];
static int sb_n, sb_paused;
static CRITICAL_SECTION sb_cs;
static HRESULT (WINAPI *o_sbPlay)(IDirectSoundBuffer *, DWORD, DWORD, DWORD);
static HRESULT (WINAPI *o_sbStop)(IDirectSoundBuffer *);
static HRESULT (WINAPI *o_sbStatus)(IDirectSoundBuffer *, DWORD *);
static ULONG (WINAPI *o_sbRelease)(IDirectSoundBuffer *);
static HRESULT (WINAPI *o_dsCreate)(IDirectSound8 *, LPCDSBUFFERDESC, LPDIRECTSOUNDBUFFER *, LPUNKNOWN);
static int sb_find(IDirectSoundBuffer *b)
{
    int i;
    for (i = 0; i < sb_n; i++) if (sb[i].b == b) return i;
    return -1;
}
static HRESULT WINAPI h_sbPlay(IDirectSoundBuffer *b, DWORD r, DWORD prio, DWORD flags)
{
    HRESULT hr = DS_OK;
    int i;
    EnterCriticalSection(&sb_cs);
    if ((i = sb_find(b)) < 0 && sb_n < SB_MAX) { i = sb_n++; sb[i].b = b; sb[i].held = 0; }
    if (i >= 0) { sb[i].prio = prio; sb[i].flags = flags; }
    if (sb_paused && i >= 0) sb[i].held = 1;        /* starts when the pause ends */
    else hr = o_sbPlay(b, r, prio, flags);
    LeaveCriticalSection(&sb_cs);
    return hr;
}
static HRESULT WINAPI h_sbStop(IDirectSoundBuffer *b)
{
    HRESULT hr;
    int i;
    EnterCriticalSection(&sb_cs);
    if ((i = sb_find(b)) >= 0) sb[i].held = 0;
    hr = o_sbStop(b);
    LeaveCriticalSection(&sb_cs);
    return hr;
}
static HRESULT WINAPI h_sbStatus(IDirectSoundBuffer *b, DWORD *st)
{
    HRESULT hr;
    int i;
    EnterCriticalSection(&sb_cs);
    hr = o_sbStatus(b, st);
    if (SUCCEEDED(hr) && st && (i = sb_find(b)) >= 0 && sb[i].held)
        *st |= DSBSTATUS_PLAYING | (sb[i].flags & DSBPLAY_LOOPING ? DSBSTATUS_LOOPING : 0);
    LeaveCriticalSection(&sb_cs);
    return hr;
}
static ULONG WINAPI h_sbRelease(IDirectSoundBuffer *b)
{
    ULONG n;
    int i;
    EnterCriticalSection(&sb_cs);
    n = o_sbRelease(b);
    if (!n && (i = sb_find(b)) >= 0) sb[i] = sb[--sb_n];
    LeaveCriticalSection(&sb_cs);
    return n;
}
static void vt_set(void **vt, int i, void *h, void *o)
{
    DWORD old;
    *(void **)o = vt[i];
    VirtualProtect(vt + i, 4, PAGE_READWRITE, &old);
    vt[i] = h;
    VirtualProtect(vt + i, 4, old, &old);
}
static HRESULT WINAPI h_dsCreate(IDirectSound8 *d, LPCDSBUFFERDESC de, LPDIRECTSOUNDBUFFER *pb, LPUNKNOWN u)
{
    HRESULT hr = o_dsCreate(d, de, pb, u);
    if (SUCCEEDED(hr) && pb && *pb && de && !(de->dwFlags & DSBCAPS_PRIMARYBUFFER)) {
        EnterCriticalSection(&sb_cs);
        if (!o_sbPlay) {                            /* the first sound buffer: all share its method table */
            void **vt = *(void ***)*pb;
            vt_set(vt, 9, h_sbStatus, &o_sbStatus);
            vt_set(vt, 18, h_sbStop, &o_sbStop);
            vt_set(vt, 2, h_sbRelease, &o_sbRelease);
            vt_set(vt, 12, h_sbPlay, &o_sbPlay);
            dlog("pause: sound buffers hooked\n");
        }
        LeaveCriticalSection(&sb_cs);
    }
    return hr;
}
static void ds_hook(void *ds)
{
    void **vt = *(void ***)ds;
    if (!o_dsCreate) vt_set(vt, 3, h_dsCreate, &o_dsCreate);
}
void __cdecl snd_pause(int on)                      /* called by the core (WS6_STATE snd_pause) */
{
    int i, n = 0;
    if (!o_sbPlay || !on == !sb_paused) return;
    EnterCriticalSection(&sb_cs);
    for (i = 0; i < sb_n; i++) {
        DWORD st = 0;
        if (on) {
            sb[i].held = SUCCEEDED(o_sbStatus(sb[i].b, &st)) && (st & DSBSTATUS_PLAYING);
            if (sb[i].held) { o_sbStop(sb[i].b); n++; }
        } else if (sb[i].held) { sb[i].held = 0; o_sbPlay(sb[i].b, 0, sb[i].prio, sb[i].flags); n++; }
    }
    sb_paused = on != 0;
    LeaveCriticalSection(&sb_cs);
    dlog("pause %s: %d of %d buffers\n", on ? "on" : "off", n, sb_n);
}
static int dm_on;                       /* the built-in engine takes DirectMusic's place */
static HRESULT WINAPI my_CoCreateInstance(REFCLSID c, LPUNKNOWN outer, DWORD ctx, REFIID iid, LPVOID *pp)
{
    if (IsEqualGUID(c, &X_CLSID_DS8)) {
        HRESULT hr = real_CoCreateInstance(c, outer, ctx, iid, pp);
        if (SUCCEEDED(hr) && pp && *pp) ds_hook(*pp);
        return hr;
    }
    if (dm_on && IsEqualGUID(c, &X_CLSID_DMPerformance)) {
        dlog("DirectMusic performance: built-in engine\n");
        *pp = &o_perf; o_AddRef(&o_perf);
        return S_OK;
    }
    if (dm_on && IsEqualGUID(c, &X_CLSID_DMLoader)) { *pp = &o_loader; o_AddRef(&o_loader); return S_OK; }
    return real_CoCreateInstance(c, outer, ctx, iid, pp);
}
/* the exe's import slot for ole32!CoCreateInstance, found through its import table */
static void **iat_slot(const char *dll, const char *fn)
{
    BYTE *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY *dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *id;
    if (!dd->VirtualAddress) return NULL;
    for (id = (IMAGE_IMPORT_DESCRIPTOR *)(base + dd->VirtualAddress); id->Name; id++) {
        IMAGE_THUNK_DATA *on, *ft;
        if (lstrcmpiA((char *)(base + id->Name), dll)) continue;
        on = (IMAGE_THUNK_DATA *)(base + (id->OriginalFirstThunk ? id->OriginalFirstThunk : id->FirstThunk));
        ft = (IMAGE_THUNK_DATA *)(base + id->FirstThunk);
        for (; on->u1.AddressOfData; on++, ft++)
            if (!(on->u1.Ordinal & IMAGE_ORDINAL_FLAG) &&
                !strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(base + on->u1.AddressOfData))->Name, fn))
                return (void **)&ft->u1.Function;
    }
    return NULL;
}
static int under_wine(const char **ver)
{
    HMODULE nt = GetModuleHandleA("ntdll.dll");
    const char *(CDECL *wgv)(void) = nt ? (void *)GetProcAddress(nt, "wine_get_version") : NULL;
    *ver = wgv ? wgv() : NULL;
    return wgv != NULL;
}
/* Commentary and music wake-ups (2026-12-24). The game's ADX library has a 60 Hz timer (0x451840) that wakes two threads
   (0x451080 decoding, 0x4510F0 files) with PulseEvent. Under Wine's msync a pulse is often missed by a waiting thread: 25 of
   60 a second arrived in a match, and the commentary ran out of data and repeated old pieces. Under Wine each
   thread gets an event of its own that stays set until the thread has seen it. Native Windows keeps the game's code. */
#define ADX_EVENT (*(HANDLE *)0x03B796B8)
static HANDLE adx_ev[2];
static BOOL (WINAPI *real_PulseEvent)(HANDLE);
static BOOL WINAPI my_PulseEvent(HANDLE h)
{
    if (!h || h != ADX_EVENT) return real_PulseEvent(h);
    SetEvent(adx_ev[0]);
    return SetEvent(adx_ev[1]);
}
/* takes the place of 0x451820, which only these two threads call; the return address tells them apart */
static void WINAPI adx_wait(void)
{
    int i = (DWORD)__builtin_return_address(0) == 0x004510FE;
    if (ADX_EVENT) WaitForSingleObject(adx_ev[i], INFINITE);
}
static void adx_wake_install(void)
{
    static const BYTE w[6] = { 0xFF, 0x25, 0x5C, 0x8C, 0x46, 0x04 };       /* 451820: jmp [4468C5C] */
    static const BYTE c1[5] = { 0xE8, 0x8B, 0x07, 0x00, 0x00 };            /* 451090: call 451820 */
    static const BYTE c2[5] = { 0xE8, 0x22, 0x07, 0x00, 0x00 };            /* 4510F9: call 451820 */
    static const BYTE p[6] = { 0xFF, 0x15, 0xD4, 0xD1, 0xB7, 0x00 };       /* 451A4E: call [PulseEvent] */
    BYTE *f = (BYTE *)0x00451820;
    void **slot = iat_slot("kernel32.dll", "PulseEvent");
    DWORD old;
    if (slot != (void **)0x00B7D1D4 || !*slot || memcmp(f, w, 6) || memcmp((void *)0x00451090, c1, 5) ||
        memcmp((void *)0x004510F9, c2, 5) || memcmp((void *)0x00451A4E, p, 6)) {
        dlog("stream wake-ups: other game code, left alone\n");
        return;
    }
    adx_ev[0] = CreateEventA(NULL, FALSE, FALSE, NULL);
    adx_ev[1] = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (!adx_ev[0] || !adx_ev[1] || !VirtualProtect(f, 6, PAGE_EXECUTE_READWRITE, &old)) return;
    f[0] = 0xE9;
    *(DWORD *)(f + 1) = (DWORD)adx_wait - 0x00451825;
    f[5] = 0x90;
    VirtualProtect(f, 6, old, &old);
    FlushInstructionCache(GetCurrentProcess(), f, 6);
    real_PulseEvent = *slot;
    VirtualProtect(slot, 4, PAGE_READWRITE, &old);
    *slot = (void *)my_PulseEvent;
    VirtualProtect(slot, 4, old, &old);
    dlog("stream wake-ups: one event per thread\n");
}
void dmx_install(const char *dir)
{
    char v[32];
    const char *wv;
    int wine = under_wine(&wv), on, vol;
    void **slot;
    DWORD old;
    snprintf(dmx_ini, MAX_PATH, "%swidescreen6.ini", dir);
    GetPrivateProfileStringA("Sound", "Effects", "Auto", v, sizeof v, dmx_ini);
    on = !lstrcmpiA(v, "BuiltIn") ? 1 : !lstrcmpiA(v, "DirectMusic") ? 0 : wine;
    vol = GetPrivateProfileIntA("Sound", "EffectsVolume", 100, dmx_ini);
    if (vol < 0) vol = 0;
    if (vol > 400) vol = 400;
    master = vol / 100.0f;
    dlog("Effects = %s%s%s: %s\n", v, wine ? ", running under Wine " : "", wine && wv ? wv : "",
         on ? "built-in engine" : "the system's DirectMusic");
    if (wine) adx_wake_install();
    if (!(slot = iat_slot("ole32.dll", "CoCreateInstance")) || !*slot) { dlog("CoCreateInstance import not found\n"); return; }
    InitializeCriticalSection(&sb_cs);
    if (on) {
        InitializeCriticalSection(&cs);
        vt_setup();
        dm_on = 1;
    }
    real_CoCreateInstance = *slot;
    VirtualProtect(slot, 4, PAGE_READWRITE, &old);
    *slot = (void *)my_CoCreateInstance;
    VirtualProtect(slot, 4, old, &old);
}
