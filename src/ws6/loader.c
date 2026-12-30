/* PES6 PC widescreen - loader (see ws6api.h). Built twice (build.sh):
 *   d3d8.dll          standalone: next to PES6.exe, forwards to the system d3d8.dll
 *   widescreen6.dll   kitserver 6 module (kitserver\, listed in kload.cfg)
 * Loads widescreen6_core.dll from its own folder, once. With [Debug] LiveReload = 1 (for development) it runs from a
 * copy in %TEMP% instead, so the file can be replaced while the game runs, and is reloaded when the file changes:
 * checked on Present, on the game's main thread between frames. Off by default (NikoLiberty4 2026-12-28): any program
 * may write to %TEMP%, and could swap the copy before it is loaded, into a game that may run as administrator. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d8.h>
#include <stdio.h>
#include <share.h>
#include "ws6api.h"

void dmx_install(const char *dir);           /* dmx.c: built-in sound effects engine */
void __cdecl snd_pause(int on);              /* dmx.c: stops / resumes all sound */

typedef IDirect3D8 *(WINAPI *PFN_Create8)(UINT);
static PFN_Create8 real_create;
static WS6_LOADER L = {WS6_API_VERSION};
void *g_o[M_COUNT], *g_h[M_COUNT];            /* used by the thunks (asm symbols _g_o / _g_h) */
static HMODULE core_dll;
static PFN_WS6_SHUTDOWN core_shutdown;
static char core_path[MAX_PATH], core_copy[MAX_PATH];
static FILETIME core_time;
static int core_gen;
static int live_reload;                       /* [Debug] LiveReload, read once at game start */

/* [Debug] Log 0 keeps this quiet too (NikoLiberty4 2026-12-27); llog_must: a core that is missing or does not load is always
 * written, or nobody could tell why the patch does nothing */
static int llog_must;
static void llog(const char *fmt, ...)
{
    char path[MAX_PATH], *s;
    FILE *f;
    va_list ap;
    snprintf(path, MAX_PATH, "%swidescreen6.ini", L.dir);
    if (!llog_must && !GetPrivateProfileIntA("Debug", "Log", 0, path)) return;
    GetModuleFileNameA(NULL, path, MAX_PATH);
    s = strrchr(path, '\\');
    strcpy(s ? s + 1 : path, "widescreen6.log");
    if (!(f = _fsopen(path, "a", _SH_DENYNO))) return;
    va_start(ap, fmt);
    fputs("LOADER: ", f);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fclose(f);
}

/* ---- core load / reload ------------------------------------------------------------------------- */
static int core_file_time(FILETIME *t)
{
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (!GetFileAttributesExA(core_path, GetFileExInfoStandard, &fa) || !fa.nFileSizeLow) return 0;
    *t = fa.ftLastWriteTime;
    return 1;
}
static void core_unload(void)
{
    if (!core_dll) return;
    if (core_shutdown) core_shutdown();
    memset(g_h, 0, sizeof g_h);
    L.on_aspect = NULL;
    FreeLibrary(core_dll);
    core_dll = NULL;
    core_shutdown = NULL;
    if (core_copy[0]) DeleteFileA(core_copy);       /* only ever the copy in %TEMP% */
    core_copy[0] = 0;
}
static void core_load(void)
{
    char tmp[MAX_PATH];
    const char *from = core_path;
    PFN_WS6_INIT init;
    FILETIME t;
    if (!core_file_time(&t)) { llog_must = 1; llog("%s not found\n", core_path); llog_must = 0; return; }
    core_unload();
    ++core_gen;
    if (live_reload) {
        GetTempPathA(MAX_PATH, tmp);
        snprintf(core_copy, MAX_PATH, "%swidescreen6_core_%lu_%d.dll", tmp, GetCurrentProcessId(), core_gen);
        if (!CopyFileA(core_path, core_copy, FALSE)) { llog_must = 1; llog("copy to %s failed (%lu)\n", core_copy, GetLastError()); llog_must = 0; return; }
        from = core_copy;
    }
    if (!(core_dll = LoadLibraryA(from))) { llog_must = 1; llog("load %s failed (%lu)\n", from, GetLastError()); llog_must = 0; return; }
    init = (PFN_WS6_INIT)GetProcAddress(core_dll, "ws6_init");
    core_shutdown = (PFN_WS6_SHUTDOWN)GetProcAddress(core_dll, "ws6_shutdown");
    core_time = t;
    if (L.state) L.state->snd_pause = (DWORD)snd_pause;
    if (!init || !init(&L)) {
        llog_must = 1; llog("core %d: ws6_init missing or failed\n", core_gen); llog_must = 0;
        FreeLibrary(core_dll);
        core_dll = NULL;
        return;
    }
    llog("core %d loaded (%s)\n", core_gen, from);
}
/* new file: reload once its time has stayed the same for two checks (the copy may still be running) */
static void core_check(void)
{
    static FILETIME pending;
    static int have_pending;
    FILETIME t;
    if (!core_file_time(&t) || !CompareFileTime(&t, &core_time)) { have_pending = 0; return; }
    if (have_pending && !CompareFileTime(&t, &pending)) {
        static int told;
        if (L.state && L.state->hold_reload) {     /* a page with handlers in the core is open: later */
            if (!told) { llog("widescreen6_core.dll changed: reload waits until the open page closes\n"); told = 1; }
            return;
        }
        told = 0;
        have_pending = 0;
        llog("widescreen6_core.dll changed: reloading\n");
        core_load();
        return;
    }
    pending = t;
    have_pending = 1;
}

