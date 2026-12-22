/*
 * editor.c
 * Implementazione del Map Editor 2.5D Nuklear (Milestone 1).
 */
#include "editor/editor.h"

#include <nuklear_sdl3_gl3.h>
#include <math.h>
#include <stdio.h>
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

    editor->initialized        = true;
    editor->active_tool        = EDITOR_TOOL_PAINT_TILE;
    editor->selected_tile      = 2u; /* Sentiero Terra come pennello iniziale */
    editor->selected_elevation = 1u;
    snprintf(editor->status_msg, sizeof(editor->status_msg),
             "Click sinistro sulla mappa per disegnare.");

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

/* Aggiorna camera libera, raycasting 3D sulle quote della mappa e pennello mouse. */
static void editor_update_viewport_interaction(EditorState *editor, EngineState *engine, GameState *game)
{
    const InputState *in = &engine->input;
    Camera25D *cam = &game->camera;

    /* 1. Navigazione Camera Libera 2.5D (WASD / Frecce o Trascinamento Tasto Destro/Centrale) */
    float pan_speed = (cam->distance * 0.65f) * engine->delta_time;
    if (input_key_down(in, SDL_SCANCODE_A) || input_key_down(in, SDL_SCANCODE_LEFT)) {
        cam->target.x -= pan_speed;
    }
    if (input_key_down(in, SDL_SCANCODE_D) || input_key_down(in, SDL_SCANCODE_RIGHT)) {
        cam->target.x += pan_speed;
    }
    if (input_key_down(in, SDL_SCANCODE_W) || input_key_down(in, SDL_SCANCODE_UP)) {
        cam->target.z -= pan_speed;
    }
    if (input_key_down(in, SDL_SCANCODE_S) || input_key_down(in, SDL_SCANCODE_DOWN)) {
        cam->target.z += pan_speed;
    }

    if (!editor->ui_hovered) {
        if (input_mouse_down(in, SDL_BUTTON_RIGHT) || input_mouse_down(in, SDL_BUTTON_MIDDLE)) {
            float drag_scale = cam->distance * 0.0018f;
            cam->target.x -= in->mouse_dx * drag_scale;
            cam->target.z -= in->mouse_dy * drag_scale;
        }
        if (in->wheel_y != 0.0f) {
            cam->distance = math_clampf(cam->distance - in->wheel_y * 1.2f, 5.0f, 48.0f);
        }
    }

    cam->target.x = math_clampf(cam->target.x, -2.0f, (float)game->map.width  + 2.0f);
    cam->target.z = math_clampf(cam->target.z, -2.0f, (float)game->map.height + 2.0f);

    float aspect = (engine->window_height > 0)
                 ? ((float)engine->window_width / (float)engine->window_height)
                 : (16.0f / 9.0f);
    camera_update(cam, aspect);

    /* 2. Raycasting 3D dall'elevazione piu' alta verso Y=0 per trovare la cella sotto il mouse */
    game->has_hover_tile = false;
    if (!editor->ui_hovered) {
        for (int e = TILEMAP_MAX_ELEV; e >= 0; --e) {
            Vec3 hit;
            float plane_y = (float)e * TILEMAP_ELEV_STEP;
            if (camera_screen_to_ground(cam,
                                        in->mouse_x, in->mouse_y,
                                        (float)engine->window_width, (float)engine->window_height,
                                        plane_y, &hit)) {
                int col = (int)floorf(hit.x);
                int row = (int)floorf(hit.z);
                if (tilemap_in_bounds(&game->map, col, row) &&
                    (int)tilemap_get_elevation(&game->map, col, row) == e) {
                    game->has_hover_tile = true;
                    game->hover_col      = col;
                    game->hover_row      = row;
                    break;
                }
            }
        }
    }

    /* 3. Pittura continua con Tasto Sinistro sulla cella selezionata */
    if (!editor->ui_hovered && game->has_hover_tile && input_mouse_down(in, SDL_BUTTON_LEFT)) {
        if (editor->active_tool == EDITOR_TOOL_PAINT_TILE) {
            tilemap_set_tile(&game->map, game->hover_col, game->hover_row, editor->selected_tile);
        } else if (editor->active_tool == EDITOR_TOOL_SET_ELEVATION) {
            tilemap_set_elevation(&game->map, game->hover_col, game->hover_row, editor->selected_elevation);
        }
    }
}

