/* cuikit/tray.h on Windows: a notification-area icon (Shell_NotifyIconW, NOTIFYICON_VERSION_4) on a hidden top-level
 * window; its menu a popup menu built from the rows each time it opens (desc.opened first; a row's detail after a tab:
 * Windows puts it at the right, where shortcuts go). The dot and the warning mark are drawn into the icon's pixels.
 * The icon comes back when Explorer restarts (TaskbarCreated). Beside a CUI window, that window's message loop
 * dispatches this window's messages too (one thread); alone, kit_tray_run is the loop. */
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#include "cuikit/tray.h"
#include <stdlib.h>
#include <string.h>

#define WM_KIT_TRAY_ICON (WM_APP + 41)
#define WM_KIT_TRAY_WAKE (WM_APP + 42)
#define WM_KIT_TRAY_STOP (WM_APP + 43)
#define KIT_TRAY_TEXT 512           /* a row's text (label and detail) in UTF-16 units: longer cut */

static HWND tray_win;
static UINT tray_taskbar_created;
static void (*tray_clicked)(int id);
static void (*tray_opened)(void);
static void (*tray_woken)(void);
static unsigned char tray_px[KIT_TRAY_PX * KIT_TRAY_PX * 4];
static int tray_w, tray_h, tray_cur = -1;
static HICON tray_icon;
static wchar_t tray_tip[128] = L"";
static struct { wchar_t *text; int id; bool checked, disabled, separator; } tray_rows[KIT_TRAY_ROWS];
static int tray_nrows;
static bool tray_shown = true;

/* RGBA (straight alpha) to an icon: a 32-bit top-down DIB for its colors, an empty mask (the alpha is the shape) */
static HICON tray_make_icon(const unsigned char *rgba, int w, int h) {
    BITMAPV5HEADER bi;
    memset(&bi, 0, sizeof bi);
    bi.bV5Size = sizeof bi;
    bi.bV5Width = w;
    bi.bV5Height = -h;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;
    void *bits = NULL;
    HDC dc = GetDC(NULL);
    HBITMAP color = CreateDIBSection(dc, (BITMAPINFO *)&bi, DIB_RGB_COLORS, &bits, NULL, 0);
    ReleaseDC(NULL, dc);
    if (!color || !bits) return NULL;
    unsigned char *o = bits;
    for (int i = 0; i < w * h; i++) {   /* RGBA to BGRA */
        o[i * 4 + 0] = rgba[i * 4 + 2];
        o[i * 4 + 1] = rgba[i * 4 + 1];
        o[i * 4 + 2] = rgba[i * 4 + 0];
        o[i * 4 + 3] = rgba[i * 4 + 3];
    }
    HBITMAP mask = CreateBitmap(w, h, 1, 1, NULL);
    ICONINFO ii = { TRUE, 0, 0, mask, color };
    HICON ic = CreateIconIndirect(&ii);
    DeleteObject(mask);
    DeleteObject(color);
    return ic;
}

/* the icon with its mark at the bottom right: a dot (red) or a triangle (amber), a dark rim so it shows on any taskbar */
static HICON tray_icon_for(int state) {
    static unsigned char px[KIT_TRAY_PX * KIT_TRAY_PX * 4];
    memcpy(px, tray_px, (size_t)tray_w * (size_t)tray_h * 4);
    if (state != KIT_TRAY_PLAIN) {
        int r = tray_w / 4, cx = tray_w - r - 1, cy = tray_h - r - 1;
        for (int y = cy - r - 1; y <= cy + r + 1; y++)
            for (int x = cx - r - 1; x <= cx + r + 1; x++) {
                if (x < 0 || y < 0 || x >= tray_w || y >= tray_h) continue;
                int dx = x - cx, dy = y - cy;
                bool in, rim;
                if (state == KIT_TRAY_DOT) { int d = dx * dx + dy * dy; in = d <= r * r; rim = !in && d <= (r + 1) * (r + 1); }
                else {   /* a triangle pointing up: |dx| grows with the row */
                    int row = dy + r;   /* 0 at its tip */
                    in = row >= 0 && row <= 2 * r && 2 * abs(dx) <= row;
                    rim = !in && row >= -1 && row <= 2 * r + 1 && 2 * abs(dx) <= row + 2;
                }
                if (!in && !rim) continue;
                unsigned char *p = px + ((size_t)y * (size_t)tray_w + (size_t)x) * 4;
                if (rim) { p[0] = 32; p[1] = 32; p[2] = 32; }
                else if (state == KIT_TRAY_DOT) { p[0] = 230; p[1] = 60; p[2] = 50; }
                else { p[0] = 240; p[1] = 170; p[2] = 30; }
                p[3] = 255;
            }
    }
    return tray_make_icon(px, tray_w, tray_h);
}