/* ---- device thunks ------------------------------------------------------------------------------ */
#define THUNK(i) __attribute__((naked)) void thunk_##i(void) { __asm__ volatile( \
    "movl _g_h+" #i "*4, %eax\n\t" "testl %eax, %eax\n\t" "jnz 1f\n\t" "movl _g_o+" #i "*4, %eax\n" \
    "1:\n\t" "jmp *%eax\n"); }
THUNK(1) THUNK(2) THUNK(3) THUNK(4) THUNK(5) THUNK(6) THUNK(7) THUNK(8) THUNK(9) THUNK(10) THUNK(11)
THUNK(12) THUNK(13)

typedef HRESULT (WINAPI *PFN_Present)(IDirect3DDevice8 *, CONST RECT *, CONST RECT *, HWND, CONST RGNDATA *);
static UINT rs_ow, rs_oh, rs_bw, rs_bh;        /* RenderScale: window size and scaled back buffer (0 = off) */
static HWND g_wnd;                              /* the game window (Borderless) */
static int bl_cur = -1;                         /* Borderless the device was last created / reset with */
static int vs_cur = -1;                         /* VSync the device was last created / reset with */
static int borderless(void);
static void window_apply(int on);
static int vsync(void);
/* RenderScale changes while the game runs: the game's own lost-device recovery (405850: Present returned
 * D3DERR_DEVICELOST and TestCooperativeLevel D3DERR_DEVICENOTRESET -> 404DB0 rebuilds its present
 * parameters, 403EC0 releases its video-memory resources, resets and restores them) is triggered once;
 * thunk_reset then applies the new scale. */
static int rs_cur = -1, rs_windowed;            /* scale the device was last created / reset with */
static volatile int rs_req;                     /* 1 = reset wanted, 2 = Present reported "lost" */
static void ini_seen(void);
static int render_scale(void);
static HRESULT (WINAPI *o_TestCooperativeLevel)(IDirect3DDevice8 *);
static HRESULT WINAPI thunk_tcl(IDirect3DDevice8 *d)
{
    if (rs_req == 2) return D3DERR_DEVICENOTRESET;
    return o_TestCooperativeLevel(d);
}
static HRESULT WINAPI thunk_present(IDirect3DDevice8 *d, CONST RECT *a, CONST RECT *b, HWND w, CONST RGNDATA *r);
static const int vti[M_COUNT] = {15, 37, 40, 61, 70, 71, 72, 73, 75, 76, 79, 83, 63, 54};
static void *const thunks[M_COUNT] = {thunk_present, thunk_1, thunk_2, thunk_3, thunk_4, thunk_5, thunk_6,
                                      thunk_7, thunk_8, thunk_9, thunk_10, thunk_11, thunk_12, thunk_13};
/* Windows' own d3d8.dll writes SetTexture, SetVertexShader and SetStreamSource (61, 76, 83) into the device's table again at every
 * Reset, and when a state block is recorded (Kitserver, at its start). The hooks there were gone: the game's own letters and
 * pictures at our letters' widths, or a crash, at the first start of all, after a change of resolution and always with Kitserver
 * (2026-12-28; DXVK, d3d8to9 and Wine leave the table alone). So the entries are looked at after a Reset and at every Present: one
 * that Direct3D took back gets the hook again, another module's hook on top of ours is left */
