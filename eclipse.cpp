#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <shellapi.h>
#include <psapi.h>

#define TRAY_ICON_ID 1
#define WM_TRAYICON (WM_USER + 1)
#define MENU_EXIT 1000
#define MENU_BRIGHTNESS_BASE 100

#define ENFORCE_TIMER_ID 2
#define ENFORCE_INTERVAL_MS 2000

#define APP_MAX_MONITORS 32

struct AppState {
    HWND overlayWindows[APP_MAX_MONITORS];
    int numMonitors;
    int currentBrightness;
    HMENU hMenu;
    WORD originalRamp[3][256];
    BOOL rampSaved;
};

void SaveOriginalGamma(AppState* state) {
    if (state->rampSaved) return;
    HDC hdc = GetDC(NULL);
    if (hdc) {
        if (GetDeviceGammaRamp(hdc, state->originalRamp)) {
            state->rampSaved = TRUE;
        }
        ReleaseDC(NULL, hdc);
    }
}

void RestoreOriginalGamma(AppState* state) {
    if (!state->rampSaved) return;
    HDC hdc = GetDC(NULL);
    if (hdc) {
        SetDeviceGammaRamp(hdc, state->originalRamp);
        ReleaseDC(NULL, hdc);
    }
}

void ApplyGammaBrightness(AppState* state) {
    if (!state->rampSaved) return;

    WORD currentRamp[3][256];
    int targetGamma = state->currentBrightness;
    if (targetGamma < 50) targetGamma = 50;
    
    double factor = targetGamma / 100.0;

    for (int i = 0; i < 256; i++) {
        currentRamp[0][i] = (WORD)(state->originalRamp[0][i] * factor);
        currentRamp[1][i] = (WORD)(state->originalRamp[1][i] * factor);
        currentRamp[2][i] = (WORD)(state->originalRamp[2][i] * factor);
    }

    HDC hdc = GetDC(NULL);
    if (hdc) {
        SetDeviceGammaRamp(hdc, currentRamp);
        ReleaseDC(NULL, hdc);
    }
}

void DestroyOverlays(AppState* state) {
    for (int i = 0; i < state->numMonitors; ++i) {
        if (state->overlayWindows[i]) {
            DestroyWindow(state->overlayWindows[i]);
            state->overlayWindows[i] = NULL;
        }
    }
    state->numMonitors = 0;
}

BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdcMonitor, LPRECT lprcMonitor, LPARAM dwData) {
    (void)hMonitor;
    (void)hdcMonitor;

    AppState* state = (AppState*)dwData;
    if (state->numMonitors >= APP_MAX_MONITORS) return TRUE;
    if (!lprcMonitor) return TRUE;

    int x = lprcMonitor->left;
    int y = lprcMonitor->top;
    int width = lprcMonitor->right - lprcMonitor->left;
    int height = lprcMonitor->bottom - lprcMonitor->top;

    HWND hwndOverlay = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        L"EclipseOverlayClass",
        L"",
        WS_POPUP,
        x, y, width, height,
        NULL, NULL, GetModuleHandle(NULL), NULL
    );

    if (hwndOverlay) {
        state->overlayWindows[state->numMonitors++] = hwndOverlay;
    }

    return TRUE;
}

void CreateOverlays(AppState* state) {
    DestroyOverlays(state);
    EnumDisplayMonitors(NULL, NULL, MonitorEnumProc, (LPARAM)state);
}

