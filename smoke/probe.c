/* Replica o caminho de rede do app (rede.c + rede_pedido.inc) num programa
 * separado: dlsym libcurl.so.4, mesmas constantes numericas, mesmas opcoes e
 * mesma ordem. Imprime o retorno de CADA setopt e o CURLcode do perform. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

static void *(*c_init)(void);
static int   (*c_setopt)(void *, int, ...);
static int   (*c_perform)(void *);
static void  (*c_cleanup)(void *);
static int   (*c_global)(long);
static void *(*c_slist_append)(void *, const char *);
static void  (*c_slist_free)(void *);
static int   (*c_getinfo)(void *, int, ...);
static const char *(*c_version)(void);
static const char *(*c_easy_strerror)(int);

#define OPT_URL             10002
#define OPT_WRITEFUNCTION   20011
#define OPT_WRITEDATA       10001
#define OPT_FOLLOWLOCATION     52
#define OPT_SSL_VERIFYPEER     64
#define OPT_SSL_VERIFYHOST     81
#define OPT_USERAGENT       10018
#define OPT_ACCEPT_ENCODING 10102
#define OPT_NOSIGNAL          99
#define OPT_HTTPHEADER      10023
#define OPT_NOBODY             44
#define OPT_POSTFIELDS      10015
#define OPT_CUSTOMREQUEST   10036
#define OPT_HEADERFUNCTION  20079
#define OPT_HEADERDATA      10029
#define OPT_TIMEOUT_MS        155
#define OPT_CONNECTTIMEOUT_MS 156
#define OPT_NOPROGRESS         43
#define OPT_XFERINFOFUNCTION 20219
#define OPT_XFERINFODATA     10057
#define OPT_TCP_KEEPALIVE     213
#define OPT_TCP_KEEPIDLE      214
#define OPT_TCP_KEEPINTVL     215
#define OPT_ERRORBUFFER     10010
#define OPT_POSTFIELDSIZE 60
#define OPT_PROTOCOLS 181
#define OPT_HTTPGET 80

static char erroBuf[256];
static long corpoBytes;

static size_t receber(void *p, size_t sz, size_t n, void *u) {
  (void)u; corpoBytes += sz * n;
  fwrite(p, sz, n, stdout);
  return sz * n;
}
static int vigiar(void *u, long long a, long long b, long long c, long long d) {
  (void)u; (void)a; (void)b; (void)c; (void)d; return 0;
}

static int nErr;
#define OPT(op, val) do { int _r = c_setopt(h, (op), (val)); \
  printf("  setopt %-22s = %d%s\n", #op, _r, _r ? "  <== FALHOU" : ""); \
  if (_r) nErr++; } while (0)

int main(int argc, char **argv) {
  const char *url = argc > 1 ? argv[1] : "https://api.nuvio.tv/auth/v1/token?grant_type=password";
  const char *body = argc > 2 ? argv[2] : "{\"email\":\"a@b.c\",\"password\":\"x\"}";
  void *h, *lista = NULL;
  int r;

  void *lib = dlopen("libcurl.so.4", RTLD_NOW);
  if (!lib) { printf("dlopen libcurl.so.4 FALHOU: %s\n", dlerror()); return 1; }
  *(void **)(&c_init) = dlsym(lib, "curl_easy_init");
  *(void **)(&c_setopt) = dlsym(lib, "curl_easy_setopt");
  *(void **)(&c_perform) = dlsym(lib, "curl_easy_perform");
  *(void **)(&c_cleanup) = dlsym(lib, "curl_easy_cleanup");
  *(void **)(&c_global) = dlsym(lib, "curl_global_init");
  *(void **)(&c_slist_append) = dlsym(lib, "curl_slist_append");
  *(void **)(&c_slist_free) = dlsym(lib, "curl_slist_free_all");
  *(void **)(&c_getinfo) = dlsym(lib, "curl_easy_getinfo");
  *(void **)(&c_version) = dlsym(lib, "curl_version");
  *(void **)(&c_easy_strerror) = dlsym(lib, "curl_easy_strerror");
  printf("libcurl: %s\n", c_version ? c_version() : "?");
  printf("global_init(3) = %d\n", c_global ? c_global(3) : -99);

  h = c_init();
  if (!h) { printf("curl_easy_init devolveu NULL\n"); return 1; }
  printf("url=%s\n", url);
  OPT(OPT_URL, url);
  OPT(OPT_FOLLOWLOCATION, 0L);
  OPT(OPT_PROTOCOLS, 3L);
  OPT(OPT_TIMEOUT_MS, 25000L);
  OPT(OPT_CONNECTTIMEOUT_MS, 10000L);
  OPT(OPT_NOSIGNAL, 1L);
  OPT(OPT_SSL_VERIFYPEER, 1L);
  OPT(OPT_SSL_VERIFYHOST, 2L);
  OPT(OPT_USERAGENT, "Nuvio/1.8");
  OPT(OPT_ACCEPT_ENCODING, "");
  lista = c_slist_append(lista, "apikey: sb_publishable_1Clq8rlTVACkdcZuqr6_AD__xUUC_EN");
  lista = c_slist_append(lista, "Authorization: Bearer sb_publishable_1Clq8rlTVACkdcZuqr6_AD__xUUC_EN");
  lista = c_slist_append(lista, "Content-Type: application/json");
  OPT(OPT_HTTPHEADER, lista);
  OPT(OPT_NOBODY, 0L);
  OPT(OPT_CUSTOMREQUEST, "POST");
  OPT(OPT_POSTFIELDSIZE, (long)strlen(body));
  OPT(OPT_POSTFIELDS, body);
  OPT(OPT_WRITEFUNCTION, receber);
  OPT(OPT_WRITEDATA, NULL);
  OPT(OPT_HEADERDATA, NULL);
  OPT(OPT_XFERINFOFUNCTION, vigiar);
  OPT(OPT_XFERINFODATA, NULL);
  OPT(OPT_NOPROGRESS, 0L);
  OPT(OPT_ERRORBUFFER, erroBuf);

  printf("--- setopts falhados: %d ---\n", nErr);
  r = c_perform(h);
  printf("\n--- perform=%d (%s) bytes=%ld errbuf=\"%s\" ---\n", r,
         c_easy_strerror ? c_easy_strerror(r) : "?", corpoBytes, erroBuf);
  if (c_getinfo) {
    long st = 0;
    c_getinfo(h, 2097154, &st);
    printf("HTTP=%ld\n", st);
  }
  c_cleanup(h);
  return r;
}
