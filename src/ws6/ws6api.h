/* Interface between the loader (widescreen6.dll / d3d8.dll, never reloaded) and the core (widescreen6_core.dll,
 * reloaded whenever the file changes, with [Debug] LiveReload = 1).
 *
 * The loader owns everything other programs may chain onto: the Direct3DCreate8 import, the
 * IDirect3D8::CreateDevice slot and the device method slots. Those always point at loader thunks; a
 * thunk jumps (no call, so the game's return address is kept) to the core's handler h[i] when one is
 * set, else to the original o[i]. The core applies its exe patches in ws6_init and restores the
 * original bytes in ws6_shutdown. Game-visible data that must outlive one core (records the game keeps
 * pointers to, the list of layouts already changed) lives in WS6_STATE, allocated by the loader. */
#ifndef WS6API_H
#define WS6API_H
#include <windows.h>
#include <d3d8.h>

enum {
    M_PRESENT, M_SETTRANSFORM, M_SETVIEWPORT, M_SETTEXTURE, M_DRAWPRIMITIVE, M_DRAWINDEXEDPRIMITIVE,
    M_DRAWPRIMITIVEUP, M_DRAWINDEXEDPRIMITIVEUP, M_CREATEVERTEXSHADER, M_SETVERTEXSHADER,
    M_SETVERTEXSHADERCONSTANT, M_SETSTREAMSOURCE,
    M_SETTEXTURESTAGESTATE, M_APPLYSTATEBLOCK,      /* 2026-12-30; only when ld_methods says so */
    M_COUNT
};

typedef struct {
    struct { DWORD obj; WORD y; BYTE b6, kind; } label, value;   /* text records (camera Zoom row) */
} WS6_CAMTXT;

