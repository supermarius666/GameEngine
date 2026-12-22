/*
 * editor.h
 * Map Editor 2.5D integrato basato su Nuklear (SDL3 + OpenGL 3.3 Core):
 * - Palette visuale dei tile 16x16 e strumento elevazione 3D
 * - Raycasting mouse -> cella 3D e pittura diretta sulla viewport
 * - Controllo camera libera (pan WASD / tasto destro, zoom rotellina, pitch)
 * - Salvataggio e caricamento di assets/maps/default.map
 */
#ifndef EDITOR_EDITOR_H
#define EDITOR_EDITOR_H

#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>

#include "engine/engine.h"
#include "game/game.h"

struct nk_context;

typedef enum EditorTool {
    EDITOR_TOOL_PAINT_TILE    = 0,
    EDITOR_TOOL_SET_ELEVATION = 1
} EditorTool;

typedef struct EditorState {
    struct nk_context *ctx;
    bool               initialized;
    bool               ui_hovered;

    EditorTool         active_tool;
    uint16_t           selected_tile;
    uint8_t            selected_elevation;
    char               status_msg[128];
} EditorState;

/* Inizializza Nuklear e lo stato iniziale degli strumenti del Map Editor. */
bool editor_init(EditorState *editor, SDL_Window *window);

/* Rilascia le risorse di Nuklear. */
void editor_shutdown(EditorState *editor);

/* Ciclo raccolta input eventi SDL3 per Nuklear. */
void editor_begin_input(EditorState *editor);
void editor_handle_event(EditorState *editor, const SDL_Event *event);
void editor_end_input(EditorState *editor);

/*
 * Costruisce il layout Nuklear del frame corrente e aggiorna `ui_hovered` + interazione
 * sulla viewport 2.5D (camera libera, raycasting cella sotto il mouse e pittura tile).
 */
void editor_update(EditorState *editor, EngineState *engine, GameState *game);

/* Esegue il rendering OpenGL dell'interfaccia Nuklear sopra la scena 2.5D. */
void editor_render(EditorState *editor, const EngineState *engine);

#endif /* EDITOR_EDITOR_H */
