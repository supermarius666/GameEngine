/*
 * engine.h
 * Stato globale del motore, ciclo di vita SDL3/OpenGL e commutazione GAME_MODE / EDITOR_MODE.
 */
#ifndef ENGINE_ENGINE_H
#define ENGINE_ENGINE_H

#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>

#include "engine/input.h"
#include "engine/renderer.h"

typedef enum EngineMode {
    ENGINE_MODE_GAME   = 0,
    ENGINE_MODE_EDITOR = 1
} EngineMode;

typedef struct EngineState {
    SDL_Window   *window;
    SDL_GLContext gl_context;
    int           window_width;
    int           window_height;
    int           pixel_width;
    int           pixel_height;
    bool          running;
    bool          audio_available;
    EngineMode    mode;

    /* Metriche temporali del game loop */
    float         delta_time;
    float         fps;
    uint64_t      frame_count;

    /* Sottosistemi core */
    InputState    input;
    Renderer      renderer;
} EngineState;

/* Inizializza SDL3 (video + audio), finestra OpenGL 3.3 Core, GLAD, input e renderer 2D. */
bool engine_init(EngineState *engine, const char *title, int width, int height);

/* Rilascia tutte le risorse del motore e chiude SDL3. */
void engine_shutdown(EngineState *engine);

/* Imposta o inverte la modalita' operativa tra GAME_MODE ed EDITOR_MODE. */
void engine_set_mode(EngineState *engine, EngineMode mode);
void engine_toggle_mode(EngineState *engine);

/* Aggiorna le dimensioni logiche e in pixel della finestra dopo un evento di resize. */
void engine_on_window_resized(EngineState *engine);

/* Restituisce il nome leggibile della modalita' corrente. */
const char *engine_mode_name(EngineMode mode);

#endif /* ENGINE_ENGINE_H */
