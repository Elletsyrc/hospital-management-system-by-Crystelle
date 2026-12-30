#include "hms.h"
#define PURPLE RGB(91, 33, 132)
#define YELLOW RGB(255, 205, 40)
#define WHITE  RGB(255, 255, 255)
static HFONT font, big;
static HBRUSH white, purple, yellow;
static HWND uedit, pedit;
static int logged, current, fullscreen;
static WINDOWPLACEMENT before = { sizeof before };
/* Each control remembers its design position (for a 1170x675 window). */
static void layout(HWND w) {
    RECT c;
    GetClientRect(w, &c);
    int dx = c.right > 1170 ? c.right - 1170 : 0, dy = c.bottom > 675 ? c.bottom - 675 : 0;
    for (HWND h = GetWindow(w, GW_CHILD); h; h = GetWindow(h, GW_HWNDNEXT)) {
        unsigned long long v = (unsigned long long)GetWindowLongPtrA(h, GWLP_USERDATA);
        int x = v & 0xFFFF, y = (v >> 16) & 0xFFFF, cx = (v >> 32) & 0xFFFF, cy = (v >> 48) & 0xFFFF;
        int id = GetDlgCtrlID(h);
        if (!logged) { x += dx / 2; y += dy / 2; }
        else if (x >= 885) x += dx;
        else if (x == 205 && cy > 300) { cx += dx; cy += dy; }
        else if (id == 400 || id == 401 || id == 305) y += dy;
        MoveWindow(h, x, y, cx, cy, TRUE);
    }
    InvalidateRect(w, NULL, TRUE);
}
static void toggle_fullscreen(HWND w) {
    LONG style = GetWindowLongA(w, GWL_STYLE);
    fullscreen = !fullscreen;
    if (fullscreen) {
        MONITORINFO mi = { sizeof mi };
        GetWindowPlacement(w, &before);
        GetMonitorInfoA(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi);
        SetWindowLongA(w, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(w, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED);
    } else {
        SetWindowLongA(w, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(w, &before);
        SetWindowPos(w, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}

HWND make(HWND w, const char *cls, const char *text, DWORD style, int x, int y, int cx, int cy, int id) {
    HWND h = CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, cx, cy, w,
                             (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(h, WM_SETFONT, (WPARAM)font, TRUE);
    SetWindowLongPtrA(h, GWLP_USERDATA, (LONG_PTR)((unsigned long long)x | (unsigned long long)y << 16 |
                      (unsigned long long)cx << 32 | (unsigned long long)cy << 48));
    return h;
}
static BOOL CALLBACK kill_child(HWND h, LPARAM l) {
    if (GetParent(h) == (HWND)l) DestroyWindow(h);
    return TRUE;
}
static void show(HWND w) {
    EnumChildWindows(w, kill_child, (LPARAM)w);
    InvalidateRect(w, NULL, TRUE);
    if (!logged) {
        make(w, "STATIC", "Username", 0, 450, 270, 280, 20, 0);
        uedit = make(w, "EDIT", "", WS_BORDER | WS_TABSTOP, 450, 292, 280, 28, 0);
        make(w, "STATIC", "Password", 0, 450, 335, 280, 20, 0);
        pedit = make(w, "EDIT", "", WS_BORDER | WS_TABSTOP | ES_PASSWORD, 450, 357, 280, 28, 0);
        make(w, "BUTTON", "LOG IN", BS_OWNERDRAW | WS_TABSTOP, 450, 410, 280, 40, IDOK);
        SetFocus(uedit);
        layout(w);
        return;
    }
    reload_all();
    if (can(USERS, 'C')) make(w, "BUTTON", "+ New User", BS_OWNERDRAW, 10, 575, 170, 38, 401);
    for (int m = 0, y = 75; m < NMOD; m++) {
        if (!can(m, 'R')) continue;
        make(w, "BUTTON", m == REPORTS ? "Reports" : mods[m].title, BS_OWNERDRAW, 10, y, 170, 38, 100 + m);
        y += 45;
    }
    make(w, "BUTTON", "Log Out", BS_OWNERDRAW, 10, 620, 170, 38, 400);
    if (current == REPORTS) open_reports(w);
    else open_module(w, current);
    layout(w);
}
static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        RECT c;
        GetClientRect(w, &c);
        RECT top = {0, 0, c.right, 60}, stripe = {0, 60, c.right, 66}, side = {0, 66, 190, c.bottom};
        FillRect(dc, &top, purple);
        FillRect(dc, &stripe, yellow);
        if (logged) FillRect(dc, &side, purple);
        SelectObject(dc, big);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, YELLOW);
        TextOutA(dc, 20, 14, "HOSPITAL MANAGEMENT SYSTEM", 26);
        if (logged) {
            char s[300];
            SelectObject(dc, font);
            SetTextColor(dc, WHITE);
            snprintf(s, sizeof s, "Signed in: %s (%s)", user, roles[role]);
            TextOutA(dc, c.right - 320, 22, s, (int)strlen(s));
        }
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *d = (DRAWITEMSTRUCT *)lp;
        char s[64];
        int active = d->CtlID == (UINT)(100 + current) || (d->itemState & ODS_SELECTED);
        FillRect(d->hDC, &d->rcItem, active ? white : yellow);
        FrameRect(d->hDC, &d->rcItem, purple);
        GetWindowTextA(d->hwndItem, s, sizeof s);
        SetBkMode(d->hDC, TRANSPARENT);
        SetTextColor(d->hDC, PURPLE);
        DrawTextA(d->hDC, s, -1, &d->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return TRUE;
    }
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, PURPLE);
        SetBkColor((HDC)wp, WHITE);
        return (LRESULT)white;
    case WM_SIZE: if (GetWindow(w, GW_CHILD)) layout(w); return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = 1186;
        mm->ptMinTrackSize.y = 714;
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (HIWORD(wp) == CBN_SELCHANGE) { role_changed((HWND)lp); return 0; }
        if (HIWORD(wp) != BN_CLICKED) return 0;
        if (id == IDOK && !logged) {
            char u[LEN], p[LEN];
            GetWindowTextA(uedit, u, LEN);
            GetWindowTextA(pedit, p, LEN);
            if (!login(u, p)) { MessageBoxA(w, "Invalid login or inactive account.", "HMS", MB_ICONERROR); return 0; }
            logged = 1;
            current = PAT;
            PostMessageA(w, WM_APP, 0, 0);
        } else if (id >= 100 && id < 100 + NMOD && can(id - 100, 'R')) {
            current = id - 100;
            PostMessageA(w, WM_APP, 0, 0);
        } else if (id == 400) {
            audit("Logout", user, "");
            logged = 0;
            PostMessageA(w, WM_APP, 0, 0);
        } else if (id == 401 && can(USERS, 'C')) {
            current = USERS;
            PostMessageA(w, WM_APP, 0, 0);
        } else if (id == 305) export_report(w);
        else if (id >= 301 && id <= 304) module_command(w, id);
        return 0;
    }
    case WM_APP: show(w); return 0;
    case WM_NOTIFY: module_notify(lp); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(w, msg, wp, lp);
}
int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int nshow) {
    (void)prev; (void)cmd;
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    char *slash = strrchr(path, '\\');
    if (slash) { *slash = 0; SetCurrentDirectoryA(path); }
    INITCOMMONCONTROLSEX ic = { sizeof ic, ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&ic);
    white = CreateSolidBrush(WHITE);
    purple = CreateSolidBrush(PURPLE);
    yellow = CreateSolidBrush(YELLOW);
    font = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, "Segoe UI");
    big = CreateFontA(-26, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, 0, 0, "Segoe UI");
    SetProcessDPIAware();
    load_all();
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = white;
    wc.lpszClassName = "HMSWindow";
    RegisterClassA(&wc);
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rc = {0, 0, 1170, 675};
    AdjustWindowRect(&rc, style, FALSE);
    HWND w = CreateWindowExA(0, wc.lpszClassName, "Hospital Management System", style, CW_USEDEFAULT, CW_USEDEFAULT,
                             rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, inst, NULL);
    show(w);
    (void)nshow;
    ShowWindow(w, SW_SHOWMAXIMIZED);
    MSG m;
    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_F11) toggle_fullscreen(w);
        else if (!IsDialogMessageA(w, &m)) { TranslateMessage(&m); DispatchMessageA(&m); }
    }
    return 0;
}
