/*
 * tileset.h
 * Gestione di un atlante di tile pixel-art (standard 16x16 px stile Pokemon DS).
 */
#ifndef GAME_TILESET_H
#define GAME_TILESET_H

#include <stdbool.h>
#include <stdint.h>

#include "engine/renderer.h"

#define TILESET_DEFAULT_TILE_SIZE 16

typedef struct Tileset {
    Texture2D texture;
    int       tile_size;
    int       columns;
    int       rows;
    int       tile_count;
} Tileset;

/* Carica un atlante PNG e lo suddivide in celle di `tile_size` x `tile_size` pixel. */
bool tileset_load(Tileset *ts, const char *png_path, int tile_size);

/* Rilascia la texture OpenGL associata al tileset. */
void tileset_destroy(Tileset *ts);

/* Restituisce le coordinate UV per il `tile_id` richiesto (con micro-inset anti-seam). */
RectUV tileset_get_uv(const Tileset *ts, uint16_t tile_id);

/* Nome descrittivo del tile (usato nella palette del Map Editor Nuklear). */
const char *tileset_get_tile_name(uint16_t tile_id);

#endif /* GAME_TILESET_H */
