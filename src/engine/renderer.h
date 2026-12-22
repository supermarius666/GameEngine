/*
 * renderer.h
 * Batch Renderer 2.5D basato su OpenGL 3.3 Core Profile:
 * - Caricamento shader GLSL da assets/shaders/ (con fallback sicuro)
 * - Dynamic Quad Batching 3D per tile sul piano XZ, pareti verticali e sprite billboard
 * - Depth buffer + alpha cutout per occlusione corretta stile Nintendo DS
 * - Caricamento texture PNG pixel-art (GL_NEAREST) tramite stb_image
 */
#ifndef ENGINE_RENDERER_H
#define ENGINE_RENDERER_H

#include <stdbool.h>
#include <stdint.h>

#include "engine/math3d.h"

#define RENDERER_MAX_BATCH_QUADS 4096

typedef struct Color {
    float r;
    float g;
    float b;
    float a;
} Color;

typedef struct RectUV {
    float u0;
    float v0;
    float u1;
    float v1;
} RectUV;

typedef struct Texture2D {
    uint32_t id;
    int      width;
    int      height;
} Texture2D;

typedef struct Vertex3D {
    float x, y, z;
    float u, v;
    float r, g, b, a;
} Vertex3D;

typedef struct Renderer {
    uint32_t  shader_program;
    uint32_t  batch_vao;
    uint32_t  batch_vbo;
    uint32_t  batch_ebo;
    Texture2D white_texture;
    int32_t   u_view_proj_loc;
    int32_t   u_texture_loc;

    Vertex3D *vertices;
    uint32_t  quad_count;
    uint32_t  current_texture_id;

    /* Statistiche frame corrente (utili per l'Editor Nuklear) */
    uint32_t  stats_quads;
    uint32_t  stats_draw_calls;

    int       logical_width;
    int       logical_height;
    int       viewport_width;
    int       viewport_height;
} Renderer;

/* Risolve un percorso relativo agli asset provando sia "./" sia "../" (utile se lanciato da build/). */
bool renderer_resolve_asset_path(const char *rel_path, char *out_buf, size_t out_buf_size);

/* Inizializza shader 2.5D, buffer dinamici di batching e texture bianca 1x1. */
bool renderer_init(Renderer *renderer, int logical_width, int logical_height, int pixel_width, int pixel_height);

/* Rilascia tutte le risorse GPU e CPU del renderer. */
void renderer_shutdown(Renderer *renderer);

/* Aggiorna dimensioni logiche e viewport OpenGL in pixel. */
void renderer_set_viewport(Renderer *renderer, int logical_width, int logical_height, int pixel_width, int pixel_height);

/* Inizia una scena 2.5D: pulisce colore + depth buffer e imposta la matrice View*Proj. */
void renderer_begin_scene_25d(Renderer *renderer, const Mat4 *view_proj, Color clear_color);

/* Esegue il flush finale di tutti i quad accumulati nel batch corrente. */
void renderer_end_scene_25d(Renderer *renderer);

/* Accoda un quad 3D arbitrario (vertici in ordine: top-left, top-right, bottom-right, bottom-left). */
void renderer_draw_quad_3d(Renderer *renderer,
                           Texture2D texture,
                           RectUV uv,
                           Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3,
                           Color tint);

/* Accoda una tile orizzontale adagiata sul piano XZ alla quota Y specificata. */
void renderer_draw_tile_xz(Renderer *renderer,
                           Texture2D texture,
                           RectUV uv,
                           float x, float y, float z,
                           float w, float d,
                           Color tint);

/* Accoda uno sprite billboard 2.5D ancorato alla base `foot_pos` e inclinato verso la camera. */
void renderer_draw_billboard(Renderer *renderer,
                             Texture2D texture,
                             RectUV uv,
                             Vec3 foot_pos,
                             float width, float height,
                             float tilt_deg,
                             Color tint);

/* Disegna il contorno piatto di una cella sul piano XZ (per griglia Editor e cursore). */
void renderer_draw_tile_outline(Renderer *renderer,
                                float x, float y, float z,
                                float w, float d,
                                float thickness,
                                Color color);

/* Restituisce le coordinate UV intere [0..1]x[0..1]. */
RectUV renderer_uv_full(void);

/* Carica una texture PNG da disco con filtro pixel-art (GL_NEAREST) tramite stb_image. */
Texture2D renderer_load_texture(const char *filepath);

/* Distrugge una texture OpenGL. */
void renderer_destroy_texture(Texture2D *texture);

#endif /* ENGINE_RENDERER_H */
