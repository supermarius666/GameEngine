/*
 * renderer.h
 * Renderer 2D basato su OpenGL 3.3 Core Profile con proiezione ortografica,
 * shader per quad/sprite e caricamento texture PNG tramite stb_image.
 */
#ifndef ENGINE_RENDERER_H
#define ENGINE_RENDERER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct Color {
    float r;
    float g;
    float b;
    float a;
} Color;

typedef struct Texture2D {
    uint32_t id;
    int      width;
    int      height;
} Texture2D;

typedef struct Renderer {
    uint32_t  shader_program;
    uint32_t  quad_vao;
    uint32_t  quad_vbo;
    uint32_t  quad_ebo;
    Texture2D white_texture;
    int32_t   u_projection_loc;
    int32_t   u_model_loc;
    int32_t   u_color_loc;
    int32_t   u_texture_loc;
    int       logical_width;
    int       logical_height;
    int       viewport_width;
    int       viewport_height;
    float     projection[16];
} Renderer;

/* Inizializza la pipeline OpenGL 3.3 Core (shader, VAO/VBO/EBO, texture fallback, matrice ortografica). */
bool renderer_init(Renderer *renderer, int logical_width, int logical_height, int pixel_width, int pixel_height);

/* Rilascia tutte le risorse OpenGL allocate dal renderer. */
void renderer_shutdown(Renderer *renderer);

/* Aggiorna la viewport in pixel e la matrice di proiezione ortografica logica. */
void renderer_set_viewport(Renderer *renderer, int logical_width, int logical_height, int pixel_width, int pixel_height);

/* Pulisce il framebuffer e imposta lo stato OpenGL per il rendering 2D del frame. */
void renderer_begin_frame(Renderer *renderer, Color clear_color);

/* Disegna un rettangolo/quad pieno colorato in coordinate schermo (origine in alto a sinistra). */
void renderer_draw_quad(Renderer *renderer, float x, float y, float w, float h, Color color);

/* Disegna uno sprite 2D texturizzato moltiplicato per il colore `tint`. */
void renderer_draw_sprite(Renderer *renderer, Texture2D texture, float x, float y, float w, float h, Color tint);

/* Carica una texture PNG da disco con filtro pixel-art (GL_NEAREST) tramite stb_image. */
Texture2D renderer_load_texture(const char *filepath);

/* Distrugge una texture OpenGL precedentemente caricata. */
void renderer_destroy_texture(Texture2D *texture);

#endif /* ENGINE_RENDERER_H */
