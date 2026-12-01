/* libtinfo.so.5 compatibility shim for the FreeBASIC 1.10.1 linux-x86_64 binary.
 *
 * The prebuilt fbc is linked against libtinfo.so.5 with the symbol version
 * NCURSES_TINFO_5.0.19991023. Modern distros (Debian 12+, Ubuntu 24.04+) only
 * ship libtinfo.so.6, so fbc fails with:
 *   error while loading shared libraries: libtinfo.so.5
 * fbc only needs 5 termcap functions and 4 globals. This shim exports them
 * under the old version tag and forwards the functions to libtinfo.so.6.
 *
 * Build:  see build_shim.sh.  Use:  LD_LIBRARY_PATH=<dir with libtinfo.so.5> fbc ...
 * Simpler alternative if your distro still has it: apt install libtinfo5 / libncurses5.
 */
#include <dlfcn.h>
static void *h;
static void *L(const char *s) { if (!h) h = dlopen("libtinfo.so.6", RTLD_NOW | RTLD_GLOBAL); return dlsym(h, s); }
int   tgetflag(const char *a)                  { return ((int (*)(const char *))L("tgetflag"))(a); }
int   tgetent(char *b, const char *n)          { return ((int (*)(char *, const char *))L("tgetent"))(b, n); }
int   tputs(const char *s, int a, int (*f)(int)) { return ((int (*)(const char *, int, int (*)(int)))L("tputs"))(s, a, f); }
char *tgoto(const char *c, int a, int b)       { return ((char *(*)(const char *, int, int))L("tgoto"))(c, a, b); }
char *tgetstr(const char *i, char **a)         { return ((char *(*)(const char *, char **))L("tgetstr"))(i, a); }
char *UP, *BC; char PC; short ospeed;