void UpdateOverlaysAlpha(AppState* state) {
    BYTE alpha = 0;
    if (state->currentBrightness < 50) {
        alpha = (BYTE)(255 * (50 - state->currentBrightness) / 50);
    }
    
    for (int i = 0; i < state->numMonitors; ++i) {
        if (state->overlayWindows[i]) {
            if (state->currentBrightness >= 50) {
                ShowWindow(state->overlayWindows[i], SW_HIDE);
            } else {
                SetLayeredWindowAttributes(state->overlayWindows[i], 0, alpha, LWA_ALPHA);
                ShowWindow(state->overlayWindows[i], SW_SHOWNOACTIVATE);
                SetWindowPos(state->overlayWindows[i], HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }
        }
    }
}

void AddTrayIcon(HWND hwnd) {
    NOTIFYICONDATAW nid = {0};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_ID;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    // Load custom icon from resource 101
    nid.hIcon = LoadIconW(GetModuleHandle(NULL), MAKEINTRESOURCEW(101));
    lstrcpynW(nid.szTip, L"Eclipse: 100%", ARRAYSIZE(nid.szTip));
    Shell_NotifyIconW(NIM_ADD, &nid);
}

void UpdateTrayIconTip(HWND hwnd, AppState* state) {
    NOTIFYICONDATAW nid = {0};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_ID;
    nid.uFlags = NIF_TIP;
    wsprintfW(nid.szTip, L"Eclipse: %d%%", state->currentBrightness);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void RemoveTrayIcon(HWND hwnd) {
    NOTIFYICONDATAW nid = {0};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_ID;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

void ShowContextMenu(HWND hwnd, AppState* state) {
    POINT pt;
    if (!GetCursorPos(&pt)) return;

    state->hMenu = CreatePopupMenu();
    if (!state->hMenu) return;

    for (int i = 100; i >= 10; i -= 10) {
        UINT flags = MF_STRING;
        if (i == state->currentBrightness) {
            flags |= MF_CHECKED;
        }
        
        wchar_t buf[32];
        wsprintfW(buf, L"%d%%", i);
        AppendMenuW(state->hMenu, flags, MENU_BRIGHTNESS_BASE + i, buf);
    }
    
    AppendMenuW(state->hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(state->hMenu, MF_STRING, MENU_EXIT, L"Exit");

    SetForegroundWindow(hwnd);
    TrackPopupMenu(state->hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(state->hMenu);
    state->hMenu = NULL;
    PostMessageW(hwnd, WM_NULL, 0, 0);
}

LRESULT CALLBACK MessageWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    AppState* state = NULL;
    if (uMsg == WM_CREATE) {
        CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
        state = (AppState*)cs->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)state);
        AddTrayIcon(hwnd);
        return 0;
    } else {
        state = (AppState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    }

    if (!state) return DefWindowProcW(hwnd, uMsg, wParam, lParam);

    switch (uMsg) {
        case WM_TIMER:
            if (wParam == ENFORCE_TIMER_ID && state->currentBrightness < 100) {
                // Windows occasionally resets the hardware gamma LUT in the background 
                // (e.g., when a UAC prompt closes or a fullscreen game minimizes).
                // We re-apply our gamma curve constantly on a super lightweight 2-second timer 
                // to permanently enforce the dim state.
                ApplyGammaBrightness(state);
            }
            return 0;

        case WM_TRAYICON:
            if (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP) {
                ShowContextMenu(hwnd, state);
            }
            return 0;

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            if (wmId == MENU_EXIT) {
                DestroyWindow(hwnd);
            } else if (wmId >= MENU_BRIGHTNESS_BASE + 10 && wmId <= MENU_BRIGHTNESS_BASE + 100) {
                state->currentBrightness = wmId - MENU_BRIGHTNESS_BASE;
                ApplyGammaBrightness(state);
                UpdateOverlaysAlpha(state);
                UpdateTrayIconTip(hwnd, state);
                EmptyWorkingSet(GetCurrentProcess());
            }
            return 0;
        }

        case WM_DISPLAYCHANGE:
            state->rampSaved = FALSE;
            SaveOriginalGamma(state);
            ApplyGammaBrightness(state);
            CreateOverlays(state);
            UpdateOverlaysAlpha(state);
            EmptyWorkingSet(GetCurrentProcess());
            return 0;

        case WM_ENDSESSION:
            KillTimer(hwnd, ENFORCE_TIMER_ID);
            RestoreOriginalGamma(state);
            DestroyOverlays(state);
            RemoveTrayIcon(hwnd);
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, ENFORCE_TIMER_ID);
            RestoreOriginalGamma(state);
            DestroyOverlays(state);
            RemoveTrayIcon(hwnd);
            PostQuitMessage(0);
            return 0;
            
        default:
            break;
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    // Enforce strictly one instance of the application
    HANDLE hMutex = CreateMutexW(NULL, TRUE, L"VecnaEclipseSingleInstanceMutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        // App is already running, exit silently
        CloseHandle(hMutex);
        return 0;
    }

    WNDCLASSW wcOverlay = {0};
    wcOverlay.lpfnWndProc = DefWindowProcW;
    wcOverlay.hInstance = hInstance;
    // Layered windows ignore hbrBackground when SetLayeredWindowAttributes LWA_ALPHA is used
    // and no LWA_COLORKEY is set, but to ensure black dimming, it's safer to provide it.
    wcOverlay.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wcOverlay.lpszClassName = L"EclipseOverlayClass";
    if (!RegisterClassW(&wcOverlay)) return 1;

    WNDCLASSW wcMsg = {0};
    wcMsg.lpfnWndProc = MessageWndProc;
    wcMsg.hInstance = hInstance;
    wcMsg.lpszClassName = L"EclipseMessageClass";
    if (!RegisterClassW(&wcMsg)) {
        UnregisterClassW(L"EclipseOverlayClass", hInstance);
        return 1;
    }

    AppState state = {0};
    state.currentBrightness = 100;
    
    SaveOriginalGamma(&state);

    HWND hwndMessage = CreateWindowExW(
        0,
        L"EclipseMessageClass",
        L"EclipseMessageWindow",
        0, 0, 0, 0, 0,
        HWND_MESSAGE, NULL, hInstance, &state
    );

    if (!hwndMessage) {
        UnregisterClassW(L"EclipseMessageClass", hInstance);
        UnregisterClassW(L"EclipseOverlayClass", hInstance);
        return 1;
    }

    CreateOverlays(&state);
    UpdateOverlaysAlpha(&state);

    // Start background enforcer timer
    SetTimer(hwndMessage, ENFORCE_TIMER_ID, ENFORCE_INTERVAL_MS, NULL);

    EmptyWorkingSet(GetCurrentProcess());

    MSG msg;
    BOOL bRet;
    while ((bRet = GetMessageW(&msg, NULL, 0, 0)) != 0) {
        if (bRet == -1) {
            if (hwndMessage) {
                DestroyWindow(hwndMessage);
                hwndMessage = NULL;
            }
            break;
        } else {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    UnregisterClassW(L"EclipseMessageClass", hInstance);
    UnregisterClassW(L"EclipseOverlayClass", hInstance);

    if (hMutex) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
    }

    return (int)msg.wParam;
}
