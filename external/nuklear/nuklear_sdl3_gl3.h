/*
 * nuklear_sdl3_gl3.h
 * Backend C11 di integrazione per Nuklear con SDL3 e OpenGL 3.3 Core Profile (GLAD).
 */
#ifndef NUKLEAR_SDL3_GL3_H
#define NUKLEAR_SDL3_GL3_H

#include <stdbool.h>
#include <SDL3/SDL.h>

/*
 * Configurazione delle feature di Nuklear condivisa da tutte le unita' di compilazione
 * per garantire lo stesso layout di memoria di `struct nk_context`.
 */
#ifndef NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_FIXED_TYPES
#endif
#ifndef NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_IO
#endif
#ifndef NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_STANDARD_VARARGS
#endif
#ifndef NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#endif
#ifndef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#endif
#ifndef NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_FONT_BAKING
#endif
#ifndef NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_DEFAULT_FONT
#endif

#include "nuklear.h"

/* Inizializza Nuklear, lo shader OpenGL 3.3 Core e cuoce il font di default. */
struct nk_context *nk_sdl3_init(SDL_Window *win);

/* Gestione del ciclo di input per ogni frame. */
void nk_sdl3_input_begin(void);
bool nk_sdl3_handle_event(const SDL_Event *evt);
void nk_sdl3_input_end(void);

/* Esegue il rendering dei comandi Nuklear sopra il framebuffer corrente. */
void nk_sdl3_render(enum nk_anti_aliasing AA, int max_vertex_buffer, int max_element_buffer);

/* Rilascia tutte le risorse GPU e CPU del backend Nuklear. */
void nk_sdl3_shutdown(void);

#endif /* NUKLEAR_SDL3_GL3_H */
