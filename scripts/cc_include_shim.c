/*
 * Tiny clang launcher used in CI (and on full-MSVC Windows hosts where MSVC's
 * intrinsic headers emit __asm__ inside immintrin headers, which Blood's
 * external-package C scanner refuses). Invokes the real clang.exe via an
 * explicitly quoted CreateProcessW command line and prepends a user -I directory
 * from BLOOD_CC_SHIM_INCLUDE, searched ahead of toolchain system headers.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void append_quoted(wchar_t *dst, size_t *pos, size_t cap, const wchar_t *s) {
    if (*pos + 2 >= cap) return;
    dst[(*pos)++] = L' ';
    dst[(*pos)++] = L'"';
    for (const wchar_t *p = s; *p; ++p) {
        if (*pos + 4 >= cap) break;
        if (*p == L'"' || *p == L'\\') dst[(*pos)++] = L'\\';
        dst[(*pos)++] = *p;
    }
    dst[(*pos)++] = L'"';
    dst[*pos] = 0;
}

int main(int argc, char **argv) {
    const char *real_cc = getenv("BLOOD_CC_REAL");
    char narrow[MAX_PATH];
    if (real_cc != NULL && *real_cc != '\0') {
        strncpy(narrow, real_cc, sizeof(narrow) - 1);
        narrow[sizeof(narrow) - 1] = 0;
    } else {
        if (GetModuleFileNameA(NULL, narrow, MAX_PATH) == 0) return 2;
        char *slash = strrchr(narrow, '\\');
        if (slash == NULL) slash = strrchr(narrow, '/');
        if (slash != NULL) strcpy(slash + 1, "clang.exe");
        else strcpy(narrow, "clang.exe");
    }

    const char *shim = getenv("BLOOD_CC_SHIM_INCLUDE");
    size_t cap = 262144;
    wchar_t *cmd = (wchar_t *)calloc(cap, sizeof(wchar_t));
    wchar_t *real_w = (wchar_t *)calloc(MAX_PATH + 4, sizeof(wchar_t));
    wchar_t *flag_w = (wchar_t *)calloc(MAX_PATH + 16, sizeof(wchar_t));
    if (cmd == NULL || real_w == NULL || flag_w == NULL) return 2;
    MultiByteToWideChar(CP_UTF8, 0, narrow, -1, real_w, MAX_PATH + 4);
    size_t pos = 0;
    cmd[pos++] = L'"';
    wcscpy(cmd + pos, real_w);
    pos = wcslen(cmd);
    cmd[pos++] = L'"';
    cmd[pos] = 0;

    if (shim != NULL && *shim != '\0') {
        size_t flen = strlen(shim) + 3;
        char *fn = (char *)calloc(flen, 1);
        snprintf(fn, flen, "-I%s", shim);
        MultiByteToWideChar(CP_UTF8, 0, fn, -1, flag_w, (int)(MAX_PATH + 16));
        append_quoted(cmd, &pos, cap, flag_w);
        free(fn);
    }

    for (int i = 1; i < argc; ++i) {
        int wlen = MultiByteToWideChar(CP_UTF8, 0, argv[i], -1, NULL, 0);
        if (wlen <= 0) continue;
        wchar_t *warg = (wchar_t *)calloc((size_t)wlen + 2, sizeof(wchar_t));
        MultiByteToWideChar(CP_UTF8, 0, argv[i], -1, warg, wlen);
        append_quoted(cmd, &pos, cap, warg);
        free(warg);
    }

    STARTUPINFOW si;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    memset(&pi, 0, sizeof(pi));
    if (!CreateProcessW(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        fprintf(stderr, "cc_include_shim: CreateProcessW failed (%lu)\n", GetLastError());
        return 1;
    }
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    return (int)code;
}
