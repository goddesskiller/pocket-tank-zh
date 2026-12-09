/* win_compat.h — Minimal POSIX shims for building Pocket Tank PC simulator on MinGW-w64/UCRT64 */
#ifndef POCKET_TANK_WIN_COMPAT_H
#define POCKET_TANK_WIN_COMPAT_H
#ifdef _WIN32

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <direct.h>
#include <malloc.h>
#include <io.h>
#include <sys/stat.h>

static inline int pt_win_setenv(const char *name, const char *value, int overwrite) {
    if (!overwrite && getenv(name)) return 0;
    return _putenv_s(name, value ? value : "");
}
#define setenv(n, v, o) pt_win_setenv((n), (v), (o))

static inline int pt_win_unsetenv(const char *name) {
    return _putenv_s(name, "");
}
#define unsetenv(n) pt_win_unsetenv((n))

static inline int pt_win_mkdir(const char *path, int mode) {
    (void)mode;
    return _mkdir(path);
}
#define mkdir(p, m) pt_win_mkdir((p), (m))

static inline int pt_win_posix_memalign(void **memptr, size_t alignment, size_t size) {
    void *p = _aligned_malloc(size, alignment);
    if (!p) return ENOMEM;
    *memptr = p;
    return 0;
}
#define posix_memalign(p, a, s) pt_win_posix_memalign((p), (a), (s))

static inline char *pt_win_mkdtemp(char *tmpl) {
    static unsigned s_seq = 1;
    size_t len = strlen(tmpl);
    if (len < 6) { errno = EINVAL; return NULL; }
    for (int tries = 0; tries < 256; tries++) {
        snprintf(tmpl + len - 6, 7, "%06u", (s_seq++ * 2654435761u) % 1000000u);
        if (_mkdir(tmpl) == 0) return tmpl;
    }
    errno = EEXIST;
    return NULL;
}
#define mkdtemp(t) pt_win_mkdtemp((t))

/* Stub POSIX process helpers used only by optional fork-based debug hunts */
#include <fcntl.h>
static inline int pt_win_pipe(int fd[2]) { return _pipe(fd, 4096, _O_BINARY); }
#define pipe(fd) pt_win_pipe((fd))
static inline int pt_win_fork(void) { errno = ENOSYS; return -1; }
#define fork() pt_win_fork()
static inline int pt_win_waitpid(int pid, int *status, int options) {
    (void)pid; (void)options; if (status) *status = 0; return -1;
}
#define waitpid(p, s, o) pt_win_waitpid((p), (s), (o))
#ifndef WIFEXITED
#define WIFEXITED(s) (1)
#endif
#ifndef WEXITSTATUS
#define WEXITSTATUS(s) ((s) & 0xff)
#endif

#include <time.h>
static inline struct tm *pt_win_gmtime_r(const time_t *t, struct tm *res) {
    return gmtime_s(res, t) == 0 ? res : NULL;
}
#define gmtime_r(t, r) pt_win_gmtime_r((t), (r))
static inline struct tm *pt_win_localtime_r(const time_t *t, struct tm *res) {
    return localtime_s(res, t) == 0 ? res : NULL;
}
#define localtime_r(t, r) pt_win_localtime_r((t), (r))
#define timegm(tm) _mkgmtime((tm))

#endif
#endif