static IDirect3DDevice8 *hk_dev;
static void *hk_good[M_COUNT];                  /* the entries as they should be; NULL = not hooked */
static void *mod_of(void *p)
{
    MEMORY_BASIC_INFORMATION m;
    return p && VirtualQuery(p, &m, sizeof m) ? m.AllocationBase : NULL;
}
static void hooks_keep(IDirect3DDevice8 *d)
{
    void **vt = *(void ***)d, *d3d = NULL;
    DWORD old;
    int i, n = 0;
    if (d != hk_dev) return;
    for (i = 0; i < M_COUNT; i++) {
        void **e = &vt[vti[i]];
        if (!hk_good[i] || *e == hk_good[i]) continue;
        if (!d3d && !(d3d = mod_of(vt[0]))) return;             /* QueryInterface: nobody hooks it */
        if (mod_of(*e) != d3d) { hk_good[i] = *e; continue; }   /* another module's hook */
        if (mod_of(g_o[i]) == d3d) g_o[i] = *e;                 /* the function Direct3D wants from now on */
        VirtualProtect(e, sizeof *e, PAGE_EXECUTE_READWRITE, &old);
        *e = hk_good[i];
        VirtualProtect(e, sizeof *e, old, &old);
        n++;
    }
    if (n) {
        static int told;
        if (told < 20) { told++; llog("%d hooks put back\n", n); }
        if (L.on_aspect) L.on_aspect(L.bb_w, L.bb_h, "hooks");  /* the core reads g_o again */
    }
}
static HRESULT WINAPI thunk_present(IDirect3DDevice8 *d, CONST RECT *a, CONST RECT *b, HWND w, CONST RGNDATA *r)
{
    static unsigned n;
    RECT sa;
    HRESULT hr;
    hooks_keep(d);
    if (++n % 30 == 0) {
        if (live_reload) core_check();
        ini_seen();
        if (rs_cur >= 0 && !rs_req && ((rs_windowed && (render_scale() != rs_cur || borderless() != bl_cur)) ||
                                       vsync() != vs_cur)) {
            llog("RenderScale %d -> %d, Borderless %d -> %d, VSync %d -> %d: device reset requested\n", rs_cur,
                 render_scale(), bl_cur, borderless(), vs_cur, vsync());
            rs_req = 1;
        } else if (rs_windowed && bl_cur == 1 && !rs_req) window_apply(1);   /* the game may have moved it back */
    }
    if (a && rs_ow && rs_oh) {                      /* the game's source rectangle is in window pixels */
        static int logged;
        sa.left = a->left * (LONG)rs_bw / (LONG)rs_ow; sa.right = a->right * (LONG)rs_bw / (LONG)rs_ow;
        sa.top = a->top * (LONG)rs_bh / (LONG)rs_oh; sa.bottom = a->bottom * (LONG)rs_bh / (LONG)rs_oh;
        if (!logged++) llog("RenderScale: Present source %ld,%ld-%ld,%ld -> %ld,%ld-%ld,%ld\n", a->left, a->top,
                            a->right, a->bottom, sa.left, sa.top, sa.right, sa.bottom);
        a = &sa;
    }
    hr = ((PFN_Present)(g_h[M_PRESENT] ? g_h[M_PRESENT] : g_o[M_PRESENT]))(d, a, b, w, r);
    if (rs_req == 1 && SUCCEEDED(hr) && o_TestCooperativeLevel) {
        rs_req = 2;
        return D3DERR_DEVICELOST;
    }
    return hr;
}

static void patch(void **vt, int idx, void *hook, void **orig)
{
    DWORD old;
    if (*orig || vt[idx] == hook) return;           /* each slot once: other hookers may wrap ours */
    VirtualProtect(&vt[idx], sizeof(void *), PAGE_EXECUTE_READWRITE, &old);
    *orig = vt[idx];
    vt[idx] = hook;
    VirtualProtect(&vt[idx], sizeof(void *), old, &old);
}
static void bb_from_pp(D3DPRESENT_PARAMETERS *pp, HWND w, const char *why)
{
    UINT bw = rs_ow ? rs_bw : pp->BackBufferWidth, bh = rs_ow ? rs_bh : pp->BackBufferHeight;   /* the real buffer */
    RECT rc;
    if ((!bw || !bh) && (w || (w = pp->hDeviceWindow)) && GetClientRect(w, &rc)) {
        bw = rc.right - rc.left; bh = rc.bottom - rc.top;
    }
    L.bb_w = bw; L.bb_h = bh;
    if (L.on_aspect) L.on_aspect(bw, bh, why);
}
static int rs_scale(D3DPRESENT_PARAMETERS *pp, UINT *ow, UINT *oh, const char *why);
static void rs_done(D3DPRESENT_PARAMETERS *pp, UINT ow, UINT oh, const char *why);
/* VSync off: IMMEDIATE in pp; returns the game's value to put back (or ~0 when unchanged) */
static UINT vs_apply(D3DPRESENT_PARAMETERS *pp)
{
    UINT old = pp->FullScreen_PresentationInterval;
    ini_seen();
    if (vsync() || old == D3DPRESENT_INTERVAL_IMMEDIATE) return ~0u;
    pp->FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    return old;
}
/* Kitserver's dxtools.dll keeps the size of the last full-screen reset and writes it into every later windowed one, so
 * after Full screen -> Windowed the picture kept the old size and shape whatever resolution was chosen (1920x1200 drawn
 * at 2048x1152, stretched; NikoLiberty4 2026-12-25). Kitserver runs the modules' reset functions in the order they registered:
 * ours is added last, through its own exported HookFunction, and puts the wanted size back. Only that case: a size from
 * kload.cfg (dx.window.*) is left alone. */
