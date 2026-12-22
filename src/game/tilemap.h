/*
 * tilemap.h
 * Mappa a griglia 2.5D con ID tile 16x16, livelli di elevazione 3D, flag di collisione
 * e serializzazione su file testuale .map.
 */
#ifndef GAME_TILEMAP_H
#define GAME_TILEMAP_H

#include <stdbool.h>
#include <stdint.h>

#include "engine/renderer.h"
#include "game/tileset.h"

#define TILEMAP_MAX_WIDTH   64
#define TILEMAP_MAX_HEIGHT  64
#define TILEMAP_MAX_CELLS   (TILEMAP_MAX_WIDTH * TILEMAP_MAX_HEIGHT)
#define TILEMAP_ELEV_STEP   0.5f
#define TILEMAP_MAX_ELEV    4

typedef struct Tilemap {
    int      width;
    int      height;
    uint16_t tiles[TILEMAP_MAX_CELLS];
    uint8_t  elevation[TILEMAP_MAX_CELLS];
    uint8_t  collision[TILEMAP_MAX_CELLS];
} Tilemap;

/* Inizializza una mappa piatta di dimensioni `width` x `height`. */
void tilemap_init_empty(Tilemap *map, int width, int height, uint16_t fill_tile);

/* Controllo limiti griglia. */
bool tilemap_in_bounds(const Tilemap *map, int col, int row);

/* Accesso e modifica di tile, elevazione e collisione. */
uint16_t tilemap_get_tile(const Tilemap *map, int col, int row);
void     tilemap_set_tile(Tilemap *map, int col, int row, uint16_t tile_id);

uint8_t  tilemap_get_elevation(const Tilemap *map, int col, int row);
void     tilemap_set_elevation(Tilemap *map, int col, int row, uint8_t elev);
float    tilemap_get_world_y(const Tilemap *map, int col, int row);

uint8_t  tilemap_get_collision(const Tilemap *map, int col, int row);
void     tilemap_set_collision(Tilemap *map, int col, int row, uint8_t solid);

/* Salvataggio e caricamento su file ASCII leggibile (es. assets/maps/default.map). */
bool tilemap_save(const Tilemap *map, const char *rel_path);
bool tilemap_load(Tilemap *map, const char *rel_path);

/* Invia al Batch Renderer 2.5D tutte le celle, le pareti dei dislivelli e l'eventuale griglia. */
void tilemap_render(const Tilemap *map, const Tileset *ts, Renderer *renderer, bool show_grid);

#endif /* GAME_TILEMAP_H */
