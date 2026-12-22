/*
 * main.c
 * Entry point del motore RPG 2.5D stile Pokemon SoulSilver + Map Editor Nuklear integrato.
 * Milestone 1: Scena 2.5D con tile 16x16, rilievi 3D, billboard e Map Editor interattivo (F1).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "editor/editor.h"
#include "engine/engine.h"
#include "game/game.h"

#define WINDOW_TITLE       "Pokemon SoulSilver Engine 2.5D (C11 | SDL3 | OpenGL 3.3)"
#define WINDOW_INIT_WIDTH  1280
#define WINDOW_INIT_HEIGHT 720
#define TARGET_FPS         60
#define TARGET_FRAME_NS    (1000000000ULL / (uint64_t)TARGET_FPS)

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    EngineState engine;
    if (!engine_init(&engine, WINDOW_TITLE, WINDOW_INIT_WIDTH, WINDOW_INIT_HEIGHT)) {
        return EXIT_FAILURE;
    }

    EditorState editor;
    if (!editor_init(&editor, engine.window)) {
        engine_shutdown(&engine);
        return EXIT_FAILURE;
    }

    GameState game;
    if (!game_init(&game, &engine)) {
        editor_shutdown(&editor);
        engine_shutdown(&engine);
        return EXIT_FAILURE;
    }

    SDL_Log("[Main] Scena 2.5D pronta (%dx%d @ %d FPS). Premi F1 per aprire il Map Editor.",
            engine.window_width, engine.window_height, TARGET_FPS);

    float    fps_accum_time = 0.0f;
    uint32_t fps_accum_cnt  = 0u;

    while (engine.running) {
        uint64_t frame_start_ns = SDL_GetTicksNS();

        /* 1. Raccolta eventi SDL3 per Input Engine e Nuklear Editor */
        input_begin_frame(&engine.input);
        editor_begin_input(&editor);

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                engine.running = false;
            } else if (event.type == SDL_EVENT_WINDOW_RESIZED ||
                       event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
                engine_on_window_resized(&engine);
            }

            input_process_event(&engine.input, &event);
            if (engine.mode == ENGINE_MODE_EDITOR) {
                editor_handle_event(&editor, &event);
            }
        }
        editor_end_input(&editor);

        /* 2. Tasto F1: commutazione istantanea tra GAME_MODE ed EDITOR_MODE */
        if (input_key_pressed(&engine.input, SDL_SCANCODE_F1)) {
            engine_toggle_mode(&engine);
        }

        /* 3. Update logico: gioco in GAME_MODE, Map Editor + raycasting in EDITOR_MODE */
        if (engine.mode == ENGINE_MODE_GAME) {
            game_update(&game, &engine);
        } else {
            editor_update(&editor, &engine, &game);
        }

        /* 4. Rendering: mondo 2.5D nella viewport + overlay Nuklear se in EDITOR_MODE */
        game_render(&game, &engine);
        editor_render(&editor, &engine);

        SDL_GL_SwapWindow(engine.window);
        engine.frame_count += 1u;

        /* 5. Frame pacing ad alta precisione per mantenere 60 FPS costanti */
        uint64_t work_ns = SDL_GetTicksNS() - frame_start_ns;
        if (work_ns < TARGET_FRAME_NS) {
            SDL_DelayPrecise(TARGET_FRAME_NS - work_ns);
        }

        /* 6. Aggiornamento delta_time e media FPS sul ciclo completo del frame */
        uint64_t frame_total_ns = SDL_GetTicksNS() - frame_start_ns;
        float elapsed_sec = (float)frame_total_ns / 1000000000.0f;
        engine.delta_time = (elapsed_sec > 0.1f) ? 0.1f : elapsed_sec;

        fps_accum_time += elapsed_sec;
        fps_accum_cnt  += 1u;
        if (fps_accum_time >= 0.25f) {
            engine.fps     = (float)fps_accum_cnt / fps_accum_time;
            fps_accum_time = 0.0f;
            fps_accum_cnt  = 0u;
        }
    }

    game_shutdown(&game);
    editor_shutdown(&editor);
    engine_shutdown(&engine);
    return EXIT_SUCCESS;
}
