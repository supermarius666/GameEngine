/*
 * tilemap.c
 * Implementazione griglia 2.5D, generazione pareti verticali per i dislivelli e I/O .map.
 */
#include "game/tilemap.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#define TILE_CLIFF_WALL    8u
#define TILE_ROOF_RED     10u
#define TILE_BUILDING_WALL 11u

static int cell_index(const Tilemap *map, int col, int row)
{
    return row * map->width + col;
}

void tilemap_init_empty(Tilemap *map, int width, int height, uint16_t fill_tile)
{
    if (!map) {
        return;
    }
    memset(map, 0, sizeof(*map));

    if (width <= 0)  width  = 16;
    if (height <= 0) height = 16;
    if (width > TILEMAP_MAX_WIDTH)   width  = TILEMAP_MAX_WIDTH;
    if (height > TILEMAP_MAX_HEIGHT) height = TILEMAP_MAX_HEIGHT;

    map->width  = width;
    map->height = height;

    int total = width * height;
    for (int i = 0; i < total; ++i) {
        map->tiles[i] = fill_tile;
    }
}

bool tilemap_in_bounds(const Tilemap *map, int col, int row)
{
    if (!map) {
        return false;
    }
    return col >= 0 && col < map->width && row >= 0 && row < map->height;
}

uint16_t tilemap_get_tile(const Tilemap *map, int col, int row)
{
    if (!tilemap_in_bounds(map, col, row)) {
        return 0u;
    }
    return map->tiles[cell_index(map, col, row)];
}

void tilemap_set_tile(Tilemap *map, int col, int row, uint16_t tile_id)
{
    if (!tilemap_in_bounds(map, col, row)) {
        return;
    }
    map->tiles[cell_index(map, col, row)] = tile_id;
}

uint8_t tilemap_get_elevation(const Tilemap *map, int col, int row)
{
    if (!tilemap_in_bounds(map, col, row)) {
        return 0u;
    }
    return map->elevation[cell_index(map, col, row)];
}

void tilemap_set_elevation(Tilemap *map, int col, int row, uint8_t elev)
{
    if (!tilemap_in_bounds(map, col, row)) {
        return;
    }
    if (elev > TILEMAP_MAX_ELEV) {
        elev = TILEMAP_MAX_ELEV;
    }
    map->elevation[cell_index(map, col, row)] = elev;
}

float tilemap_get_world_y(const Tilemap *map, int col, int row)
{
    return (float)tilemap_get_elevation(map, col, row) * TILEMAP_ELEV_STEP;
}

uint8_t tilemap_get_collision(const Tilemap *map, int col, int row)
{
    if (!tilemap_in_bounds(map, col, row)) {
        return 1u;
    }
    return map->collision[cell_index(map, col, row)];
}

void tilemap_set_collision(Tilemap *map, int col, int row, uint8_t solid)
{
    if (!tilemap_in_bounds(map, col, row)) {
        return;
    }
    map->collision[cell_index(map, col, row)] = (solid != 0u) ? 1u : 0u;
}