static UINT ks_w, ks_h, ks_fw, ks_fh;       /* wanted size of the running reset; last full-screen size */
static HRESULT WINAPI ks_reset(IDirect3DDevice8 *d, D3DPRESENT_PARAMETERS *pp)
{
    if (!pp) return 0;
    if (!pp->Windowed) { ks_fw = pp->BackBufferWidth; ks_fh = pp->BackBufferHeight; return 0; }
    if (ks_w && ks_h && ks_fw && pp->BackBufferWidth == ks_fw && pp->BackBufferHeight == ks_fh && (ks_w != ks_fw || ks_h != ks_fh)) {
        llog("Kitserver put the full-screen size %ux%u into a windowed reset: back to %ux%u\n", ks_fw, ks_fh, ks_w, ks_h);
        pp->BackBufferWidth = ks_w; pp->BackBufferHeight = ks_h;
    }
    return 0;
}
static void ks_register(void)               /* after the modules' own start: at each CreateDevice (added once) */
{
    HMODULE k = GetModuleHandleA("kload.dll");
    void (__cdecl *hook)(int, void *) = k ? (void (__cdecl *)(int, void *))GetProcAddress(k, "HookFunction") : NULL;
    if (hook) { hook(4, (void *)ks_reset); llog("Kitserver: reset size check registered\n"); }     /* 4 = hk_D3D_Reset */
}
static HRESULT (WINAPI *o_Reset)(IDirect3DDevice8 *, D3DPRESENT_PARAMETERS *);
static HRESULT WINAPI thunk_reset(IDirect3DDevice8 *d, D3DPRESENT_PARAMETERS *pp)
{
    UINT ow, oh, vold = vs_apply(pp);
    int scaled = rs_scale(pp, &ow, &oh, "Reset");
    HRESULT r;
    ks_w = pp->BackBufferWidth; ks_h = pp->BackBufferHeight;
    r = o_Reset(d, pp);
    if (vold != ~0u && FAILED(r)) {
        llog("VSync off: Reset with IMMEDIATE failed (%08lX), using the game's interval\n", r);
        pp->FullScreen_PresentationInterval = vold; vold = ~0u;
        r = o_Reset(d, pp);
    }
    if (scaled && FAILED(r)) {
        llog("RenderScale: Reset %ux%u failed (%08lX), using %ux%u\n", pp->BackBufferWidth, pp->BackBufferHeight, r, ow, oh);
        pp->BackBufferWidth = ks_w = ow; pp->BackBufferHeight = ks_h = oh;
        scaled = 0;
        r = o_Reset(d, pp);
    }
    hooks_keep(d);
    rs_req = 0;
    if (scaled && SUCCEEDED(r)) rs_done(pp, ow, oh, "Reset");
    if (scaled) { pp->BackBufferWidth = ow; pp->BackBufferHeight = oh; }   /* the game's copy stays unscaled */
    else if (SUCCEEDED(r)) {
        if (rs_ow) {                                /* back to 100: the render size follows the buffer again */
            UINT *gv = (UINT *)0x00F83FE0;
            if (!IsBadWritePtr(gv, 8)) { gv[0] = pp->BackBufferWidth; gv[1] = pp->BackBufferHeight; }
            llog("RenderScale 100 (Reset): rendering %ux%u\n", pp->BackBufferWidth, pp->BackBufferHeight);
        }
        rs_ow = rs_oh = 0;
    }
    if (SUCCEEDED(r)) { rs_cur = render_scale(); bl_cur = borderless(); rs_windowed = pp->Windowed; vs_cur = vsync(); }
    if (SUCCEEDED(r)) llog("Reset: interval %08lX (VSync %d)\n", pp->FullScreen_PresentationInterval, vsync());
    if (vold != ~0u) pp->FullScreen_PresentationInterval = vold;   /* the game's copy keeps its own value */
    bb_from_pp(pp, NULL, "Reset");
    return r;
}
static HRESULT (WINAPI *o_CreateDevice)(IDirect3D8 *, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *, IDirect3DDevice8 **);
/* [Widescreen] RenderScale (percent, 25..400): the game renders into a back buffer this much larger or
 * smaller than its window, and Present stretches it to the window (supersampling above 100, faster
 * below). Applied when the device is created (game start); windowed mode only (a full-screen back buffer
 * must match the display mode). The game's size variables F83FD8/DC (back buffer, copied into its present
 * parameters) and F83FE0/E4 (render size, used for viewports and 2D) are set to the scaled size. */
static int render_scale(void);
/* scale pp (windowed, size known); returns 1 when changed, with the original size in *ow / *oh */
/* [Widescreen] Borderless = 1 (windowed mode): the game window loses its frame and covers its monitor, and the
 * back buffer's base size is the monitor's (RenderScale on top). Applied at create / reset; a change in the ini
 * triggers the same game-driven reset as RenderScale. */
static int bl_saved;
static LONG bl_style, bl_exstyle;
static RECT bl_rect;
/* [Widescreen] VSync (2026-12-13): 1 = the game's own presentation interval (windowed: DEFAULT, which d3d8to9 / D3D9
 * turn into vsync; full screen: ONE when supported); 0 = D3DPRESENT_INTERVAL_IMMEDIATE (a real D3D8 may refuse it in
 * windowed mode: then the create / reset is retried with the game's value). A change triggers the same game-driven
 * reset as RenderScale. */
/* The three settings used here are kept until the ini's time changes (2026-12-29): reading them opens the file each time, six
 * reads every 30 frames between the frame limiter and Present, and that picture came late. ini_seen looks at the time: at every
 * device creation or reset and every 30 frames */
