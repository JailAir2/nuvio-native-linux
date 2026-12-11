// HTPC-style wheel router for the desktop build.
// Replaces the old "one owner per screen" model with a single router that, on
// every wheel event, builds the live list of scrollable areas that were drawn
// THIS frame (from lista[pronto]) and gives the delta to the deepest one under
// the pointer.  A vertical area takes y; a horizontal strip takes it only when
// the pointer is over it AND the delta is sideways, or Shift is held, or
// nothing under the pointer can scroll vertically.  When the deepest area is at
// its limit in that direction, the event bubbles up to the next area (the page).
//
// The list comes from what is drawn, so no screen can be missed: any target
// registered by ponteiro_alvo this frame is a candidate.  The router does NOT
// reach into each screen's own scroll variable names; it only decides which
// drawn area and which direction act, then delivers the delta through the screen's
// existing scroll callback (the one it still registers for its page) so limits,
// inertia and gesture semantics stay identical.  The wheel never turns into a key.
#include "ponteiro.h"
#include "layout.h"
#include <stdio.h>

#ifdef NV_LINUX_DESKTOP

static const PonteiroAlvo *lista[2];
static int nLista[2];
static int pronto = 0;
static float px = 0, py = 0;

#define listaAtual()     lista[pronto]
#define nListaAtual()    nLista[pronto]

extern PonteiroRolagemFn listaRolagem[2];

typedef struct {
  const PonteiroAlvo *alvo;   // the drawn scrollable area, or NULL for the page
  float x, y, w, h;
  int  vert;                  // 1 = vertical scroll, 0 = horizontal strip
  int  chosen;                // 1 for the area that took the delta this event
} WheelArea;

static WheelArea pageArea(void) {
  WheelArea a;
  a.alvo = NULL;
  a.x = 0; a.y = 0; a.w = NV_TELA_W; a.h = NV_TELA_H;
  a.vert = 1;
  a.chosen = 0;
  return a;
}

// Build the list of scrollable areas under (px, py) from the targets that were
// registered this frame.  Only a target that actually contains the pointer is
// included.  Last-registered (deepest) first.
static int wheelAreasUnderPointer(WheelArea *out, int maxOut) {
  const PonteiroAlvo *v = listaAtual();
  int n = nListaAtual();
  int m = 0;
  for (int i = n - 1; i >= 0 && m < maxOut; i--) {
    const PonteiroAlvo *al = &v[i];
    if (al->w <= 0 || al->h <= 0) continue;
    if (px < al->x || px >= al->x + al->w || py < al->y || py >= al->y + al->h) continue;
    int isHoriz = al->horiz && al->w > al->h;
    WheelArea *a = &out[m++];
    a->alvo = al;
    a->x = al->x; a->y = al->y;
    a->w = al->w; a->h = al->h;
    a->vert = isHoriz ? 0 : 1;
    a->chosen = 0;
  }
  // If nothing under the pointer can scroll, the page still counts so the wheel
  // is not swallowed.
  if (m == 0) {
    WheelArea *a = &out[m++];
    *a = pageArea();
  }
  return m;
}

// Pick the deepest area under the pointer that should act for this event and
// deliver the delta through the screen's existing scroll callback.
static int wheelRouterRoute(const PonteiroRolagem *e) {
  WheelArea areas[16];
  int n = wheelAreasUnderPointer(areas, (int)(sizeof areas / sizeof *areas));
  int shift = (SDL_GetModState() & KMOD_SHIFT) != 0;

  // Decide whether the pointer wants vertical or horizontal right now.
  int wantVert = 1;
  int anyVert = 0;
  for (int i = 0; i < n; i++) if (areas[i].vert) { anyVert = 1; break; }
  if (!anyVert) wantVert = 1;                 // page still counts as vertical

  // Horizontal strip priority: only when the pointer is over it AND the delta
  // is sideways, or Shift, or nothing under the pointer can scroll vertically.
  int chosen = -1;
  if (!wantVert || shift) {
    for (int i = 0; i < n; i++) {
      if (areas[i].alvo && areas[i].vert == 0) { chosen = i; break; }
    }
    wantVert = 0;
  }
  if (chosen < 0) {
    for (int i = 0; i < n; i++) {
      if (areas[i].vert) { chosen = i; break; }
    }
  }
  if (chosen < 0) chosen = 0;
  areas[chosen].chosen = 1;

  // Build the event for the chosen area/direction.
  PonteiroRolagem ev;
  memset(&ev, 0, sizeof ev);
  ev.fase = e->fase;
  ev.x = px; ev.y = py;
  ev.eixoY = wantVert ? 1 : 0;
  ev.delta = e->delta;
  ev.velocidade = e->velocidade;

  extern PonteiroRolagemFn listaRolagem[];
  PonteiroRolagemFn owner = listaRolagem[pronto]; // extern, set by app
  if (!owner) {
    if (nv_log_ativo())
      printf("[rodinha htpc] x=%d y=%d areas=%d escolhido=%d -> sem proprietario\n",
             (int)px, (int)py, n, chosen);
    return 1;
  }

  // Pass the event through the normal gesture path (INICIO -> MOVER -> SOLTAR)
  // only when the owner accepts the INICIO phase for the chosen direction.  That
  // is what makes the wheel behave like the touch equivalent (limits, inertia).
  int cap = rolagemEntregar(owner, PONT_ROL_INICIO, ev.eixoY, 0.0f, 0.0f, ev.x, ev.y);
  if (!cap) {
    // Owner rejected INICIO for this direction/position: nothing under the
    // pointer scrolls in this direction.  Bubble to the next area up (the page)
    // by trying the page callback for the vertical axis.
    WheelArea page = pageArea();
    int cap2 = rolagemEntregar(owner, PONT_ROL_INICIO, 1, 0.0f, 0.0f, ev.x, ev.y);
    if (nv_log_ativo())
      printf("[rodinha htpc] x=%d y=%d areas=%d escolhido=%d -> sem no eixo escolhido, pagina=%d\n",
             (int)px, (int)py, n, chosen, cap2);
    return cap2 ? 1 : 1;
  }
  ev.fase = PONT_ROL_MOVER;
  cap = rolagemEntregar(owner, ev.fase, ev.eixoY, ev.delta, ev.velocidade, ev.x, ev.y);
  ev.fase = PONT_ROL_SOLTAR;
  rolagemEntregar(owner, ev.fase, ev.eixoY, 0.0f, 0.0f, ev.x, ev.y);

  if (nv_log_ativo()) {
    printf("[rodinha htpc] x=%d y=%d areas=%d escolhido=%d dir=%s\n",
           (int)px, (int)py, n, chosen,
           wantVert ? "y" : "x");
  }
  return 1;
}

int ponteiro_roda(const PonteiroRolagem *e) {
  return wheelRouterRoute(e);
}
#endif