bool tilemap_save(const Tilemap *map, const char *rel_path)
{
    if (!map || !rel_path || map->width <= 0 || map->height <= 0) {
        return false;
    }

    char resolved[512];
    renderer_resolve_asset_path(rel_path, resolved, sizeof(resolved));

    FILE *fp = fopen(resolved, "w");
    if (!fp) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "[Tilemap] Impossibile salvare la mappa in '%s'.", resolved);
        return false;
    }

    fprintf(fp, "PKMAP 1\n");
    fprintf(fp, "WIDTH %d\n", map->width);
    fprintf(fp, "HEIGHT %d\n", map->height);

    fprintf(fp, "TILES\n");
    for (int r = 0; r < map->height; ++r) {
        for (int c = 0; c < map->width; ++c) {
            fprintf(fp, "%2u%s", (unsigned)tilemap_get_tile(map, c, r),
                    (c + 1 < map->width) ? " " : "\n");
        }
    }

    fprintf(fp, "ELEVATION\n");
    for (int r = 0; r < map->height; ++r) {
        for (int c = 0; c < map->width; ++c) {
            fprintf(fp, "%2u%s", (unsigned)tilemap_get_elevation(map, c, r),
                    (c + 1 < map->width) ? " " : "\n");
        }
    }

    fprintf(fp, "COLLISION\n");
    for (int r = 0; r < map->height; ++r) {
        for (int c = 0; c < map->width; ++c) {
            fprintf(fp, "%2u%s", (unsigned)tilemap_get_collision(map, c, r),
                    (c + 1 < map->width) ? " " : "\n");
        }
    }

    fclose(fp);
    SDL_Log("[Tilemap] Mappa salvata correttamente in '%s' (%dx%d).",
            resolved, map->width, map->height);
    return true;
}

bool tilemap_load(Tilemap *map, const char *rel_path)
{
    if (!map || !rel_path) {
        return false;
    }

    char resolved[512];
    if (!renderer_resolve_asset_path(rel_path, resolved, sizeof(resolved))) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "[Tilemap] File mappa '%s' non trovato.", rel_path);
        return false;
    }

    FILE *fp = fopen(resolved, "r");
    if (!fp) {
        return false;
    }

    char tag[32] = {0};
    int version = 0;
    int width = 0;
    int height = 0;

    if (fscanf(fp, "%31s %d", tag, &version) != 2 || strcmp(tag, "PKMAP") != 0 || version != 1) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[Tilemap] Header PKMAP non valido in '%s'.", resolved);
        fclose(fp);
        return false;
    }
    if (fscanf(fp, "%31s %d", tag, &width) != 2 || strcmp(tag, "WIDTH") != 0 ||
        fscanf(fp, "%31s %d", tag, &height) != 2 || strcmp(tag, "HEIGHT") != 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[Tilemap] Dimensioni non valide in '%s'.", resolved);
        fclose(fp);
        return false;
    }
    if (width <= 0 || width > TILEMAP_MAX_WIDTH || height <= 0 || height > TILEMAP_MAX_HEIGHT) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "[Tilemap] Dimensioni %dx%d fuori limite massimo (%dx%d).",
                     width, height, TILEMAP_MAX_WIDTH, TILEMAP_MAX_HEIGHT);
        fclose(fp);
        return false;
    }

    tilemap_init_empty(map, width, height, 0u);
    int total = width * height;

    if (fscanf(fp, "%31s", tag) == 1 && strcmp(tag, "TILES") == 0) {
        for (int i = 0; i < total; ++i) {
            unsigned val = 0u;
            if (fscanf(fp, "%u", &val) == 1) {
                map->tiles[i] = (uint16_t)val;
            }
        }
    }

    if (fscanf(fp, "%31s", tag) == 1 && strcmp(tag, "ELEVATION") == 0) {
        for (int i = 0; i < total; ++i) {
            unsigned val = 0u;
            if (fscanf(fp, "%u", &val) == 1) {
                map->elevation[i] = (uint8_t)((val > TILEMAP_MAX_ELEV) ? TILEMAP_MAX_ELEV : val);
            }
        }
    }

    if (fscanf(fp, "%31s", tag) == 1 && strcmp(tag, "COLLISION") == 0) {
        for (int i = 0; i < total; ++i) {
            unsigned val = 0u;
            if (fscanf(fp, "%u", &val) == 1) {
                map->collision[i] = (val != 0u) ? 1u : 0u;
            }
        }
    }

    fclose(fp);
    SDL_Log("[Tilemap] Mappa '%s' caricata (%dx%d celle).", resolved, width, height);
    return true;
}