static int iv_rs = 100, iv_bl, iv_vs = 1, iv_ok;
static void ini_seen(void)
{
    static FILETIME last;
    WIN32_FILE_ATTRIBUTE_DATA fa;
    char p[MAX_PATH];
    int v;
    snprintf(p, MAX_PATH, "%swidescreen6.ini", L.dir);
    if (!GetFileAttributesExA(p, GetFileExInfoStandard, &fa)) memset(&fa, 0, sizeof fa);
    if (iv_ok && !CompareFileTime(&fa.ftLastWriteTime, &last)) return;
    last = fa.ftLastWriteTime;
    iv_ok = 1;
    iv_vs = GetPrivateProfileIntA("Graphics", "VSync", GetPrivateProfileIntA("Widescreen", "VSync", 1, p), p) != 0;
    iv_bl = GetPrivateProfileIntA("Graphics", "Borderless", GetPrivateProfileIntA("Widescreen", "Borderless", 0, p), p) != 0;
    v = GetPrivateProfileIntA("Graphics", "RenderScale", GetPrivateProfileIntA("Widescreen", "RenderScale", 100, p), p);
    iv_rs = v < 25 ? 25 : v > 400 ? 400 : v;    /* 25 .. 400 since 2026-12-20 (a back buffer the GPU refuses: the unscaled size) */
}
static int vsync(void) { if (!iv_ok) ini_seen(); return iv_vs; }
static int borderless(void) { if (!iv_ok) ini_seen(); return iv_bl; }
static int monitor_rect(RECT *rc)
{
    MONITORINFO mi;
    mi.cbSize = sizeof mi;
    if (!g_wnd || !GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi)) return 0;
    *rc = mi.rcMonitor;
    return 1;
}
static void window_apply(int on)
{
    static RECT did, was;       /* what was asked for last time and what the window was before it */
    static LONG was_st;
    RECT mr, wr;
    LONG st;
    if (!g_wnd) return;
    if (on) {
        LONG want;
        if (!bl_saved) {
            bl_style = GetWindowLongA(g_wnd, GWL_STYLE);
            bl_exstyle = GetWindowLongA(g_wnd, GWL_EXSTYLE);
            GetWindowRect(g_wnd, &bl_rect);
            bl_saved = 1;
        }
        if (!monitor_rect(&mr)) return;
        want = (bl_style & ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)) | WS_POPUP;
        GetWindowRect(g_wnd, &wr);
        st = GetWindowLongA(g_wnd, GWL_STYLE);
        /* the system may not grant all of it (a screen with a notch): asking again changed nothing, so leave it.
         * It was set anew every second or two (2026-12-27) */
        if (EqualRect(&mr, &did) && EqualRect(&wr, &was) && st == was_st) return;
        if (st != want || !EqualRect(&wr, &mr)) {
            did = mr; was = wr; was_st = st;
            SetWindowLongA(g_wnd, GWL_STYLE, want);
            SetWindowLongA(g_wnd, GWL_EXSTYLE, bl_exstyle & ~(WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE | WS_EX_DLGMODALFRAME));
            SetWindowPos(g_wnd, HWND_TOP, mr.left, mr.top, mr.right - mr.left, mr.bottom - mr.top,
                         SWP_FRAMECHANGED | SWP_SHOWWINDOW);
            llog("Borderless: window %ldx%ld at %ld,%ld\n", mr.right - mr.left, mr.bottom - mr.top, mr.left, mr.top);
        }
    } else if (bl_saved) {
        SetWindowLongA(g_wnd, GWL_STYLE, bl_style);
        SetWindowLongA(g_wnd, GWL_EXSTYLE, bl_exstyle);
        SetWindowPos(g_wnd, NULL, bl_rect.left, bl_rect.top, bl_rect.right - bl_rect.left, bl_rect.bottom - bl_rect.top,
                     SWP_FRAMECHANGED | SWP_NOZORDER | SWP_SHOWWINDOW);
        bl_saved = 0;
        SetRectEmpty(&did);
        llog("Borderless: window restored\n");
    }
}
/* Windowed: the game creates its window with WS_EX_OVERLAPPEDWINDOW (410CB2), whose sunken edge is a 2 pixel grey / white
 * line around the picture. Taken off (NikoLiberty4 2026-12-24); the window gets smaller by as much, so the picture keeps its
 * size and place. Again at each create / reset: leaving Borderless brings the saved style back. */
