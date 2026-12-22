/*
 * engine.c
 * Implementazione dell'inizializzazione SDL3 + OpenGL 3.3 Core e gestione stato motore.
 */
#include "engine/engine.h"

#include <glad/gl.h>
#include <string.h>

bool engine_init(EngineState *engine, const char *title, int width, int height)
{
    if (!engine) {
        return false;
    }
    memset(engine, 0, sizeof(*engine));

    /* 1. Inizializzazione SDL3 (Video + Audio, con fallback se non c'e' hardware audio) */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        engine->audio_available = true;
    } else {
        SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO,
                    "[Engine] Audio SDL3 non disponibile (%s), avvio solo con sottosistema video.",
                    SDL_GetError());
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                         "[Engine] Errore fatale SDL_Init(SDL_INIT_VIDEO): %s",
                         SDL_GetError());
            return false;
        }
        engine->audio_available = false;
    }

    /* 2. Configurazione attributi per OpenGL 3.3 Core Profile */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    /* 3. Creazione finestra SDL3 1280x720 */
    SDL_WindowFlags win_flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE;
    engine->window = SDL_CreateWindow(title, width, height, win_flags);
    if (!engine->window) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO,
                     "[Engine] Errore creazione finestra SDL3: %s",
                     SDL_GetError());
        SDL_Quit();
        return false;
    }

    /* 4. Creazione contesto OpenGL */
    engine->gl_context = SDL_GL_CreateContext(engine->window);
    if (!engine->gl_context) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO,
                     "[Engine] Errore creazione contesto OpenGL 3.3 Core: %s",
                     SDL_GetError());
        SDL_DestroyWindow(engine->window);
        engine->window = NULL;
        SDL_Quit();
        return false;
    }

    SDL_GL_MakeCurrent(engine->window, engine->gl_context);
    /* Disabilitiamo il blocco VSync driver per lasciare il pacing esatto a 60 FPS a SDL_DelayPrecise */
    SDL_GL_SetSwapInterval(0);

    /* 5. Caricamento puntatori funzioni OpenGL tramite GLAD2 */
    int gl_version = gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress);
    if (gl_version == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,
                     "[Engine] Impossibile caricare le funzioni OpenGL tramite GLAD.");
        SDL_GL_DestroyContext(engine->gl_context);
        SDL_DestroyWindow(engine->window);
        engine->gl_context = NULL;
        engine->window = NULL;
        SDL_Quit();
        return false;
    }

    SDL_Log("[Engine] OpenGL inizializzato: %d.%d | GPU: %s | Renderer: %s",
            GLAD_VERSION_MAJOR(gl_version),
            GLAD_VERSION_MINOR(gl_version),
            (const char *)glGetString(GL_VENDOR),
            (const char *)glGetString(GL_RENDERER));

    /* 6. Dimensioni logiche e fisiche della finestra */
    SDL_GetWindowSize(engine->window, &engine->window_width, &engine->window_height);
    if (!SDL_GetWindowSizeInPixels(engine->window, &engine->pixel_width, &engine->pixel_height)) {
        engine->pixel_width  = engine->window_width;
        engine->pixel_height = engine->window_height;
    }

    /* 7. Inizializzazione Input e Renderer 2D */
    input_init(&engine->input);
    if (!renderer_init(&engine->renderer,
                       engine->window_width, engine->window_height,
                       engine->pixel_width, engine->pixel_height)) {
        SDL_GL_DestroyContext(engine->gl_context);
        SDL_DestroyWindow(engine->window);
        engine->gl_context = NULL;
        engine->window = NULL;
        SDL_Quit();
        return false;
    }

    engine->mode       = ENGINE_MODE_GAME;
    engine->running    = true;
    engine->fps        = 60.0f;
    engine->delta_time = 1.0f / 60.0f;

    return true;
}

void engine_shutdown(EngineState *engine)
{
    if (!engine) {
        return;
    }

    renderer_shutdown(&engine->renderer);

    if (engine->gl_context) {
        SDL_GL_DestroyContext(engine->gl_context);
        engine->gl_context = NULL;
    }
    if (engine->window) {
        SDL_DestroyWindow(engine->window);
        engine->window = NULL;
    }

    SDL_Quit();
    engine->running = false;
}

void engine_set_mode(EngineState *engine, EngineMode mode)
{
    if (!engine || engine->mode == mode) {
        return;
    }

    engine->mode = mode;
    if (engine->window) {
        if (mode == ENGINE_MODE_EDITOR) {
            SDL_StartTextInput(engine->window);
        } else {
            SDL_StopTextInput(engine->window);
        }
    }

    SDL_Log("[Engine] Modalita' attiva: %s", engine_mode_name(engine->mode));
}

void engine_toggle_mode(EngineState *engine)
{
    if (!engine) {
        return;
    }
    EngineMode next = (engine->mode == ENGINE_MODE_GAME)
                    ? ENGINE_MODE_EDITOR
                    : ENGINE_MODE_GAME;
    engine_set_mode(engine, next);
}

void engine_on_window_resized(EngineState *engine)
{
    if (!engine || !engine->window) {
        return;
    }
    SDL_GetWindowSize(engine->window, &engine->window_width, &engine->window_height);
    if (!SDL_GetWindowSizeInPixels(engine->window, &engine->pixel_width, &engine->pixel_height)) {
        engine->pixel_width  = engine->window_width;
        engine->pixel_height = engine->window_height;
    }
    renderer_set_viewport(&engine->renderer,
                          engine->window_width, engine->window_height,
                          engine->pixel_width, engine->pixel_height);
}

const char *engine_mode_name(EngineMode mode)
{
    switch (mode) {
        case ENGINE_MODE_GAME:   return "GAME_MODE";
        case ENGINE_MODE_EDITOR: return "EDITOR_MODE";
        default:                 return "UNKNOWN_MODE";
    }
}