void editor_update(EditorState *editor, EngineState *engine, GameState *game)
{
    if (!editor || !editor->initialized || !engine || !game) {
        return;
    }

    if (engine->mode != ENGINE_MODE_EDITOR) {
        editor->ui_hovered = false;
        return;
    }

    struct nk_context *ctx = editor->ctx;
    nk_flags win_flags = NK_WINDOW_BORDER
                       | NK_WINDOW_MOVABLE
                       | NK_WINDOW_SCALABLE
                       | NK_WINDOW_MINIMIZABLE
                       | NK_WINDOW_TITLE;

    if (nk_begin(ctx, "Editor Mode - Map Editor 2.5D", nk_rect(18.0f, 18.0f, 385.0f, 650.0f), win_flags)) {
        /* Sezione Metriche & Stato */
        nk_layout_row_dynamic(ctx, 20.0f, 2);
        nk_label(ctx, "Editor Mode (F1)", NK_TEXT_LEFT);
        nk_labelf(ctx, NK_TEXT_RIGHT, "FPS: %.1f", (double)engine->fps);

        nk_layout_row_dynamic(ctx, 18.0f, 2);
        nk_labelf(ctx, NK_TEXT_LEFT, "Batch: %u quad (%u draw)",
                  engine->renderer.stats_quads,
                  engine->renderer.stats_draw_calls);
        if (game->has_hover_tile) {
            nk_labelf(ctx, NK_TEXT_RIGHT, "Cella: (%d, %d) H:%u",
                      game->hover_col, game->hover_row,
                      (unsigned)tilemap_get_elevation(&game->map, game->hover_col, game->hover_row));
        } else {
            nk_label(ctx, "Cella: (-, -)", NK_TEXT_RIGHT);
        }

        /* Sezione Camera 2.5D & Griglia */
        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_label(ctx, "--- Camera 2.5D (WASD / Rotellina) ---", NK_TEXT_CENTERED);

        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_property_float(ctx, "Pitch (gradi):", 20.0f, &game->camera.pitch_deg, 75.0f, 1.0f, 0.3f);
        nk_property_float(ctx, "Zoom (distanza):", 5.0f, &game->camera.distance, 45.0f, 0.5f, 0.15f);

        nk_layout_row_dynamic(ctx, 22.0f, 2);
        nk_bool grid_flag = game->show_grid ? nk_true : nk_false;
        if (nk_checkbox_label(ctx, "Mostra Griglia", &grid_flag)) {
            game->show_grid = (grid_flag != nk_false);
        }
        if (nk_button_label(ctx, "Centra Giocatore")) {
            game_reset_player_spawn(game);
        }

        /* Sezione Scelta Strumento */
        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_label(ctx, "--- Strumento Pennello ---", NK_TEXT_CENTERED);

        nk_layout_row_dynamic(ctx, 26.0f, 2);
        if (nk_option_label(ctx, "Dipingi Tile", editor->active_tool == EDITOR_TOOL_PAINT_TILE)) {
            editor->active_tool = EDITOR_TOOL_PAINT_TILE;
        }
        if (nk_option_label(ctx, "Altezza 3D", editor->active_tool == EDITOR_TOOL_SET_ELEVATION)) {
            editor->active_tool = EDITOR_TOOL_SET_ELEVATION;
        }

        if (editor->active_tool == EDITOR_TOOL_SET_ELEVATION) {
            int elev_val = (int)editor->selected_elevation;
            nk_layout_row_dynamic(ctx, 24.0f, 1);
            nk_property_int(ctx, "Livello Altezza (0-4):", 0, &elev_val, TILEMAP_MAX_ELEV, 1, 0.2f);
            editor->selected_elevation = (uint8_t)elev_val;
        }

        /* Palette Visuale dei Tile 16x16 con icone estratte da tileset.png */
        nk_layout_row_dynamic(ctx, 20.0f, 1);
        nk_labelf(ctx, NK_TEXT_LEFT, "Tile attivo: %s", tileset_get_tile_name(editor->selected_tile));

        nk_layout_row_dynamic(ctx, 26.0f, 2);
        int ts_w = game->tileset.texture.width;
        int ts_h = game->tileset.texture.height;
        int ts_cols = (game->tileset.columns > 0) ? game->tileset.columns : 1;
        int tile_px = game->tileset.tile_size;

        for (int i = 0; i < game->tileset.tile_count; ++i) {
            int col = i % ts_cols;
            int row = i / ts_cols;
            struct nk_image icon = nk_subimage_id(
                (int)game->tileset.texture.id,
                (nk_ushort)ts_w,
                (nk_ushort)ts_h,
                nk_rect((float)(col * tile_px), (float)(row * tile_px), (float)tile_px, (float)tile_px));

            if (nk_button_image_label(ctx, icon, tileset_get_tile_name((uint16_t)i), NK_TEXT_LEFT)) {
                editor->selected_tile = (uint16_t)i;
                editor->active_tool   = EDITOR_TOOL_PAINT_TILE;
            }
        }

        /* Sezione Salvataggio / Caricamento Mappa */
        nk_layout_row_dynamic(ctx, 22.0f, 1);
        nk_label(ctx, "--- File Mappa (default.map) ---", NK_TEXT_CENTERED);

        nk_layout_row_dynamic(ctx, 28.0f, 2);
        if (nk_button_label(ctx, "Salva Mappa")) {
            if (tilemap_save(&game->map, GAME_DEFAULT_MAP_PATH)) {
                snprintf(editor->status_msg, sizeof(editor->status_msg),
                         "Salvato in assets/maps/default.map!");
            } else {
                snprintf(editor->status_msg, sizeof(editor->status_msg),
                         "Errore durante il salvataggio!");
            }
        }
        if (nk_button_label(ctx, "Ricarica Mappa")) {
            if (tilemap_load(&game->map, GAME_DEFAULT_MAP_PATH)) {
                snprintf(editor->status_msg, sizeof(editor->status_msg),
                         "Ricaricato assets/maps/default.map!");
            } else {
                snprintf(editor->status_msg, sizeof(editor->status_msg),
                         "Errore durante il caricamento!");
            }
        }

        nk_layout_row_dynamic(ctx, 20.0f, 1);
        nk_label(ctx, editor->status_msg, NK_TEXT_LEFT);
    }
    nk_end(ctx);

    editor->ui_hovered = (nk_window_is_any_hovered(ctx) != 0);
    editor_update_viewport_interaction(editor, engine, game);
}

void editor_render(EditorState *editor, const EngineState *engine)
{
    if (!editor || !editor->initialized || !engine) {
        return;
    }

    if (engine->mode != ENGINE_MODE_EDITOR) {
        nk_clear(editor->ctx);
        return;
    }

    nk_sdl3_render(NK_ANTI_ALIASING_ON, EDITOR_MAX_VERTEX_MEMORY, EDITOR_MAX_ELEMENT_MEMORY);
}