static void tray_nd(NOTIFYICONDATAW *nd) {
    memset(nd, 0, sizeof *nd);
    nd->cbSize = sizeof *nd;
    nd->hWnd = tray_win;
    nd->uID = 1;
}

static void tray_icon_add(void) {
    NOTIFYICONDATAW nd;
    tray_nd(&nd);
    nd.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nd.uCallbackMessage = WM_KIT_TRAY_ICON;
    nd.hIcon = tray_icon;
    wcsncpy(nd.szTip, tray_tip, sizeof nd.szTip / sizeof nd.szTip[0] - 1);
    Shell_NotifyIconW(NIM_ADD, &nd);
    nd.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &nd);
}

static void tray_menu_show(int x, int y) {
    if (tray_opened) tray_opened();   /* (the rows as they are now) */
    HMENU m = CreatePopupMenu();
    if (!m) return;
    for (int i = 0; i < tray_nrows; i++) {
        if (tray_rows[i].separator) { AppendMenuW(m, MF_SEPARATOR, 0, NULL); continue; }
        UINT flags = MF_STRING | (tray_rows[i].checked ? MF_CHECKED : 0) | (!tray_rows[i].id || tray_rows[i].disabled ? MF_GRAYED : 0);
        AppendMenuW(m, flags, (UINT_PTR)tray_rows[i].id, tray_rows[i].text ? tray_rows[i].text : L"");
    }
    SetForegroundWindow(tray_win);   /* (else the menu does not close when clicked elsewhere) */
    int got = (int)TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_RIGHTALIGN, x, y, tray_win, NULL);
    PostMessageW(tray_win, WM_NULL, 0, 0);
    DestroyMenu(m);
    if (got > 0 && tray_clicked) tray_clicked(got);
}

static LRESULT CALLBACK tray_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_KIT_TRAY_ICON) {
        UINT ev = LOWORD(lp);
        if (ev == WM_CONTEXTMENU || ev == NIN_SELECT || ev == NIN_KEYSELECT) tray_menu_show((short)LOWORD(wp), (short)HIWORD(wp));
        return 0;
    }
    if (msg == WM_KIT_TRAY_WAKE) { if (tray_woken) tray_woken(); return 0; }
    if (msg == WM_KIT_TRAY_STOP) { PostQuitMessage(0); return 0; }
    if (tray_taskbar_created && msg == tray_taskbar_created) { if (tray_shown) tray_icon_add(); return 0; }   /* Explorer started again */
    return DefWindowProcW(h, msg, wp, lp);
}

bool kit_tray_init(const kit_tray_desc *d) {
    if (!d || !d->rgba || d->w <= 0 || d->h <= 0 || d->w > KIT_TRAY_PX || d->h > KIT_TRAY_PX) return false;
    tray_clicked = d->clicked;
    tray_opened = d->opened;
    memcpy(tray_px, d->rgba, (size_t)d->w * (size_t)d->h * 4);
    tray_w = d->w;
    tray_h = d->h;
    if (d->tip) MultiByteToWideChar(CP_UTF8, 0, d->tip, -1, tray_tip, (int)(sizeof tray_tip / sizeof tray_tip[0]) - 1);
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = tray_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"cuikit-tray";
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    /* a hidden top-level window (a message-only one gets no TaskbarCreated: that is broadcast to top-level windows) */
    tray_win = CreateWindowExW(WS_EX_TOOLWINDOW, L"cuikit-tray", L"tray", WS_POPUP, 0, 0, 0, 0, NULL, NULL, wc.hInstance, NULL);
    if (!tray_win) return false;
    tray_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    tray_cur = KIT_TRAY_PLAIN;
    tray_icon = tray_icon_for(KIT_TRAY_PLAIN);
    if (!tray_icon) return false;
    tray_icon_add();
    return true;
}

void kit_tray_state(int state) {
    if (!tray_win || state == tray_cur) return;
    tray_cur = state;
    HICON next = tray_icon_for(state);
    if (!next) return;
    NOTIFYICONDATAW nd;
    tray_nd(&nd);
    nd.uFlags = NIF_ICON;
    nd.hIcon = next;
    Shell_NotifyIconW(NIM_MODIFY, &nd);
    if (tray_icon) DestroyIcon(tray_icon);
    tray_icon = next;
}

