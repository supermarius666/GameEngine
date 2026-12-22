/*
 * camera.c
 * Implementazione Camera 2.5D e unprojection del mouse sul piano XZ della mappa.
 */
#include "engine/camera.h"

#include <math.h>
#include <string.h>

void camera_init(Camera25D *cam, Vec3 initial_target)
{
    if (!cam) {
        return;
    }
    memset(cam, 0, sizeof(*cam));

    cam->target     = initial_target;
    cam->distance   = 15.0f;
    cam->pitch_deg  = 42.0f;
    cam->fov_deg    = 30.0f;
    cam->near_plane = 0.2f;
    cam->far_plane  = 200.0f;

    camera_update(cam, 16.0f / 9.0f);
}

void camera_update(Camera25D *cam, float aspect_ratio)
{
    if (!cam) {
        return;
    }
    if (aspect_ratio <= 0.01f) {
        aspect_ratio = 16.0f / 9.0f;
    }

    cam->pitch_deg = math_clampf(cam->pitch_deg, 18.0f, 80.0f);
    cam->distance  = math_clampf(cam->distance,  4.0f,  60.0f);
    cam->fov_deg   = math_clampf(cam->fov_deg,   15.0f, 65.0f);

    float pitch_rad = math_deg_to_rad(cam->pitch_deg);
    cam->eye.x = cam->target.x;
    cam->eye.y = cam->target.y + cam->distance * sinf(pitch_rad);
    cam->eye.z = cam->target.z + cam->distance * cosf(pitch_rad);

    cam->view      = mat4_look_at(cam->eye, cam->target, vec3_make(0.0f, 1.0f, 0.0f));
    cam->proj      = mat4_perspective(math_deg_to_rad(cam->fov_deg), aspect_ratio, cam->near_plane, cam->far_plane);
    cam->view_proj = mat4_mul(cam->proj, cam->view);
    cam->has_inverse = mat4_invert(cam->view_proj, &cam->inv_view_proj);
}

bool camera_screen_to_ray(const Camera25D *cam,
                          float mouse_x, float mouse_y,
                          float screen_w, float screen_h,
                          Ray3D *out_ray)
{
    if (!cam || !out_ray || !cam->has_inverse || screen_w <= 0.0f || screen_h <= 0.0f) {
        return false;
    }

    float ndc_x = (2.0f * mouse_x / screen_w) - 1.0f;
    float ndc_y = 1.0f - (2.0f * mouse_y / screen_h);

    float clip_near[4] = { ndc_x, ndc_y, -1.0f, 1.0f };
    float clip_far[4]  = { ndc_x, ndc_y,  1.0f, 1.0f };
    float world_near[4];
    float world_far[4];

    mat4_mul_vec4(cam->inv_view_proj, clip_near, world_near);
    mat4_mul_vec4(cam->inv_view_proj, clip_far,  world_far);

    if (fabsf(world_near[3]) < 1e-7f || fabsf(world_far[3]) < 1e-7f) {
        return false;
    }

    Vec3 p_near = vec3_make(world_near[0] / world_near[3],
                            world_near[1] / world_near[3],
                            world_near[2] / world_near[3]);
    Vec3 p_far  = vec3_make(world_far[0]  / world_far[3],
                            world_far[1]  / world_far[3],
                            world_far[2]  / world_far[3]);

    out_ray->origin = p_near;
    out_ray->dir    = vec3_normalize(vec3_sub(p_far, p_near));
    return true;
}

bool camera_screen_to_ground(const Camera25D *cam,
                             float mouse_x, float mouse_y,
                             float screen_w, float screen_h,
                             float ground_y,
                             Vec3 *out_world)
{
    Ray3D ray;
    if (!camera_screen_to_ray(cam, mouse_x, mouse_y, screen_w, screen_h, &ray)) {
        return false;
    }
    return ray3d_intersect_plane_y(ray, ground_y, out_world);
}