void tilemap_render(const Tilemap *map, const Tileset *ts, Renderer *renderer, bool show_grid)
{
    if (!map || !ts || !renderer) {
        return;
    }

    const Color white       = { 1.0f, 1.0f, 1.0f, 1.0f };
    const Color south_shade = { 0.92f, 0.92f, 0.96f, 1.0f };
    const Color side_shade  = { 0.75f, 0.77f, 0.84f, 1.0f };
    const Color grid_color  = { 0.95f, 0.98f, 1.0f, 0.28f };

    for (int row = 0; row < map->height; ++row) {
        for (int col = 0; col < map->width; ++col) {
            uint16_t tile_id = tilemap_get_tile(map, col, row);
            uint8_t  elev    = tilemap_get_elevation(map, col, row);
            float    x       = (float)col;
            float    z       = (float)row;
            float    y       = (float)elev * TILEMAP_ELEV_STEP;

            RectUV top_uv = tileset_get_uv(ts, tile_id);
            renderer_draw_tile_xz(renderer, ts->texture, top_uv, x, y, z, 1.0f, 1.0f, white);

            /* Genera automaticamente le pareti verticali 3D se la cella e' rialzata */
            if (elev > 0u) {
                uint16_t wall_id = (tile_id == TILE_ROOF_RED) ? TILE_BUILDING_WALL : TILE_CLIFF_WALL;
                RectUV wall_uv   = tileset_get_uv(ts, wall_id);

                /* Faccia Sud (+Z, rivolta direttamente verso la camera 2.5D) */
                uint8_t south_elev = tilemap_in_bounds(map, col, row + 1)
                                   ? tilemap_get_elevation(map, col, row + 1) : 0u;
                if (elev > south_elev) {
                    float y_bottom = (float)south_elev * TILEMAP_ELEV_STEP;
                    renderer_draw_quad_3d(renderer, ts->texture, wall_uv,
                                          vec3_make(x,        y,        z + 1.0f),
                                          vec3_make(x + 1.0f, y,        z + 1.0f),
                                          vec3_make(x + 1.0f, y_bottom, z + 1.0f),
                                          vec3_make(x,        y_bottom, z + 1.0f),
                                          south_shade);
                }

                /* Faccia Ovest (-X) */
                uint8_t west_elev = tilemap_in_bounds(map, col - 1, row)
                                  ? tilemap_get_elevation(map, col - 1, row) : 0u;
                if (elev > west_elev) {
                    float y_bottom = (float)west_elev * TILEMAP_ELEV_STEP;
                    renderer_draw_quad_3d(renderer, ts->texture, wall_uv,
                                          vec3_make(x, y,        z),
                                          vec3_make(x, y,        z + 1.0f),
                                          vec3_make(x, y_bottom, z + 1.0f),
                                          vec3_make(x, y_bottom, z),
                                          side_shade);
                }

                /* Faccia Est (+X) */
                uint8_t east_elev = tilemap_in_bounds(map, col + 1, row)
                                  ? tilemap_get_elevation(map, col + 1, row) : 0u;
                if (elev > east_elev) {
                    float y_bottom = (float)east_elev * TILEMAP_ELEV_STEP;
                    renderer_draw_quad_3d(renderer, ts->texture, wall_uv,
                                          vec3_make(x + 1.0f, y,        z + 1.0f),
                                          vec3_make(x + 1.0f, y,        z),
                                          vec3_make(x + 1.0f, y_bottom, z),
                                          vec3_make(x + 1.0f, y_bottom, z + 1.0f),
                                          side_shade);
                }
            }
        }
    }

    /* Secondo passaggio separato per la griglia: evita cambi texture continui (1 sola draw call!) */
    if (show_grid) {
        for (int row = 0; row < map->height; ++row) {
            for (int col = 0; col < map->width; ++col) {
                float x = (float)col;
                float z = (float)row;
                float y = tilemap_get_world_y(map, col, row);
                renderer_draw_tile_outline(renderer, x, y, z, 1.0f, 1.0f, 0.03f, grid_color);
            }
        }
    }
}
