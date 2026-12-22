#include "app.h"

HWND window;
static UINT dpi = 96;

void invalidate() {
    if (window) InvalidateRect(window, NULL, FALSE);
}

void openUrl(const wchar_t *url) {
    ShellExecuteW(window, L"open", url, NULL, NULL, SW_SHOWNORMAL);
}

static float toDip(int px) {
    return px * 96.f / dpi;
}

static int toPx(float dip) {
    return (int)lroundf(dip * dpi / 96.f);
}

static void resized() {
    RECT rc;
    GetClientRect(window, &rc);
    viewW = toDip(rc.right - rc.left);
    viewH = toDip(rc.bottom - rc.top);
    layoutWidth(viewW, viewH);
    invalidate();
}

static void savePlacement() {
    WINDOWPLACEMENT wp;
    wp.length = sizeof wp;
    if (!GetWindowPlacement(window, &wp)) return;
    RECT r = wp.rcNormalPosition;
    char buf[96];
    snprintf(buf, sizeof buf, "%ld,%ld,%ld,%ld,%d", r.left, r.top, r.right, r.bottom, wp.showCmd == SW_SHOWMAXIMIZED ? 1 : 0);
    prefSet("wp", buf);
}

static bool restorePlacement(int show) {
    long l, t, r, b;
    int maximized;
    if (sscanf(prefStr("wp"), "%ld,%ld,%ld,%ld,%d", &l, &t, &r, &b, &maximized) != 5) return false;
    RECT rect = {l, t, r, b};
    if (r - l < 200 || b - t < 200 || !MonitorFromRect(&rect, MONITOR_DEFAULTTONULL)) return false;
    WINDOWPLACEMENT wp;
    memset(&wp, 0, sizeof wp);
    wp.length = sizeof wp;
    wp.rcNormalPosition = rect;
    wp.showCmd = maximized ? SW_SHOWMAXIMIZED : show;
    return SetWindowPlacement(window, &wp) != 0;
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            hidden();
            return 0;
        }
        resized();
        return 0;
    case WM_DPICHANGED: {
        dpi = HIWORD(wParam);
        RECT *r = (RECT *)lParam;
        SetWindowPos(hwnd, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        resized();
        return 0;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO *info = (MINMAXINFO *)lParam;
        info->ptMinTrackSize.x = toPx(420);
        info->ptMinTrackSize.y = toPx(480);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (canvasOpen(&screenCanvas, (UINT)(rc.right - rc.left), (UINT)(rc.bottom - rc.top), dpi / 96.f)) {
            canvas = &screenCanvas;
            paintAll();
            GdipFlush(screenCanvas.graphics, FlushIntentionSync);
            BitBlt(ps.hdc, 0, 0, rc.right - rc.left, rc.bottom - rc.top, screenCanvas.dc, 0, 0, SRCCOPY);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        if (keyboardFocus) {
            keyboardFocus = false;
            invalidate();
        }
        downAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
        return 0;
    case WM_MOUSEMOVE:
        if (GetCapture() == hwnd) moveAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == hwnd) {
            upAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        downTarget = -1;
        return 0;
    case WM_KEYDOWN:
        if (handleKey(wParam)) return 0;
        break;
    case WM_TIMER:
        KillTimer(hwnd, wParam);
        if (wParam == TIMER_CLOCK) {
            timerOn = false;
            run();
        } else if (wParam == TIMER_SELFTEST && selftestMode) {
            selftestRun();
        } else if (wParam == TIMER_STORE) {
            storePoll();
        }
        return 0;
    case WM_ACTIVATE:
        focusChanged(LOWORD(wParam) != WA_INACTIVE && !HIWORD(wParam));
        break;
    case WM_SETTINGCHANGE:
        if (wParam == SPI_SETHIGHCONTRAST || (lParam && wcscmp((const wchar_t *)lParam, L"ImmersiveColorSet") == 0)) {
            applyTheme();
            invalidate();
        }
        break;
    case WM_THEMECHANGED:
        applyTheme();
        invalidate();
        break;
    case WM_GENERATED:
        generated((Job *)lParam);
        return 0;
    case WM_QUERYENDSESSION:
        game_pause(&game, nowMs());
        saveGame();
        savePlacement();
        prefsFlush();
        return TRUE;
    case WM_CLOSE:
        game_pause(&game, nowMs());
        saveGame();
        savePlacement();
        prefsFlush();
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    prefsOpen();
    loadTexts();
    restoreState();
    if (!graphicsOpen()) return 1;
    applyTheme();

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    wc.hIconSm = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = L"BareSudoku";
    RegisterClassExW(&wc);

    selftestMode = getenv("BARESUDOKU_SELFTEST");
    const char *size = getenv("BARESUDOKU_SHOT_SIZE");
    if (size && sscanf(size, "%fx%f", &shotW, &shotH) != 2) shotW = shotH = 0;
    HDC screen = GetDC(NULL);
    dpi = (UINT)GetDeviceCaps(screen, LOGPIXELSX);
    ReleaseDC(NULL, screen);
    float clientW = shotW > 0 ? shotW : 1100, clientH = shotH > 0 ? shotH : 760;
    RECT rect = {0, 0, toPx(clientW), toPx(clientH)};
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRectEx(&rect, style, FALSE, 0);
    window = CreateWindowExW(0, L"BareSudoku", text[S_TITLE], style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, instance, NULL);
    if (!window) return 1;
    dpi = GetDpiForWindow(window);
    applyTitleBar();
    if (selftestMode || !restorePlacement(show)) ShowWindow(window, show);
    UpdateWindow(window);
    resized();
    shown();
    storeCheckLicense();
    if (selftestMode) selftestNext(800);

    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
        prefsFlush();
    }
    prefsFlush();
    return 0;
}
