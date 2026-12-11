// Ponteiro do Magic Remote / mouse no Desktop — estado, alvos por camada e
// entrega de eventos (mouse, toque, roda). Tables pontuam / intercam locais.
#ifndef NV_PTR_H
#define NV_PTR_H 1

#include <SDL.h>
#include <stdint.h>
#include <stddef.h>

// Alvo registrado por camada (ver ponteiro.c). Coordenadas reais; o layout
// (SDL_WINDOWEVENT_SIZE_CHANGED) garante que o quadro fica coerente.
typedef struct {
  float x, y, w, h;
  int  focar, arrasta, horiz;
  void *a, *b;
} PonteiroAlvo;

// Chamada de rolagem por camada. INICIO/MOVER/SOLTAR/... sao os eventos de
// arraste; a roda entrega delta em pixels (negativo = para cima/esquerda).
typedef void (*PonteiroRolagemFn)(const struct PonteiroRolagem *e);

typedef struct {
  int fase;          // PONT_ROL_*
  int eixoY;         // 1 = vertical, 0 = horizontal
  float delta;
  float velocidade;
  float x, y;
} PonteiroRolagem;

// Alvos de clique: o focar recebe, o ativar confirma.
typedef void (*PonteiroFn)(void *a, void *b);

// Abertura/sessao (nao reinicia o cursor do sistema).
void ponteiro_abrir_sessao(void);
void ponteiro_fechar_sessao(void);

// Alta dos eventos dele (mouse move/button/wheel, toque). Devolve 1 se o
// evento foi consumido pelo ponteiro.
int  ponteiro_evento(const SDL_Event *e, void (*entregar)(const SDL_Event *));

// Uma vez por quadro, antes do desenho: zera a lista da proxima camada e
// avalia a inatividade do cursor.
void ponteiro_quadro(Uint32 agora);

// Desenha o cursor por ultimo, fecha o quadro.
void ponteiro_desenhar(void);

// Alvos por camada (x,y,w,h).
void ponteiro_alvo(float x, float y, float w, float h,
                   PonteiroFn focar, PonteiroFn ativar, void *a, void *b);
void ponteiro_alvo_faixa(float x, float y, float w, float h,
                         float y0, float y1,
                         PonteiroFn focar, PonteiroFn ativar, void *a, void *b);
void ponteiro_alvo_horizontal(void);
void ponteiro_alvo_arrastavel(void);
void ponteiro_alvo_segurar(PonteiroFn focar);
void ponteiro_camada(void);

// Registro de rolagem continuada para a camada atual.
void ponteiro_rolagem(PonteiroRolagemFn fn);
// Registro de botao direito para a camada atual.
void ponteiro_menu_direito(PonteiroFn fn);

// Foco veio do hover (nao de tecla/ok): usada por listas verticais para nao
// rolar so por passar o mouse.
int  ponteiro_foco_hover(void);

// Indice do alvo sob o ponteiro (ultimo quadro) ou -1.
int  ponteiro_achar(const PonteiroAlvo *v, int n, float x, float y);

// Geometria do alvo atual (0 quando nao ha camada com alvo).
float ponteiro_x(void);
float ponteiro_y(void);
int   ponteiro_horiz(void);
void *ponteiro_a(void);
void *ponteiro_b(void);

// Fases do gesto de rolagem / arraste.
#define PONT_ROL_INICIO   1
#define PONT_ROL_MOVER    2
#define PONT_ROL_SOLTAR   3
#define PONT_ROL_INERCIA  4
#define PONT_ROL_FIM      5
#define PONT_ROL_CANCELAR 6

// Interno de ponteiro.c: entrega um evento de rolagem pelo caminho normal de
// gesto (INICIO/MOVER/SOLTAR/...).  Usado pelo roteador da roda para manter
// limite, inercia e semantica de gesto idênticas ao equivalente de toque.
int  rolagemEntregar(PonteiroRolagemFn fn, int fase, int eixoY, float delta,
                     float velocidade, float x, float y);

#endif
