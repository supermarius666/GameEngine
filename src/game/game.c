/*
 * game.c
 * Implementazione dello stato di gioco base per la Milestone 0.
 */
#include "game/game.h"

#include <string.h>

void game_reset_player_center(GameState *game, const EngineState *engine)
{
    if (!game || !engine) {
        return;
    }
    game->player_x = ((float)engine->window_width  - game->player_size) * 0.5f;
    game->player_y = ((float)engine->window_height - game->player_size) * 0.5f;
}

void game_init(GameState *game, const EngineState *engine)
{
    if (!game || !engine) {
        return;
    }
    memset(game, 0, sizeof(*game));

    /* Palette iniziale ispirata alle tonalita' notturne/oro di Pokemon SoulSilver */
    game->background_color = (Color){ 0.13f, 0.17f, 0.25f, 1.0f };
    game->player_color     = (Color){ 0.94f, 0.74f, 0.24f, 1.0f };
    game->player_size      = 64.0f;
    game->player_speed     = 240.0f;

    game_reset_player_center(game, engine);
}

void game_update(GameState *game, const EngineState *engine)
{
    if (!game || !engine) {
        return;
    }

    const InputState *in = &engine->input;
    float dir_x = 0.0f;
    float dir_y = 0.0f;

    if (input_key_down(in, SDL_SCANCODE_A) || input_key_down(in, SDL_SCANCODE_LEFT)) {
        dir_x -= 1.0f;
    }
    if (input_key_down(in, SDL_SCANCODE_D) || input_key_down(in, SDL_SCANCODE_RIGHT)) {
        dir_x += 1.0f;
    }
    if (input_key_down(in, SDL_SCANCODE_W) || input_key_down(in, SDL_SCANCODE_UP)) {
        dir_y -= 1.0f;
    }
    if (input_key_down(in, SDL_SCANCODE_S) || input_key_down(in, SDL_SCANCODE_DOWN)) {
        dir_y += 1.0f;
    }

    /* Normalizzazione semplice per movimento diagonale uniforme */
    if (dir_x != 0.0f && dir_y != 0.0f) {
        dir_x *= 0.70710678f;
        dir_y *= 0.70710678f;
    }

    game->player_x += dir_x * game->player_speed * engine->delta_time;
    game->player_y += dir_y * game->player_speed * engine->delta_time;

    /* Mantiene il placeholder dentro i confini della finestra */
    float max_x = (float)engine->window_width  - game->player_size;
    float max_y = (float)engine->window_height - game->player_size;
    if (max_x < 0.0f) max_x = 0.0f;
    if (max_y < 0.0f) max_y = 0.0f;

    if (game->player_x < 0.0f)  game->player_x = 0.0f;
    if (game->player_y < 0.0f)  game->player_y = 0.0f;
    if (game->player_x > max_x) game->player_x = max_x;
    if (game->player_y > max_y) game->player_y = max_y;
}

void game_render(const GameState *game, EngineState *engine)
{
    if (!game || !engine) {
        return;
    }

    Renderer *r = &engine->renderer;
    renderer_begin_frame(r, game->background_color);

    /* Leggera ombra sottostante + quadrato placeholder principale */
    Color shadow = { 0.05f, 0.07f, 0.11f, 0.55f };
    renderer_draw_quad(r,
                       game->player_x + 5.0f,
                       game->player_y + 5.0f,
                       game->player_size,
                       game->player_size,
                       shadow);

    renderer_draw_quad(r,
                       game->player_x,
                       game->player_y,
                       game->player_size,
                       game->player_size,
                       game->player_color);
}