static void window_flat(void)
{
    LONG ex;
    RECT c0, c1, wr;
    int dw, dh;
    if (!g_wnd || !((ex = GetWindowLongA(g_wnd, GWL_EXSTYLE)) & WS_EX_CLIENTEDGE) || IsIconic(g_wnd)) return;
    GetClientRect(g_wnd, &c0);
    SetWindowLongA(g_wnd, GWL_EXSTYLE, ex & ~WS_EX_CLIENTEDGE);
    SetWindowPos(g_wnd, NULL, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    GetClientRect(g_wnd, &c1);
    dw = (c1.right - c1.left) - (c0.right - c0.left);
    dh = (c1.bottom - c1.top) - (c0.bottom - c0.top);
    if ((dw || dh) && !IsZoomed(g_wnd)) {
        GetWindowRect(g_wnd, &wr);
        SetWindowPos(g_wnd, NULL, wr.left + dw / 2, wr.top + dh / 2, wr.right - wr.left - dw, wr.bottom - wr.top - dh,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        GetClientRect(g_wnd, &c1);
    }
    llog("window edge removed: picture area %ldx%ld -> %ldx%ld\n", c0.right, c0.bottom, c1.right, c1.bottom);
}
/* Full screen with a size that is not a mode of the display (2560x1080 on a Mac): no reset can work, the game tried again and again and
 * crashed (NikoLiberty4 2026-12-28). It gets the desktop's size instead. 0: leave pp alone (a mode, or the display reports none) */
static int fs_fix(D3DPRESENT_PARAMETERS *pp)
{
    DEVMODEA dm, wish[2];
    UINT bw = 0, bh = 0;
    int i, k, got[2], in[2] = {0, 0};
    memset(wish, 0, sizeof wish);
    for (k = 0; k < 2; k++) {
        wish[k].dmSize = sizeof wish[k];
        got[k] = EnumDisplaySettingsA(NULL, k ? ENUM_CURRENT_SETTINGS : ENUM_REGISTRY_SETTINGS, &wish[k]);
    }
    memset(&dm, 0, sizeof dm);
    dm.dmSize = sizeof dm;
    for (i = 0; EnumDisplaySettingsA(NULL, i, &dm); i++) {
        if (dm.dmPelsWidth == pp->BackBufferWidth && dm.dmPelsHeight == pp->BackBufferHeight) return 0;
        for (k = 0; k < 2; k++) if (got[k] && dm.dmPelsWidth == wish[k].dmPelsWidth && dm.dmPelsHeight == wish[k].dmPelsHeight) in[k] = 1;
        if (dm.dmPelsWidth * dm.dmPelsHeight > bw * bh) { bw = dm.dmPelsWidth; bh = dm.dmPelsHeight; }
    }
    if (!bw) return 0;
    for (k = 1; k >= 0; k--) if (in[k]) { bw = wish[k].dmPelsWidth; bh = wish[k].dmPelsHeight; }
    llog("full screen: %ux%u is not a mode of the display, using %ux%u\n", pp->BackBufferWidth, pp->BackBufferHeight, bw, bh);
    pp->BackBufferWidth = bw;
    pp->BackBufferHeight = bh;
    return 1;
}
/* the buffer size for this create / reset: base = the game's size, or the monitor's with Borderless; times
 * RenderScale. Returns 1 when pp was changed (original size in *ow / *oh). */
static int rs_scale(D3DPRESENT_PARAMETERS *pp, UINT *ow, UINT *oh, const char *why)
{
    int rs = render_scale(), bl = borderless();
    UINT bw, bh;
    RECT mr;
    *ow = pp->BackBufferWidth; *oh = pp->BackBufferHeight;
    if (!*ow || !*oh) {
        if (pp->Windowed && !bl) window_flat();
        return 0;
    }
    if (!pp->Windowed) {
        if (rs != 100 || bl) llog("RenderScale %d / Borderless %d ignored (%s): full screen\n", rs, bl, why);
        return fs_fix(pp);
    }
    window_apply(bl);
    if (!bl) window_flat();
    bw = *ow; bh = *oh;
    if (bl && monitor_rect(&mr)) { bw = mr.right - mr.left; bh = mr.bottom - mr.top; }
    bw = (bw * rs / 100) & ~1u;
    bh = (bh * rs / 100) & ~1u;
    if (bw == *ow && bh == *oh) return 0;
    pp->BackBufferWidth = bw;
    pp->BackBufferHeight = bh;
    return 1;
}
/* after a successful scaled create / reset: the game's render size (viewports, 2D) follows the buffer.
 * Its back buffer size F83FD8/DC stays unscaled: the game compares it with the configured resolution to
 * decide on a reset. */
static void rs_done(D3DPRESENT_PARAMETERS *pp, UINT ow, UINT oh, const char *why)
{
    UINT *gv = (UINT *)0x00F83FE0;
    if (!IsBadWritePtr(gv, 8)) { gv[0] = pp->BackBufferWidth; gv[1] = pp->BackBufferHeight; }
    rs_ow = ow; rs_oh = oh; rs_bw = pp->BackBufferWidth; rs_bh = pp->BackBufferHeight;
    llog("RenderScale %d%s (%s): game size %ux%u, rendering %ux%u\n", render_scale(), borderless() ? " borderless" : "",
         why, ow, oh, pp->BackBufferWidth, pp->BackBufferHeight);
}
static int render_scale(void) { if (!iv_ok) ini_seen(); return iv_rs; }
/* The game window's procedure lives here, not in the core (2026-12-17): d3d9 (under Microsoft's d3d8) hooks the
 * window on top of whatever hooked it before, so a core could never take its own hook out again and a reloaded core
 * was called through the old one's address (crashes). ld_proc stays for good and calls the core's procedure
 * (state->core_wndproc) when one is loaded; the core chains on to state->wndproc_orig. */
static WNDPROC ld_old;
static LRESULT CALLBACK ld_proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    WNDPROC c = L.state ? (WNDPROC)L.state->core_wndproc : NULL;
    if (c) return c(w, m, wp, lp);
    return CallWindowProcA(ld_old, w, m, wp, lp);
}
static void ld_hook(HWND w)
{
    if (ld_old || !w || !IsWindow(w) || !L.state) return;
    ld_old = (WNDPROC)SetWindowLongA(w, GWL_WNDPROC, (LONG)ld_proc);
    if (!ld_old) return;
    L.state->wndproc_orig = (DWORD)ld_old;
    L.state->ld_wndproc = 1;
    llog("window %p hooked (game's procedure %08lX)\n", (void *)w, (DWORD)ld_old);
}
static HRESULT WINAPI thunk_createdevice(IDirect3D8 *self, UINT a, D3DDEVTYPE t, HWND w, DWORD f,
                                         D3DPRESENT_PARAMETERS *pp, IDirect3DDevice8 **out)
{
    UINT ow, oh, vold;
    int scaled;
    if (!g_wnd) g_wnd = pp->hDeviceWindow ? pp->hDeviceWindow : w;
    ld_hook(g_wnd);
    vold = vs_apply(pp);
    scaled = rs_scale(pp, &ow, &oh, "CreateDevice");
    HRESULT r = o_CreateDevice(self, a, t, w, f, pp, out);
    if (vold != ~0u && FAILED(r)) {
        llog("VSync off: CreateDevice with IMMEDIATE failed (%08lX), using the game's interval\n", r);
        pp->FullScreen_PresentationInterval = vold; vold = ~0u;
        r = o_CreateDevice(self, a, t, w, f, pp, out);
    }
    if (scaled && FAILED(r)) {
        llog("RenderScale: CreateDevice %ux%u failed (%08lX), using %ux%u\n", pp->BackBufferWidth, pp->BackBufferHeight,
             r, ow, oh);
        pp->BackBufferWidth = ow; pp->BackBufferHeight = oh;
        scaled = 0;
        r = o_CreateDevice(self, a, t, w, f, pp, out);
    }
    if (scaled && SUCCEEDED(r)) rs_done(pp, ow, oh, "CreateDevice");
    if (scaled) { pp->BackBufferWidth = ow; pp->BackBufferHeight = oh; }
    else if (SUCCEEDED(r)) rs_ow = rs_oh = 0;
    if (SUCCEEDED(r)) { rs_cur = render_scale(); bl_cur = borderless(); rs_windowed = pp->Windowed; vs_cur = vsync(); }
    if (vold != ~0u) pp->FullScreen_PresentationInterval = vold;
    if (SUCCEEDED(r)) {
        if (!pp->Windowed) { ks_fw = pp->BackBufferWidth; ks_fh = pp->BackBufferHeight; }
        ks_register();
    }
    if (!core_dll) core_load();
    llog("CreateDevice %ux%u windowed=%d hr=%08lX\n", pp->BackBufferWidth, pp->BackBufferHeight, pp->Windowed, r);
    if (SUCCEEDED(r) && out && *out) {
        void **vt = *(void ***)*out;
        int i;
        patch(vt, 14, thunk_reset, (void **)&o_Reset);
        patch(vt, 3, thunk_tcl, (void **)&o_TestCooperativeLevel);
        for (i = 0; i < M_COUNT; i++) patch(vt, vti[i], thunks[i], &g_o[i]);
        for (i = 0; i < M_COUNT; i++) hk_good[i] = vt[vti[i]] == thunks[i] ? thunks[i] : NULL;
        hk_dev = *out;
    }
    bb_from_pp(pp, w, "CreateDevice");             /* after the hooks: the core re-reads g_o here */
    return r;
}
static IDirect3D8 *create_and_hook(UINT sdk)
{
    IDirect3D8 *d3d;
    if (!core_dll) core_load();                     /* exe patches before the first projection */
    d3d = real_create(sdk);
    if (d3d) patch(*(void ***)d3d, 15, thunk_createdevice, (void **)&o_CreateDevice);
    return d3d;
}

/* The game's data folder (NikoLiberty4 2026-12-25). PES6 takes it from the registry (installdir), so two copies of the game on one
 * system shared one dat folder: the copy with a mod showed the other's files. 4044C0 returns the path at F86D78 and
 * looks it up only while the byte F8718C is 0: the folder of the running PES6.exe is put there first, when it has a
 * dat folder with the game's files. Otherwise the registry decides, as before. No code is changed */
static void own_folder(void)
{
    static const BYTE sig[7] = {0xA0, 0x8C, 0x71, 0xF8, 0x00, 0x81, 0xEC};
    char dir[MAX_PATH], f[MAX_PATH + 32], *s, *path = (char *)0x00F86D78;
    BYTE *known = (BYTE *)0x00F8718C;
    DWORD n = GetModuleFileNameA(NULL, dir, MAX_PATH);
    if (!n || n >= MAX_PATH || !(s = strrchr(dir, '\\'))) return;
    s[1] = 0;
    if (IsBadReadPtr((void *)0x004044C0, sizeof sig) || memcmp((void *)0x004044C0, sig, sizeof sig) ||
        IsBadWritePtr(path, 0x415)) { llog("data folder: another PES6.exe, left to the registry\n"); return; }
    if (*known && !lstrcmpiA(path, dir)) return;
    snprintf(f, sizeof f, "%sdat\\0_text.afs", dir);
    if (GetFileAttributesA(f) == INVALID_FILE_ATTRIBUTES) { llog("data folder: none next to PES6.exe, left to the registry\n"); return; }
    llog("data folder: %s (%s)\n", dir, *known ? "was looked up already" : "before the game's look-up");
    strcpy(path, dir);
    *known = 1;
}
/* Windows display scaling (125 %, 150 % ..., usual on laptops and 4K screens): PES6 does not say that it can handle it, so Windows
 * told it a smaller screen (2560x1330 at 200 % as 1280x665) and enlarged the finished picture: blurred, and Borderless not at the
 * screen's own size. Said here, before the game makes its window; the same as "Override high DPI scaling: Application" in the
 * properties of PES6.exe. Not in XP (2026-12-28) */
static void dpi_aware(void)
{
    HMODULE u = GetModuleHandleA("user32.dll");
    BOOL (WINAPI *aware)(void) = u ? (BOOL (WINAPI *)(void))GetProcAddress(u, "SetProcessDPIAware") : NULL;
    if (aware && !aware()) llog("display scaling: could not be switched off (%lu)\n", GetLastError());
}
static void loader_setup(HINSTANCE self)
{
    char *s;
    GetModuleFileNameA(self, L.dir, MAX_PATH);
    s = strrchr(L.dir, '\\');
    if (s) s[1] = 0;
    dpi_aware();
    snprintf(core_path, MAX_PATH, "%swidescreen6_core.dll", L.dir);
    {
        char ini[MAX_PATH];
        snprintf(ini, MAX_PATH, "%swidescreen6.ini", L.dir);
        live_reload = GetPrivateProfileIntA("Debug", "LiveReload", 0, ini) != 0;
    }
    L.state = VirtualAlloc(NULL, sizeof(WS6_STATE), MEM_COMMIT, PAGE_READWRITE);   /* zeroed, never freed */
    if (L.state) L.state->ld_methods = M_COUNT;
    if (L.state) L.state->ld_ini2 = 1;    /* reads [Graphics] first (ini layout of 2026-12-19) */
    L.o = g_o;
    L.h = g_h;
}

#ifndef KS_MODULE
/* ---- standalone d3d8.dll ------------------------------------------------------------------------ */
static HMODULE real_dll;
__declspec(dllexport) IDirect3D8 *WINAPI Direct3DCreate8(UINT sdk)
{
    if (!real_dll) {
        /* d3d8_dxvk.dll next to the game, if present, takes the place of the system d3d8 (2026-12-18: Proton puts its
         * wined3d d3d8 back into the prefix on every start unless PROTON_DXVK_D3D8 is set, which a launcher may not
         * allow; DXVK's d3d8 needs far less CPU under FEX on ARM handhelds) */
        char path[MAX_PATH], *s;
        strcpy(path, core_path);
        s = strrchr(path, '\\');
        strcpy(s ? s + 1 : path, "d3d8_dxvk.dll");
        if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES && (real_dll = LoadLibraryA(path)))
            llog("using %s\n", path);
        else {
            GetSystemDirectoryA(path, MAX_PATH);
            strcat(path, "\\d3d8.dll");
            if (!(real_dll = LoadLibraryA(path))) return NULL;
        }
        real_create = (PFN_Create8)GetProcAddress(real_dll, "Direct3DCreate8");
    }
    return create_and_hook(sdk);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        loader_setup(h);
        own_folder();
        dmx_install(L.dir);
    }
    return TRUE;
}
#else
/* ---- kitserver module --------------------------------------------------------------------------- */
#define IAT_DIRECT3DCREATE8 0x00B7D3A8
static IDirect3D8 *WINAPI my_Direct3DCreate8(UINT sdk) { return create_and_hook(sdk); }
/* second path: the IDirect3D8 vtable is shared by all instances; hook CreateDevice there once (from a
 * thread: no LoadLibrary under the loader lock) */
