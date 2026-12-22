/*
 * editor.h
 * Interfaccia dell'editor in-game basata su Nuklear (SDL3 + OpenGL 3.3 Core),
 * visibile esclusivamente quando il motore si trova in EDITOR_MODE.
 */
#ifndef EDITOR_EDITOR_H
#define EDITOR_EDITOR_H

#include <stdbool.h>
#include <SDL3/SDL.h>

#include "engine/engine.h"
#include "game/game.h"

struct nk_context;

typedef struct EditorState {
    struct nk_context *ctx;
    bool               initialized;
} EditorState;

/* Inizializza Nuklear e il relativo backend SDL3 + OpenGL 3.3. */
bool editor_init(EditorState *editor, SDL_Window *window);

/* Rilascia le risorse di Nuklear. */
void editor_shutdown(EditorState *editor);

/* Ciclo raccolta eventi per l'interfaccia Nuklear. */
void editor_begin_input(EditorState *editor);
void editor_handle_event(EditorState *editor, const SDL_Event *event);
void editor_end_input(EditorState *editor);

/* Costruisce e disegna l'interfaccia Nuklear se e solo se il motore e' in EDITOR_MODE. */
void editor_render(EditorState *editor, EngineState *engine, GameState *game);

#endif /* EDITOR_EDITOR_H */