typedef struct {
    DWORD cam_seen[16];             /* camera layout blocks already moved */
    int cam_ns;
    DWORD cam_built_obj;            /* Camera Type screen object that got the Zoom row */
    WS6_CAMTXT cam_txt;
    short cam_rec_label[12], cam_rec_value[12];   /* anchor records the game's text objects point to */
    /* added 2026-12-12 (taken from spare; a zeroed area means "older core"): */
    BYTE cam_done[16];              /* rows each cam_seen layout was moved by (0 = 1, older core) */
    WS6_CAMTXT cam_txt_h;           /* Height row (row 3) texts */
    short cam_rec_hlabel[12], cam_rec_hvalue[12];
    BYTE cam_adone[16];             /* rows each cam_seen layout's sprite anchors were moved by */
    DWORD cam_a17;                  /* pitch picture anchor 0x17 entry moved for the Height row */
    short cam_a17_y0, cam_pad;
    DWORD cam_pic;                  /* pitch picture layout whose pieces were moved (rail) */
    DWORD ss_obj;                   /* Screen Settings object that got the UI Scale row */
    WS6_CAMTXT ss_txt;              /* its label / value texts */
    short ss_rec_label[12], ss_rec_value[12];
    WS6_CAMTXT ss_txt2;             /* Render Scale row (row 10) texts, 2026-12-12 */
    short ss_rec_label2[12], ss_rec_value2[12];
    short ss_rec_res[12];           /* Graphics Settings: Resolution value text's anchor record, 2026-12-13 */
    short ss_rec_vsl[12], ss_rec_vsv[12];   /* Graphics Settings: VSync label / value anchor records, 2026-12-13 */
    short ss_rec_brl[12], ss_rec_brv[12];   /* Graphics Settings: Brightness (row 7) label / value records, 2026-12-13 */
    short ss_rec_crl[12], ss_rec_crv[12];   /* Graphics Settings: CRT (row 8) label / value records, 2026-12-14 */
    short ss_rec_cnl[12], ss_rec_cnv[12];   /* Graphics Settings: Contrast (row 9) label / value records, 2026-12-16 */
    short ss_rec_sal[12], ss_rec_sav[12];   /* Graphics Settings: Saturation (row 10) label / value records, 2026-12-16 */
    DWORD gs_mv_rec[8];             /* Graphics Settings: game text records moved to the display order (0 = none), */
    short gs_mv_y[8];               /* with their original y; put back when the page closes or is built again */
    int hold_reload;                /* set by the core while a page holding handlers in the core is open (Screen
                                     * Settings, Camera Type): the loader waits with a reload (crash 2026-12-16) */
    int res_restored;               /* saved resolution put back after a restart (once per game run), 2026-12-16 */
    DWORD wndproc_orig;             /* the game window's own procedure (2026-12-17): the core hooks it; kept across
                                     * reloads, as a new core loaded where the old one was saw the old hook as the
                                     * window's procedure and called itself (crash) */
    DWORD core_wndproc;             /* the core's window procedure, called by the loader's (0 = none) */
    int ld_wndproc;                 /* 1 = the loader hooked the window (ld_proc, never unloaded): the core only
                                     * sets core_wndproc; wndproc_orig is then the loader's (2026-12-17: d3d9 hooks
                                     * the window after us, so a core could not take its own hook out) */
    short ss_rec_fll[12], ss_rec_flv[12];   /* Graphics Settings: Frame Limit label / value records, 2026-12-17 */
    char txt_empty[8];              /* "Empty" (Cursor Display label): text the game may keep a pointer to */
    short ss_rec_hul[12], ss_rec_huv[12];   /* Graphics Settings: Hue (slot 12, below Saturation) records, 2026-12-17 (new fields go
                                             * last, just before spare: a field in the middle moves the others and a
                                             * hot-reloaded core then reads the old core's values at the wrong place) */
    int ld_ini2;                    /* 1 = the loader reads the 2026-12-19 ini layout ([Graphics] / [HUD] / [Menus]
                                     * with fallback to the old sections): the core may then migrate the ini */
    short ss_rec_hrl[12], ss_rec_hrv[12];   /* Graphics Settings: High Resolution Menu Assets (slot 13) records, 2026-12-20 */
    WS6_CAMTXT ss_txt3;             /* match Screen Settings: CPU Player Name row (row 11) texts, 2026-12-22 */
    short ss_rec_label3[12], ss_rec_value3[12];
    WS6_CAMTXT ss_txt4;             /* match Screen Settings: Ball Marker row (row 12) texts, 2026-12-24 */
    short ss_rec_label4[12], ss_rec_value4[12];
    DWORD snd_pause;                /* void __cdecl (*)(int on): stops / resumes all sound (0 = older loader), 2026-12-24 */
    WS6_CAMTXT ss_txt5;             /* match Screen Settings: Competition Logo row (row 13) texts, 2026-12-25 */
    short ss_rec_label5[12], ss_rec_value5[12];
    int ld_methods;                 /* how many methods the loader hooks (its M_COUNT; 0 = older loader: the first 12), 2026-12-30 */
    BYTE spare[0x400 - 4 - 4 - 48 - 4 * sizeof(WS6_CAMTXT) - 96 - 48 - 24 - 48 - 48 - 48 - 48 - 48 - 48 - 4 - 4 - 4 - 8 - 8 - 48 - 48 - 4 - 48 - 48 - sizeof(WS6_CAMTXT) - 48 - sizeof(WS6_CAMTXT) - 48];
} WS6_STATE;

typedef struct {
    int version;                    /* WS6_API_VERSION */
    int ks_module;                  /* 1 = kitserver module, 0 = standalone d3d8.dll */
    WS6_STATE *state;               /* zeroed once, kept across reloads */
    char dir[MAX_PATH];             /* folder of the loader (ini lives here), with trailing backslash */
    UINT bb_w, bb_h;                /* last known back buffer size (0 = no device yet) */
    void **o;                       /* original device methods [M_COUNT] (filled by the loader) */
    void **h;                       /* core handlers [M_COUNT] (filled by the core, NULL = pass through) */
    void (*on_aspect)(UINT w, UINT h, const char *why);   /* core: device created / reset */
} WS6_LOADER;

#define WS6_API_VERSION 1
typedef int (*PFN_WS6_INIT)(WS6_LOADER *);
typedef void (*PFN_WS6_SHUTDOWN)(void);
#endif
