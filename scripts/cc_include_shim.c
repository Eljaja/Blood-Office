/*
 * Tiny clang launcher used in CI (and on full-MSVC Windows hosts where MSVC's
 * intrinsic headers emit __asm__ inside immintrin headers, which Blood's
 * external-package C scanner refuses). Forwards every argument to the sibling
 * clang.exe in the same directory (so Clang's resource-directory prefix is
 * unchanged) and prepends a user -I directory from BLOOD_CC_SHIM_INCLUDE, which
 * Clang searches ahead of all -isystem and driver-injected toolchain headers.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <process.h>

int main(int argc, char **argv) {
    char self[MAX_PATH];
    const char *real_cc = getenv("BLOOD_CC_REAL");
    if (real_cc != NULL && *real_cc != '\0') {
        strcpy(self, real_cc);
    } else {
        if (GetModuleFileNameA(NULL, self, MAX_PATH) == 0) return 2;
        char *slash = strrchr(self, '\\');
        if (slash == NULL) slash = strrchr(self, '/');
        if (slash != NULL) strcpy(slash + 1, "clang.exe");
        else strcpy(self, "clang.exe");
    }

    const char *shim = getenv("BLOOD_CC_SHIM_INCLUDE");
    char flag[2048];
    flag[0] = '\0';
    if (shim != NULL && *shim != '\0') {
        _snprintf(flag, sizeof(flag) - 1, "-I%s", shim);
        flag[sizeof(flag) - 1] = '\0';
    }

    char **args = (char **)calloc((size_t)argc + 4, sizeof(char *));
    if (args == NULL) return 2;
    int k = 0;
    args[k++] = self;
    if (flag[0] != '\0') args[k++] = flag;
    for (int i = 1; i < argc; ++i) args[k++] = argv[i];
    args[k] = NULL;

    const char *logp = getenv("BLOOD_CC_LOG");
    if (logp != NULL && *logp != '\0') {
        FILE *lf = fopen(logp, "a");
        if (lf != NULL) {
            fprintf(lf, "CALL self=%s argc=%d\n", self, argc);
            for (int i = 0; i < argc; ++i) fprintf(lf, "  argv[%d]=[%s]\n", i, argv[i]);
            fclose(lf);
        }
    }

    int rc = _spawnv(_P_WAIT, self, (const char *const *)args);
    free(args);
    return rc;
}
