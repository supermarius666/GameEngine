/*
 * math3d.h
 * Libreria matematica 3D minimale in C11 per rendering 2.5D e raycasting.
 * Matrici 4x4 in formato column-major compatibile nativamente con OpenGL.
 */
#ifndef ENGINE_MATH3D_H
#define ENGINE_MATH3D_H

#include <stdbool.h>

#define MATH_PI 3.14159265358979323846f

typedef struct Vec2 {
    float x;
    float y;
} Vec2;

typedef struct Vec3 {
    float x;
    float y;
    float z;
} Vec3;

typedef struct Mat4 {
    float m[16];
} Mat4;

typedef struct Ray3D {
    Vec3 origin;
    Vec3 dir;
} Ray3D;

/* Utility angoli e scalari */
float math_deg_to_rad(float deg);
float math_clampf(float v, float min_val, float max_val);

/* Operazioni su Vec3 */
Vec3  vec3_make(float x, float y, float z);
Vec3  vec3_add(Vec3 a, Vec3 b);
Vec3  vec3_sub(Vec3 a, Vec3 b);
Vec3  vec3_scale(Vec3 v, float s);
float vec3_dot(Vec3 a, Vec3 b);
Vec3  vec3_cross(Vec3 a, Vec3 b);
float vec3_length(Vec3 v);
Vec3  vec3_normalize(Vec3 v);

/* Operazioni su Mat4 (column-major) */
Mat4  mat4_identity(void);
Mat4  mat4_mul(Mat4 a, Mat4 b);
Mat4  mat4_ortho(float left, float right, float bottom, float top, float z_near, float z_far);
Mat4  mat4_perspective(float fov_y_rad, float aspect, float z_near, float z_far);
Mat4  mat4_look_at(Vec3 eye, Vec3 center, Vec3 up);
bool  mat4_invert(Mat4 in, Mat4 *out);
void  mat4_mul_vec4(Mat4 m, const float v[4], float out[4]);

/* Intersezione raggio 3D con un piano orizzontale Y = plane_y */
bool  ray3d_intersect_plane_y(Ray3D ray, float plane_y, Vec3 *out_hit);

#endif /* ENGINE_MATH3D_H */