static DWORD WINAPI vtable_thread(LPVOID unused)
{
    char path[MAX_PATH];
    HMODULE dll;
    PFN_Create8 create;
    IDirect3D8 *d3d;
    GetSystemDirectoryA(path, MAX_PATH);
    strcat(path, "\\d3d8.dll");
    if (!(dll = LoadLibraryA(path)) || !(create = (PFN_Create8)GetProcAddress(dll, "Direct3DCreate8"))) return 0;
    if ((d3d = create(D3D_SDK_VERSION))) {
        patch(*(void ***)d3d, 15, thunk_createdevice, (void **)&o_CreateDevice);
        IDirect3D8_Release(d3d);
    }
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DWORD old;
        void **slot = (void **)IAT_DIRECT3DCREATE8;
        DisableThreadLibraryCalls(h);
        loader_setup(h);
        own_folder();
        dmx_install(L.dir);
        L.ks_module = 1;
        if (IsBadReadPtr(slot, 4) || !*slot) { llog("Direct3DCreate8 import not found\n"); return TRUE; }
        real_create = (PFN_Create8)*slot;
        VirtualProtect(slot, 4, PAGE_READWRITE, &old);
        *slot = (void *)my_Direct3DCreate8;
        VirtualProtect(slot, 4, old, &old);
        llog("module loaded, Direct3DCreate8 import hooked\n");
        {   /* the second path hooks the system d3d8.dll's vtable; skip it when the import goes to another
             * d3d8.dll (a wrapper such as d3d8to9 in the game folder): its own objects get the hooks through
             * the import, and a slot taken by the system vtable first would leave them unhooked */
            HMODULE m = NULL;
            char mp[MAX_PATH] = "", sp[MAX_PATH];
            GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)real_create, &m);
            if (m) GetModuleFileNameA(m, mp, MAX_PATH);
            GetSystemDirectoryA(sp, MAX_PATH);
            strcat(sp, "\\d3d8.dll");
            if (!lstrcmpiA(mp, sp)) CloseHandle(CreateThread(NULL, 0, vtable_thread, NULL, 0, NULL));
            else llog("Direct3DCreate8 comes from %s: system vtable hook skipped\n", mp[0] ? mp : "?");
        }
    }
    return TRUE;
}
#endif
