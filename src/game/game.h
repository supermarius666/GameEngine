/*
 * game.h
 * Stato e logica del mondo di gioco 2.5D (Milestone 1):
 * Camera prospettica stile DS, Tilemap 16x16 con rilievi 3D e Billboard del giocatore.
 */
#ifndef GAME_GAME_H
#define GAME_GAME_H

#include <stdbool.h>

#include "engine/camera.h"
#include "engine/engine.h"
#include "game/tilemap.h"
#include "game/tileset.h"

#define GAME_DEFAULT_MAP_PATH "assets/maps/default.map"

typedef struct GameState {
    Color     sky_color;
    Camera25D camera;
    Tileset   tileset;
    Texture2D player_texture;
    Tilemap   map;

    /* Posizione mondo del personaggio in unita' cella (piano XZ) */
    float     player_x;
    float     player_z;
    float     player_speed;

    /* Stato di supporto visuale condiviso con il Map Editor */
    bool      show_grid;
    bool      has_hover_tile;
    int       hover_col;
    int       hover_row;
} GameState;

/* Carica tileset 16x16, sprite billboard, mappa iniziale e configura la camera 2.5D. */
bool game_init(GameState *game, const EngineState *engine);

/* Rilascia le texture caricate dal gioco. */
void game_shutdown(GameState *game);

/* Riporta il giocatore al punto di spawn centrale della mappa e riallinea la camera. */
void game_reset_player_spawn(GameState *game);

/* Aggiorna movimento personaggio e camera follow (attivo in GAME_MODE). */
void game_update(GameState *game, const EngineState *engine);

/* Esegue il rendering completo della scena 2.5D (tilemap, rilievi, cursore editor e billboard). */
void game_render(GameState *game, EngineState *engine);

#endif /* GAME_GAME_H */
