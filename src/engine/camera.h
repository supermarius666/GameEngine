/*
 * camera.h
 * Camera 2.5D prospettica inclinata stile Nintendo DS / Pokemon SoulSilver,
 * con calcolo raggio mouse 3D per picking delle celle sulla mappa.
 */
#ifndef ENGINE_CAMERA_H
#define ENGINE_CAMERA_H

#include <stdbool.h>
#include "engine/math3d.h"

typedef struct Camera25D {
    Vec3  target;         /* Punto osservato sul piano mappa */
    Vec3  eye;            /* Posizione calcolata dell'occhio in 3D */
    float distance;       /* Distanza camera-target in unita' tile (zoom) */
    float pitch_deg;      /* Inclinazione dall'orizzontale (es. 42 gradi stile DS) */
    float fov_deg;        /* FOV verticale stretto (es. 30 gradi) per bassa distorsione */
    float near_plane;
    float far_plane;
    Mat4  view;
    Mat4  proj;
    Mat4  view_proj;
    Mat4  inv_view_proj;
    bool  has_inverse;
} Camera25D;

/* Inizializza la camera 2.5D con parametri predefiniti ispirati a Pokemon SoulSilver. */
void camera_init(Camera25D *cam, Vec3 initial_target);

/* Ricalcola posizione occhio e matrici View / Projection / Inverse. */
void camera_update(Camera25D *cam, float aspect_ratio);

/* Genera un raggio 3D nello spazio mondo a partire dalle coordinate finestra del mouse. */
bool camera_screen_to_ray(const Camera25D *cam,
                          float mouse_x, float mouse_y,
                          float screen_w, float screen_h,
                          Ray3D *out_ray);

/* Proietta il cursore del mouse sul piano orizzontale Y = ground_y restituendo il punto mondo. */
bool camera_screen_to_ground(const Camera25D *cam,
                             float mouse_x, float mouse_y,
                             float screen_w, float screen_h,
                             float ground_y,
                             Vec3 *out_world);

#endif /* ENGINE_CAMERA_H */