void kit_tray_show(bool shown) {
    if (!tray_win || shown == tray_shown) return;
    tray_shown = shown;
    if (shown) { tray_icon_add(); return; }
    NOTIFYICONDATAW nd;
    tray_nd(&nd);
    Shell_NotifyIconW(NIM_DELETE, &nd);
}

bool kit_tray_available(void) { return true; }
void kit_tray_on_reopen(void (*reopened)(void)) { (void)reopened; }   /* opening the app starts a process of its own here */

void kit_tray_close(void) {
    if (!tray_win) return;
    NOTIFYICONDATAW nd;
    tray_nd(&nd);
    Shell_NotifyIconW(NIM_DELETE, &nd);
    DestroyWindow(tray_win);
    tray_win = NULL;
    if (tray_icon) { DestroyIcon(tray_icon); tray_icon = NULL; }
}

/* the row's text: label, a tab and the detail; '&' shown as '+' (it would underline the next letter) */
static wchar_t *tray_text(const kit_tray_item *r) {
    wchar_t *w = malloc(KIT_TRAY_TEXT * sizeof *w);
    if (!w) return NULL;
    int at = 0;
    if (r->child) { wcscpy(w, L"    "); at = 4; }
    if (r->label) at += MultiByteToWideChar(CP_UTF8, 0, r->label, -1, w + at, KIT_TRAY_TEXT - at - 1) - 1;
    if (at < 0) at = 0;
    if (r->detail && at < KIT_TRAY_TEXT - 2) {
        w[at++] = L'\t';
        int n = MultiByteToWideChar(CP_UTF8, 0, r->detail, -1, w + at, KIT_TRAY_TEXT - at - 1);
        at += n > 0 ? n - 1 : 0;
    }
    w[at] = 0;
    for (wchar_t *c = w; *c; c++) if (*c == L'&') *c = L'+';
    return w;
}

void kit_tray_menu(const kit_tray_item *items, int n) {
    for (int i = 0; i < tray_nrows; i++) free(tray_rows[i].text);
    tray_nrows = 0;
    for (int i = 0; i < n && tray_nrows < KIT_TRAY_ROWS; i++) {
        tray_rows[tray_nrows].text = items[i].separator ? NULL : tray_text(&items[i]);
        tray_rows[tray_nrows].id = items[i].id;
        tray_rows[tray_nrows].checked = items[i].checked;
        tray_rows[tray_nrows].disabled = items[i].disabled;
        tray_rows[tray_nrows].separator = items[i].separator;
        tray_nrows++;
    }
}

void kit_tray_run(void (*woken)(void)) {
    tray_woken = woken;
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    kit_tray_close();
}

/* busy: EcoQoS (execution speed throttling) off for this process; idle: the system decides again */
void kit_tray_busy(bool busy) {
    static int was = -1;
    if (was == (int)busy) return;
    was = busy;
    PROCESS_POWER_THROTTLING_STATE st;
    memset(&st, 0, sizeof st);
    st.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    st.ControlMask = busy ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED : 0;
    st.StateMask = 0;   /* (with the bit in ControlMask: never throttled; ControlMask 0: the system's own policy) */
    SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &st, sizeof st);   /* (fails before Windows 10 1709: nothing to do) */
}

void kit_tray_wake(void) { if (tray_win) PostMessageW(tray_win, WM_KIT_TRAY_WAKE, 0, 0); }
void kit_tray_stop(void) { if (tray_win) PostMessageW(tray_win, WM_KIT_TRAY_STOP, 0, 0); }

static wchar_t *tray_wide(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s ? s : "", -1, NULL, 0);
    wchar_t *w = n > 0 ? malloc((size_t)n * sizeof *w) : NULL;
    if (w) MultiByteToWideChar(CP_UTF8, 0, s ? s : "", -1, w, n);
    return w;
}

bool kit_tray_confirm(const char *title, const char *text, const char *ok, const char *cancel) {
    (void)ok; (void)cancel;
    wchar_t *wt = tray_wide(title), *wx = tray_wide(text);
    int r = MessageBoxW(tray_win, wx ? wx : L"", wt ? wt : L"", MB_OKCANCEL | MB_ICONQUESTION | MB_SETFOREGROUND | MB_TOPMOST);
    free(wt);
    free(wx);
    return r == IDOK;
}
#endif
