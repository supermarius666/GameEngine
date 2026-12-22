/*
 * game.c
 * Implementazione della scena 2.5D stile Pokemon SoulSilver (Milestone 1).
 */
#include "game/game.h"

#include <math.h>
#include <string.h>

void game_reset_player_spawn(GameState *game)
{
    if (!game) {
        return;
    }
    game->player_x = (float)game->map.width  * 0.5f;
    game->player_z = (float)game->map.height * 0.5f + 0.5f;

    int col = (int)floorf(game->player_x);
    int row = (int)floorf(game->player_z);
    float y = tilemap_get_world_y(&game->map, col, row);

    game->camera.target = vec3_make(game->player_x, y, game->player_z);
}

bool game_init(GameState *game, const EngineState *engine)
{
    if (!game || !engine) {
        return false;
    }
    memset(game, 0, sizeof(*game));

    game->sky_color    = (Color){ 0.10f, 0.14f, 0.21f, 1.0f };
    game->player_speed = 5.5f;
    game->show_grid    = true;

    /* 1. Caricamento atlante tileset 16x16 */
    if (!tileset_load(&game->tileset, "assets/sprites/tileset.png", TILESET_DEFAULT_TILE_SIZE)) {
        return false;
    }

    /* 2. Caricamento sprite billboard del giocatore (16x24 px) */
    game->player_texture = renderer_load_texture("assets/sprites/player.png");

    /* 3. Caricamento mappa iniziale (o fallback a mappa vuota 24x24 se assente) */
    if (!tilemap_load(&game->map, GAME_DEFAULT_MAP_PATH)) {
        tilemap_init_empty(&game->map, 24, 24, 0u);
    }

    /* 4. Inizializzazione Camera 2.5D stile Nintendo DS */
    camera_init(&game->camera, vec3_make(12.0f, 0.0f, 12.5f));
    game_reset_player_spawn(game);

    float aspect = (engine->window_height > 0)
                 ? ((float)engine->window_width / (float)engine->window_height)
                 : (16.0f / 9.0f);
    camera_update(&game->camera, aspect);

    return true;
}

void game_shutdown(GameState *game)
{
    if (!game) {
        return;
    }
    renderer_destroy_texture(&game->player_texture);
    tileset_destroy(&game->tileset);
    memset(game, 0, sizeof(*game));
}

void game_update(GameState *game, const EngineState *engine)
{
    if (!game || !engine) {
        return;
    }

    game->has_hover_tile = false;

    const InputState *in = &engine->input;
    float dir_x = 0.0f;
    float dir_z = 0.0f;

    if (input_key_down(in, SDL_SCANCODE_A) || input_key_down(in, SDL_SCANCODE_LEFT)) {
        dir_x -= 1.0f;
    }
    if (input_key_down(in, SDL_SCANCODE_D) || input_key_down(in, SDL_SCANCODE_RIGHT)) {
        dir_x += 1.0f;
    }
    if (input_key_down(in, SDL_SCANCODE_W) || input_key_down(in, SDL_SCANCODE_UP)) {
        dir_z -= 1.0f;
    }
    if (input_key_down(in, SDL_SCANCODE_S) || input_key_down(in, SDL_SCANCODE_DOWN)) {
        dir_z += 1.0f;
    }

    if (dir_x != 0.0f && dir_z != 0.0f) {
        dir_x *= 0.70710678f;
        dir_z *= 0.70710678f;
    }

    game->player_x += dir_x * game->player_speed * engine->delta_time;
    game->player_z += dir_z * game->player_speed * engine->delta_time;

    /* Limita la posizione del personaggio ai bordi della mappa */
    game->player_x = math_clampf(game->player_x, 0.4f, (float)game->map.width  - 0.4f);
    game->player_z = math_clampf(game->player_z, 0.4f, (float)game->map.height - 0.15f);

    int col = (int)floorf(game->player_x);
    int row = (int)floorf(game->player_z);
    float target_y = tilemap_get_world_y(&game->map, col, row);

    /* Inseguimento fluido (smooth follow) della camera 2.5D sul giocatore */
    float follow = math_clampf(engine->delta_time * 10.0f, 0.0f, 1.0f);
    game->camera.target.x += (game->player_x - game->camera.target.x) * follow;
    game->camera.target.y += (target_y       - game->camera.target.y) * follow;
    game->camera.target.z += (game->player_z - game->camera.target.z) * follow;
}

void game_render(GameState *game, EngineState *engine)
{
    if (!game || !engine) {
        return;
    }

    float aspect = (engine->window_height > 0)
                 ? ((float)engine->window_width / (float)engine->window_height)
                 : (16.0f / 9.0f);
    camera_update(&game->camera, aspect);

    Renderer *r = &engine->renderer;
    renderer_begin_scene_25d(r, &game->camera.view_proj, game->sky_color);

    /* 1. Disegno terreno 2.5D, pareti dei dislivelli e griglia opzionale in EDITOR_MODE */
    bool draw_grid = (engine->mode == ENGINE_MODE_EDITOR) && game->show_grid;
    tilemap_render(&game->map, &game->tileset, r, draw_grid);

    /* 2. Evidenziazione 3D della cella puntata dal mouse in EDITOR_MODE */
    if (engine->mode == ENGINE_MODE_EDITOR && game->has_hover_tile) {
        float hx = (float)game->hover_col;
        float hz = (float)game->hover_row;
        float hy = tilemap_get_world_y(&game->map, game->hover_col, game->hover_row);

        Color fill_hl   = { 1.0f, 0.90f, 0.25f, 0.24f };
        Color border_hl = { 1.0f, 0.88f, 0.15f, 0.95f };
        renderer_draw_tile_xz(r, r->white_texture, renderer_uv_full(),
                              hx, hy + 0.008f, hz, 1.0f, 1.0f, fill_hl);
        renderer_draw_tile_outline(r, hx, hy + 0.010f, hz, 1.0f, 1.0f, 0.07f, border_hl);
    }

    /* 3. Ombra a terra + Sprite Billboard 2.5D del personaggio (16x24 px -> 1.0 x 1.5 unita') */
    int p_col = (int)floorf(game->player_x);
    int p_row = (int)floorf(game->player_z);
    float ground_y = tilemap_get_world_y(&game->map, p_col, p_row);

    Color shadow_col = { 0.04f, 0.06f, 0.10f, 0.45f };
    renderer_draw_tile_xz(r, r->white_texture, renderer_uv_full(),
                          game->player_x - 0.30f,
                          ground_y + 0.014f,
                          game->player_z - 0.22f,
                          0.60f, 0.34f,
                          shadow_col);

    Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
    float billboard_tilt = game->camera.pitch_deg * 0.62f;
    renderer_draw_billboard(r,
                            game->player_texture,
                            renderer_uv_full(),
                            vec3_make(game->player_x, ground_y + 0.015f, game->player_z),
                            1.0f, 1.5f,
                            billboard_tilt,
                            white);

    renderer_end_scene_25d(r);
}
