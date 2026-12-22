/*
 * editor.c
 * Implementazione del pannello Nuklear di test per EDITOR_MODE (Milestone 0).
 */
#include "editor/editor.h"

#include <nuklear_sdl3_gl3.h>
#include <string.h>

#define EDITOR_MAX_VERTEX_MEMORY  (512 * 1024)
#define EDITOR_MAX_ELEMENT_MEMORY (128 * 1024)

bool editor_init(EditorState *editor, SDL_Window *window)
{
    if (!editor || !window) {
        return false;
    }
    memset(editor, 0, sizeof(*editor));

    editor->ctx = nk_sdl3_init(window);
    if (!editor->ctx) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "[Editor] Inizializzazione Nuklear SDL3/OpenGL3 fallita.");
        return false;
    }

    editor->initialized = true;
    return true;
}

void editor_shutdown(EditorState *editor)
{
    if (!editor || !editor->initialized) {
        return;
    }
    nk_sdl3_shutdown();
    memset(editor, 0, sizeof(*editor));
}

void editor_begin_input(EditorState *editor)
{
    if (!editor || !editor->initialized) {
        return;
    }
    nk_sdl3_input_begin();
}

void editor_handle_event(EditorState *editor, const SDL_Event *event)
{
    if (!editor || !editor->initialized || !event) {
        return;
    }
    (void)nk_sdl3_handle_event(event);
}

void editor_end_input(EditorState *editor)
{
    if (!editor || !editor->initialized) {
        return;
    }
    nk_sdl3_input_end();
}

void editor_render(EditorState *editor, EngineState *engine, GameState *game)
{
    if (!editor || !editor->initialized || !engine || !game) {
        return;
    }

    /* In GAME_MODE svuotiamo semplicemente lo stato Nuklear senza disegnare nulla */
    if (engine->mode != ENGINE_MODE_EDITOR) {
        nk_clear(editor->ctx);
        return;
    }

    struct nk_context *ctx = editor->ctx;
    nk_flags win_flags = NK_WINDOW_BORDER
                       | NK_WINDOW_MOVABLE
                       | NK_WINDOW_SCALABLE
                       | NK_WINDOW_MINIMIZABLE
                       | NK_WINDOW_TITLE;

    if (nk_begin(ctx, "Editor Mode", nk_rect(24.0f, 24.0f, 330.0f, 330.0f), win_flags)) {
        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_label(ctx, "Editor Mode", NK_TEXT_LEFT);

        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_labelf(ctx, NK_TEXT_LEFT, "FPS: %.1f (%.2f ms)",
                  (double)engine->fps,
                  (double)(engine->delta_time * 1000.0f));

        nk_layout_row_dynamic(ctx, 20.0f, 1);
        nk_labelf(ctx, NK_TEXT_LEFT, "Viewport: %dx%d px",
                  engine->window_width,
                  engine->window_height);

        nk_layout_row_dynamic(ctx, 18.0f, 1);
        nk_label(ctx, "Premi F1 per tornare a GAME_MODE", NK_TEXT_LEFT);

        nk_layout_row_dynamic(ctx, 10.0f, 1);
        nk_spacing(ctx, 1);

        /* Piccola sezione di ispezione live del placeholder per testare l'editor */
        nk_layout_row_dynamic(ctx, 20.0f, 1);
        nk_labelf(ctx, NK_TEXT_LEFT, "Placeholder Pos: (%.0f, %.0f)",
                  (double)game->player_x,
                  (double)game->player_y);

        nk_layout_row_dynamic(ctx, 28.0f, 1);
        if (nk_button_label(ctx, "Ricentra Placeholder")) {
            game_reset_player_center(game, engine);
        }

        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_property_float(ctx, "Sfondo R:", 0.0f, &game->background_color.r, 1.0f, 0.01f, 0.005f);
        nk_property_float(ctx, "Sfondo G:", 0.0f, &game->background_color.g, 1.0f, 0.01f, 0.005f);
        nk_property_float(ctx, "Sfondo B:", 0.0f, &game->background_color.b, 1.0f, 0.01f, 0.005f);
    }
    nk_end(ctx);

    nk_sdl3_render(NK_ANTI_ALIASING_ON, EDITOR_MAX_VERTEX_MEMORY, EDITOR_MAX_ELEMENT_MEMORY);
}
