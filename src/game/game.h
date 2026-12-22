/*
 * game.h
 * Logica di aggiornamento e rendering del mondo di gioco (Milestone 0).
 */
#ifndef GAME_GAME_H
#define GAME_GAME_H

#include "engine/engine.h"

typedef struct GameState {
    Color background_color;
    Color player_color;
    float player_x;
    float player_y;
    float player_size;
    float player_speed;
} GameState;

/* Inizializza la scena di test posizionando il placeholder al centro della finestra. */
void game_init(GameState *game, const EngineState *engine);

/* Riporta il quadrato placeholder esattamente al centro della finestra corrente. */
void game_reset_player_center(GameState *game, const EngineState *engine);

/* Aggiorna la logica di gioco (attiva in GAME_MODE: movimento WASD / Frecce). */
void game_update(GameState *game, const EngineState *engine);

/* Disegna lo sfondo colorato e il quadrato placeholder nella viewport OpenGL. */
void game_render(const GameState *game, EngineState *engine);

#endif /* GAME_GAME_H */
