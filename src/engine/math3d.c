/*
 * math3d.c
 * Implementazione funzioni vettoriali, matriciali e ray-plane intersection.
 */
#include "engine/math3d.h"

#include <math.h>
#include <string.h>

float math_deg_to_rad(float deg)
{
    return deg * (MATH_PI / 180.0f);
}

float math_clampf(float v, float min_val, float max_val)
{
    if (v < min_val) return min_val;
    if (v > max_val) return max_val;
    return v;
}

Vec3 vec3_make(float x, float y, float z)
{
    Vec3 r = { x, y, z };
    return r;
}

Vec3 vec3_add(Vec3 a, Vec3 b)
{
    Vec3 r = { a.x + b.x, a.y + b.y, a.z + b.z };
    return r;
}

Vec3 vec3_sub(Vec3 a, Vec3 b)
{
    Vec3 r = { a.x - b.x, a.y - b.y, a.z - b.z };
    return r;
}

Vec3 vec3_scale(Vec3 v, float s)
{
    Vec3 r = { v.x * s, v.y * s, v.z * s };
    return r;
}

float vec3_dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 vec3_cross(Vec3 a, Vec3 b)
{
    Vec3 r = {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
    return r;
}

float vec3_length(Vec3 v)
{
    return sqrtf(vec3_dot(v, v));
}

Vec3 vec3_normalize(Vec3 v)
{
    float len = vec3_length(v);
    if (len < 1e-7f) {
        Vec3 zero = { 0.0f, 0.0f, 0.0f };
        return zero;
    }
    return vec3_scale(v, 1.0f / len);
}

Mat4 mat4_identity(void)
{
    Mat4 out;
    memset(&out, 0, sizeof(out));
    out.m[0]  = 1.0f;
    out.m[5]  = 1.0f;
    out.m[10] = 1.0f;
    out.m[15] = 1.0f;
    return out;
}

Mat4 mat4_mul(Mat4 a, Mat4 b)
{
    Mat4 out;
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            out.m[col * 4 + row] =
                a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return out;
}

Mat4 mat4_ortho(float left, float right, float bottom, float top, float z_near, float z_far)
{
    Mat4 out;
    memset(&out, 0, sizeof(out));
    out.m[0]  =  2.0f / (right - left);
    out.m[5]  =  2.0f / (top - bottom);
    out.m[10] = -2.0f / (z_far - z_near);
    out.m[12] = -(right + left) / (right - left);
    out.m[13] = -(top + bottom) / (top - bottom);
    out.m[14] = -(z_far + z_near) / (z_far - z_near);
    out.m[15] =  1.0f;
    return out;
}

Mat4 mat4_perspective(float fov_y_rad, float aspect, float z_near, float z_far)
{
    Mat4 out;
    memset(&out, 0, sizeof(out));
    float f = 1.0f / tanf(fov_y_rad * 0.5f);

    out.m[0]  = f / aspect;
    out.m[5]  = f;
    out.m[10] = (z_far + z_near) / (z_near - z_far);
    out.m[11] = -1.0f;
    out.m[14] = (2.0f * z_far * z_near) / (z_near - z_far);
    return out;
}

Mat4 mat4_look_at(Vec3 eye, Vec3 center, Vec3 up)
{
    Vec3 f = vec3_normalize(vec3_sub(center, eye));
    Vec3 s = vec3_normalize(vec3_cross(f, up));
    Vec3 u = vec3_cross(s, f);

    Mat4 out = mat4_identity();
    out.m[0]  =  s.x;
    out.m[4]  =  s.y;
    out.m[8]  =  s.z;
    out.m[12] = -vec3_dot(s, eye);

    out.m[1]  =  u.x;
    out.m[5]  =  u.y;
    out.m[9]  =  u.z;
    out.m[13] = -vec3_dot(u, eye);

    out.m[2]  = -f.x;
    out.m[6]  = -f.y;
    out.m[10] = -f.z;
    out.m[14] =  vec3_dot(f, eye);
    return out;
}

void mat4_mul_vec4(Mat4 m, const float v[4], float out[4])
{
    for (int row = 0; row < 4; ++row) {
        out[row] = m.m[0 * 4 + row] * v[0] +
                   m.m[1 * 4 + row] * v[1] +
                   m.m[2 * 4 + row] * v[2] +
                   m.m[3 * 4 + row] * v[3];
    }
}

bool mat4_invert(Mat4 in, Mat4 *out)
{
    if (!out) {
        return false;
    }

    const float *m = in.m;
    float inv[16];

    inv[0] =  m[5]  * m[10] * m[15] - m[5]  * m[11] * m[14] - m[9]  * m[6]  * m[15] +
              m[9]  * m[7]  * m[14] + m[13] * m[6]  * m[11] - m[13] * m[7]  * m[10];
    inv[4] = -m[4]  * m[10] * m[15] + m[4]  * m[11] * m[14] + m[8]  * m[6]  * m[15] -
              m[8]  * m[7]  * m[14] - m[12] * m[6]  * m[11] + m[12] * m[7]  * m[10];
    inv[8] =  m[4]  * m[9]  * m[15] - m[4]  * m[11] * m[13] - m[8]  * m[5]  * m[15] +
              m[8]  * m[7]  * m[13] + m[12] * m[5]  * m[11] - m[12] * m[7]  * m[9];
    inv[12] = -m[4] * m[9]  * m[14] + m[4]  * m[10] * m[13] + m[8]  * m[5]  * m[14] -
               m[8] * m[6]  * m[13] - m[12] * m[5]  * m[10] + m[12] * m[6]  * m[9];

    inv[1] = -m[1]  * m[10] * m[15] + m[1]  * m[11] * m[14] + m[9]  * m[2]  * m[15] -
              m[9]  * m[3]  * m[14] - m[13] * m[2]  * m[11] + m[13] * m[3]  * m[10];
    inv[5] =  m[0]  * m[10] * m[15] - m[0]  * m[11] * m[14] - m[8]  * m[2]  * m[15] +
              m[8]  * m[3]  * m[14] + m[12] * m[2]  * m[11] - m[12] * m[3]  * m[10];
    inv[9] = -m[0]  * m[9]  * m[15] + m[0]  * m[11] * m[13] + m[8]  * m[1]  * m[15] -
              m[8]  * m[3]  * m[13] - m[12] * m[1]  * m[11] + m[12] * m[3]  * m[9];
    inv[13] = m[0]  * m[9]  * m[14] - m[0]  * m[10] * m[13] - m[8]  * m[1]  * m[14] +
              m[8]  * m[2]  * m[13] + m[12] * m[1]  * m[10] - m[12] * m[2]  * m[9];

    inv[2] =  m[1]  * m[6]  * m[15] - m[1]  * m[7]  * m[14] - m[5]  * m[2]  * m[15] +
              m[5]  * m[3]  * m[14] + m[13] * m[2]  * m[7]  - m[13] * m[3]  * m[6];
    inv[6] = -m[0]  * m[6]  * m[15] + m[0]  * m[7]  * m[14] + m[4]  * m[2]  * m[15] -
              m[4]  * m[3]  * m[14] - m[12] * m[2]  * m[7]  + m[12] * m[3]  * m[6];
    inv[10] = m[0]  * m[5]  * m[15] - m[0]  * m[7]  * m[13] - m[4]  * m[1]  * m[15] +
              m[4]  * m[3]  * m[13] + m[12] * m[1]  * m[7]  - m[12] * m[3]  * m[5];
    inv[14] = -m[0] * m[5]  * m[14] + m[0]  * m[6]  * m[13] + m[4]  * m[1]  * m[14] -
               m[4] * m[2]  * m[13] - m[12] * m[1]  * m[6]  + m[12] * m[2]  * m[5];

    inv[3] = -m[1]  * m[6]  * m[11] + m[1]  * m[7]  * m[10] + m[5]  * m[2]  * m[11] -
              m[5]  * m[3]  * m[10] - m[9]  * m[2]  * m[7]  + m[9]  * m[3]  * m[6];
    inv[7] =  m[0]  * m[6]  * m[11] - m[0]  * m[7]  * m[10] - m[4]  * m[2]  * m[11] +
              m[4]  * m[3]  * m[10] + m[8]  * m[2]  * m[7]  - m[8]  * m[3]  * m[6];
    inv[11] = -m[0] * m[5]  * m[11] + m[0]  * m[7]  * m[9]  + m[4]  * m[1]  * m[11] -
               m[4] * m[3]  * m[9]  - m[8]  * m[1]  * m[7]  + m[8]  * m[3]  * m[5];
    inv[15] = m[0]  * m[5]  * m[10] - m[0]  * m[6]  * m[9]  - m[4]  * m[1]  * m[10] +
              m[4]  * m[2]  * m[9]  + m[8]  * m[1]  * m[6]  - m[8]  * m[2]  * m[5];

    float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
    if (fabsf(det) < 1e-8f) {
        return false;
    }

    float inv_det = 1.0f / det;
    for (int i = 0; i < 16; ++i) {
        out->m[i] = inv[i] * inv_det;
    }
    return true;
}

bool ray3d_intersect_plane_y(Ray3D ray, float plane_y, Vec3 *out_hit)
{
    if (!out_hit || fabsf(ray.dir.y) < 1e-6f) {
        return false;
    }
    float t = (plane_y - ray.origin.y) / ray.dir.y;
    if (t < 0.0f) {
        return false;
    }
    *out_hit = vec3_add(ray.origin, vec3_scale(ray.dir, t));
    return true;
}
