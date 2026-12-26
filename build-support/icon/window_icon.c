/*
 * Blood Office runtime window icon installer.
 *
 * ui creates its Win32 window without a class icon, so the taskbar, title bar,
 * and Alt+Tab switcher would otherwise show the generic system icon. This
 * helper starts a short-lived Win32 thread that waits for the process's first
 * visible top-level window, then applies the executable's icon resource
 * (RT_GROUP_ICON id 1, embedded from assets/icon/blood-office.res) as both the
 * big and small window icon via WM_SETICON.
 *
 * On non-Windows targets the function is an empty stub so the package links
 * everywhere Blood's ui toolkit is supported.
 */
#ifdef _WIN32
#include <windows.h>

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

static DWORD WINAPI install_icon_thread(LPVOID param) {
    (void)param;
    HINSTANCE instance = GetModuleHandleW(NULL);
    HICON big = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                  GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    HICON small = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                    GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    if (big == NULL && small == NULL) return 0;
    /* Wait up to ~10 seconds for the main window to be created and shown. */
    for (int attempt = 0; attempt < 400; ++attempt) {
        IconWindowSearch search;
        search.pid = GetCurrentProcessId();
        search.hwnd = NULL;
        EnumWindows(find_process_window, (LPARAM)&search);
        if (search.hwnd != NULL) {
            if (big != NULL) SendMessageW(search.hwnd, WM_SETICON, ICON_BIG, (LPARAM)big);
            if (small != NULL) SendMessageW(search.hwnd, WM_SETICON, ICON_SMALL, (LPARAM)small);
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
#else
void blood_office_install_window_icon(void) {}
#endif
