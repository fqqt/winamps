/*
 * gen_fq_notitle - Winamp General Purpose Plugin
 *
 * Prevents Winamp from updating window titles with song info so OBS
 * window capture doesn't lose its handle every time a track changes.
 *
 * Renames windows to something human-readable:
 *   "Winamp v1.x"        -> "Winamp [Classic Skin]"
 *   "BaseWindow_RootWnd" -> "Winamp [Modern Skin]"
 *
 * Compatible with Winamp 5.666 Build 3516 x86.
 *
 * Build:
 *   i686-w64-mingw32-gcc -shared -o gen_fq_notitle.dll gen_fq_notitle.c \
 *       version.res -mwindows -m32 -Os -s -Wall
 *
 * Install:
 *   Drop gen_fq_notitle.dll into Winamp\Plugins\ and restart Winamp.
 *
 * License: MIT
 * Authors: some guy who needed OBS to work, and an AI that took 34 attempts
 */

#include <windows.h>

/* ── Winamp General Purpose Plugin interface (inlined from Winamp SDK gen.h) ── */
typedef struct {
    int version;        /* must be 0x11 for Winamp 5.x                        */
    char *description;  /* shown in prefs — or chinese, depending on your luck */
    int  (*init)();
    void (*config)();
    void (*quit)();
    HWND hwndParent;    /* Winamp fills this before calling init()             */
    HINSTANCE hDllInstance;
} winampGeneralPurposePlugin;

/* ── Globals ─────────────────────────────────────────────────────────────────
 * Two windows, two stored procs. Simple. No allocation, no timer, no drama.
 * (The drama was in the other 33 versions.)
 */
static WNDPROC origClassic = NULL;
static WNDPROC origModern  = NULL;
static HWND    hwndClassic = NULL;
static HWND    hwndModern  = NULL;

/* ── Song title detection ────────────────────────────────────────────────────
 * Winamp formats song titles as "N. Artist - Title [MM:SS] - Winamp".
 * The " - " separator is reliable enough and never appears in base titles.
 */
static int is_song_title(const char *t)
{
    return t != NULL && strstr(t, " - ") != NULL;
}

/* ── Subclassed window procedures ────────────────────────────────────────────
 * WM_SETTEXT = "please change this window's title"
 * We intercept it, throw song titles in the bin, pass everything else through.
 * Separate procs per window so each calls its own stored origProc directly —
 * no branching, no lookup table, no lag.
 */
static LRESULT CALLBACK ClassicWndProc(HWND hwnd, UINT msg,
                                        WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SETTEXT) {
        const char *t = (const char *)lParam;
        if (is_song_title(t))
            return 0;
        if (t && strstr(t, "Winamp"))
            lParam = (LPARAM)"Winamp [Classic Skin]";
    }
    return CallWindowProcA(origClassic, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK ModernWndProc(HWND hwnd, UINT msg,
                                       WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SETTEXT) {
        const char *t = (const char *)lParam;
        if (is_song_title(t))
            return 0;
        if (t && strstr(t, "Winamp"))
            lParam = (LPARAM)"Winamp [Modern Skin]";
    }
    return CallWindowProcA(origModern, hwnd, msg, wParam, lParam);
}

/* ── Find the modern skin window ─────────────────────────────────────────────
 * The modern skin floats as a separate top-level window with class
 * "BaseWindow_RootWnd". We find it by enumerating all windows in our process.
 */
typedef struct { DWORD pid; HWND found; } FindData;

static BOOL CALLBACK FindModernWindow(HWND hwnd, LPARAM lParam)
{
    FindData *fd = (FindData *)lParam;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != fd->pid || hwnd == hwndClassic) return TRUE;
    char cls[64] = {0};
    GetClassNameA(hwnd, cls, sizeof(cls));
    if (lstrcmpA(cls, "BaseWindow_RootWnd") == 0) {
        fd->found = hwnd;
        return FALSE;
    }
    return TRUE;
}

/* ── Plugin lifecycle ─────────────────────────────────────────────────────── */
static winampGeneralPurposePlugin plugin;

static int plugin_init(void)
{
    hwndClassic = plugin.hwndParent;
    if (!hwndClassic) return 1;

    /* Subclass classic skin window */
    origClassic = (WNDPROC)(LONG_PTR)GetWindowLongA(hwndClassic, GWL_WNDPROC);
    SetWindowLongA(hwndClassic, GWL_WNDPROC, (LONG)(LONG_PTR)ClassicWndProc);
    SetWindowTextA(hwndClassic, "Winamp [Classic Skin]");

    /* Find and subclass modern skin window if present */
    FindData fd = { GetCurrentProcessId(), NULL };
    EnumWindows(FindModernWindow, (LPARAM)&fd);
    if (fd.found) {
        hwndModern = fd.found;
        origModern = (WNDPROC)(LONG_PTR)GetWindowLongA(hwndModern, GWL_WNDPROC);
        SetWindowLongA(hwndModern, GWL_WNDPROC, (LONG)(LONG_PTR)ModernWndProc);
        SetWindowTextA(hwndModern, "Winamp [Modern Skin]");
    }

    return 0;
}

static void plugin_config(void) { /* no config needed, it just works */ }

static void plugin_quit(void)
{
    if (hwndClassic && origClassic)
        SetWindowLongA(hwndClassic, GWL_WNDPROC, (LONG)(LONG_PTR)origClassic);
    if (hwndModern && origModern)
        SetWindowLongA(hwndModern,  GWL_WNDPROC, (LONG)(LONG_PTR)origModern);
}

/* ── Plugin descriptor ───────────────────────────────────────────────────────
 * Note: Winamp displays this as chinese characters on some systems.
 * This is a known issue. It is not a feature. We tried to fix it.
 * We failed. 34 times.
 */
static winampGeneralPurposePlugin plugin = {
    0x11,
    "gen_fq_notitle v1.0 - Static Window Title for OBS",
    plugin_init,
    plugin_config,
    plugin_quit,
    0, 0
};

__declspec(dllexport) winampGeneralPurposePlugin *
winampGetGeneralPurposePlugin(void) { return &plugin; }

/* ── DLL entry point ───────────────────────────────────────────────────────── */
BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
        plugin.hDllInstance = hInst;
    return TRUE;
}
