#ifdef _WIN32
#include <windows.h>

static BOOL g_dark_mode = TRUE;

typedef HRESULT (WINAPI *pfnDwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);

typedef struct IconWindowSearch {
    DWORD pid;
    HWND hwnd;
} IconWindowSearch;

static BOOL CALLBACK find_process_window(HWND hwnd, LPARAM lparam) {
    IconWindowSearch *search = (IconWindowSearch *)lparam;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != search->pid) return TRUE;
    if (!IsWindowVisible(hwnd)) return TRUE;
    if (GetWindow(hwnd, GW_OWNER) != NULL) return TRUE;
    search->hwnd = hwnd;
    return FALSE;
}

static HWND find_main_hwnd(void) {
    IconWindowSearch search;
    search.pid = GetCurrentProcessId();
    search.hwnd = NULL;
    EnumWindows(find_process_window, (LPARAM)&search);
    return search.hwnd;
}

static void apply_dwm_theme(HWND hwnd, BOOL dark) {
    if (!hwnd) return;
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    if (dwm) {
        pfnDwmSetWindowAttribute fn = (pfnDwmSetWindowAttribute)(void *)GetProcAddress(dwm, "DwmSetWindowAttribute");
        if (fn) {
            BOOL val = dark ? TRUE : FALSE;
            COLORREF cap = dark ? 0x00000000 : 0x00FFFFFF;
            COLORREF txt = dark ? 0x00FFFFFF : 0x00000000;
            fn(hwnd, 20, &val, sizeof(val));
            fn(hwnd, 19, &val, sizeof(val));
            fn(hwnd, 35, &cap, sizeof(cap));
            fn(hwnd, 36, &txt, sizeof(txt));
        }
        FreeLibrary(dwm);
    }
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    RedrawWindow(hwnd, NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW);
}

static DWORD WINAPI install_icon_thread(LPVOID param) {
    (void)param;
    HINSTANCE instance = GetModuleHandleW(NULL);
    HICON big = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                  GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    HICON small = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                    GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    for (int attempt = 0; attempt < 400; ++attempt) {
        HWND hwnd = find_main_hwnd();
        if (hwnd != NULL) {
            if (big != NULL) SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)big);
            if (small != NULL) SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)small);
            apply_dwm_theme(hwnd, g_dark_mode);
            return 0;
        }
        Sleep(25);
    }
    return 0;
}

void blood_office_install_window_icon(void) {
    HANDLE thread = CreateThread(NULL, 0, install_icon_thread, NULL, 0, NULL);
    if (thread != NULL) CloseHandle(thread);
}

void blood_office_set_dark_titlebar(int dark) {
    g_dark_mode = dark ? TRUE : FALSE;
    HWND hwnd = find_main_hwnd();
    if (hwnd != NULL) {
        apply_dwm_theme(hwnd, g_dark_mode);
    }
}
#else
void blood_office_install_window_icon(void) {}
void blood_office_set_dark_titlebar(int dark) { (void)dark; }
#endif

#ifndef __APPLE__
void blood_office_zoom_window(void) {}
#endif
