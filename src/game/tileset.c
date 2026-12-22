/*
 * tileset.c
 * Implementazione caricamento atlante 16x16 e calcolo coordinate UV.
 */
#include "game/tileset.h"

#include <SDL3/SDL.h>
#include <string.h>

bool tileset_load(Tileset *ts, const char *png_path, int tile_size)
{
    if (!ts || !png_path || tile_size <= 0) {
        return false;
    }
    memset(ts, 0, sizeof(*ts));

    ts->texture = renderer_load_texture(png_path);
    if (ts->texture.id == 0u || ts->texture.width < tile_size || ts->texture.height < tile_size) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "[Tileset] Impossibile inizializzare il tileset '%s' (%dx%d).",
                     png_path, ts->texture.width, ts->texture.height);
        renderer_destroy_texture(&ts->texture);
        return false;
    }

    ts->tile_size  = tile_size;
    ts->columns    = ts->texture.width  / tile_size;
    ts->rows       = ts->texture.height / tile_size;
    ts->tile_count = ts->columns * ts->rows;

    SDL_Log("[Tileset] Caricato '%s': %dx%d px (%d tile da %dx%d px)",
            png_path, ts->texture.width, ts->texture.height,
            ts->tile_count, tile_size, tile_size);
    return true;
}

void tileset_destroy(Tileset *ts)
{
    if (!ts) {
        return;
    }
    renderer_destroy_texture(&ts->texture);
    memset(ts, 0, sizeof(*ts));
}

RectUV tileset_get_uv(const Tileset *ts, uint16_t tile_id)
{
    if (!ts || ts->columns <= 0 || ts->rows <= 0 || ts->tile_count <= 0) {
        return renderer_uv_full();
    }

    int idx = (int)tile_id;
    if (idx < 0 || idx >= ts->tile_count) {
        idx = 0;
    }

    int col = idx % ts->columns;
    int row = idx / ts->columns;

    float inv_w = 1.0f / (float)ts->texture.width;
    float inv_h = 1.0f / (float)ts->texture.height;

    /* Micro-inset di 0.02 texel per prevenire bleeding tra tile adiacenti in prospettiva 3D */
    float eps_u = 0.02f * inv_w;
    float eps_v = 0.02f * inv_h;

    RectUV uv;
    uv.u0 = (float)(col * ts->tile_size)       * inv_w + eps_u;
    uv.v0 = (float)(row * ts->tile_size)       * inv_h + eps_v;
    uv.u1 = (float)((col + 1) * ts->tile_size) * inv_w - eps_u;
    uv.v1 = (float)((row + 1) * ts->tile_size) * inv_h - eps_v;
    return uv;
}

const char *tileset_get_tile_name(uint16_t tile_id)
{
    static const char *k_names[] = {
        "00: Erba Prato",
        "01: Erba Scura",
        "02: Sentiero Terra",
        "03: Erba Alta",
        "04: Acqua",
        "05: Lastricato",
        "06: Sabbia",
        "07: Prato Fiorito",
        "08: Roccia / Scarpata",
        "09: Ponte Legno",
        "10: Tetto Rosso",
        "11: Muro Edificio"
    };
    size_t count = sizeof(k_names) / sizeof(k_names[0]);
    if ((size_t)tile_id < count) {
        return k_names[tile_id];
    }
    return "Tile Custom";
}
