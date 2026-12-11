/* Smoke-test helper only (not shipped). Xvfb has /usr/bin/xkbcomp compiled in;
 * this shim rewrites that path to the one in our unprivileged sysroot. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *fix(const char *s, char *buf, size_t n) {
  const char *alt = getenv("XKBCOMP_PATH");
  const char *hit;
  if (!alt || !s || !(hit = strstr(s, "/usr/bin/xkbcomp"))) return s;
  snprintf(buf, n, "%.*s%s%s", (int)(hit - s), s, alt, hit + strlen("/usr/bin/xkbcomp"));
  return buf;
}

void *dlopen(const char *p, int flags) {
  static void *(*real)(const char *, int);
  char buf[4096];
  const char *dir = getenv("XORG_MODULES");
  if (!real) real = dlsym(RTLD_NEXT, "dlopen");
  if (dir && p && !strncmp(p, "/usr/lib/xorg/modules", 21)) {
    snprintf(buf, sizeof buf, "%s%s", dir, p + 21);
    return real(buf, flags);
  }
  return real(p, flags);
}

int system(const char *cmd) {
  static int (*real)(const char *);
  char buf[4096];
  if (!real) real = dlsym(RTLD_NEXT, "system");
  return real(fix(cmd, buf, sizeof buf));
}

int execv(const char *p, char *const a[]) {
  static int (*real)(const char *, char *const[]);
  char buf[4096];
  if (!real) real = dlsym(RTLD_NEXT, "execv");
  return real(fix(p, buf, sizeof buf), a);
}

int execvp(const char *p, char *const a[]) {
  static int (*real)(const char *, char *const[]);
  char buf[4096];
  if (!real) real = dlsym(RTLD_NEXT, "execvp");
  return real(fix(p, buf, sizeof buf), a);
}

int execve(const char *p, char *const a[], char *const e[]) {
  static int (*real)(const char *, char *const[], char *const[]);
  char buf[4096];
  if (!real) real = dlsym(RTLD_NEXT, "execve");
  return real(fix(p, buf, sizeof buf), a, e);
}

int posix_spawn(pid_t *pid, const char *p, const posix_spawn_file_actions_t *fa,
                const posix_spawnattr_t *at, char *const a[], char *const e[]) {
  static int (*real)(pid_t *, const char *, const posix_spawn_file_actions_t *,
                     const posix_spawnattr_t *, char *const[], char *const[]);
  char buf[4096];
  if (!real) real = dlsym(RTLD_NEXT, "posix_spawn");
  return real(pid, fix(p, buf, sizeof buf), fa, at, a, e);
}

int posix_spawnp(pid_t *pid, const char *p, const posix_spawn_file_actions_t *fa,
                 const posix_spawnattr_t *at, char *const a[], char *const e[]) {
  static int (*real)(pid_t *, const char *, const posix_spawn_file_actions_t *,
                     const posix_spawnattr_t *, char *const[], char *const[]);
  char buf[4096];
  if (!real) real = dlsym(RTLD_NEXT, "posix_spawnp");
  return real(pid, fix(p, buf, sizeof buf), fa, at, a, e);
}
