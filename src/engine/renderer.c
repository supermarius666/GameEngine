/*
 * renderer.c
 * Implementazione del Batch Renderer 2.5D OpenGL 3.3 Core Profile.
 */
#include "engine/renderer.h"

#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <stb_image.h>

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Fallback shader integrati nel caso i file in assets/shaders/ non siano raggiungibili */
static const char *k_fallback_vert_src =
    "#version 330 core\n"
    "layout (location = 0) in vec3 a_pos;\n"
    "layout (location = 1) in vec2 a_uv;\n"
    "layout (location = 2) in vec4 a_color;\n"
    "uniform mat4 u_view_proj;\n"
    "out vec2 v_uv;\n"
    "out vec4 v_color;\n"
    "void main(void) {\n"
    "    v_uv = a_uv;\n"
    "    v_color = a_color;\n"
    "    gl_Position = u_view_proj * vec4(a_pos, 1.0);\n"
    "}\n";

static const char *k_fallback_frag_src =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "in vec4 v_color;\n"
    "uniform sampler2D u_texture;\n"
    "out vec4 frag_color;\n"
    "void main(void) {\n"
    "    vec4 c = texture(u_texture, v_uv) * v_color;\n"
    "    if (c.a < 0.1) discard;\n"
    "    frag_color = c;\n"
    "}\n";

bool renderer_resolve_asset_path(const char *rel_path, char *out_buf, size_t out_buf_size)
{
    if (!rel_path || !out_buf || out_buf_size == 0u) {
        return false;
    }

    const char *prefixes[3] = { "", "../", "../../" };
    for (int i = 0; i < 3; ++i) {
        int written = snprintf(out_buf, out_buf_size, "%s%s", prefixes[i], rel_path);
        if (written > 0 && (size_t)written < out_buf_size) {
            FILE *probe = fopen(out_buf, "rb");
            if (probe) {
                fclose(probe);
                return true;
            }
        }
    }

    /* Se il file non esiste ancora (es. primo salvataggio mappa), usa la directory preferita */
    FILE *probe_parent = fopen("../CMakeLists.txt", "rb");
    if (probe_parent) {
        fclose(probe_parent);
        snprintf(out_buf, out_buf_size, "../%s", rel_path);
    } else {
        snprintf(out_buf, out_buf_size, "%s", rel_path);
    }
    return false;
}

static char *read_text_file(const char *rel_path)
{
    char resolved[512];
    if (!renderer_resolve_asset_path(rel_path, resolved, sizeof(resolved))) {
        return NULL;
    }

    FILE *fp = fopen(resolved, "rb");
    if (!fp) {
        return NULL;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    long len = ftell(fp);
    if (len <= 0) {
        fclose(fp);
        return NULL;
    }
    rewind(fp);

    char *buf = (char *)malloc((size_t)len + 1u);
    if (!buf) {
        fclose(fp);
        return NULL;
    }

    size_t read_bytes = fread(buf, 1u, (size_t)len, fp);
    buf[read_bytes] = '\0';
    fclose(fp);
    return buf;
}

static GLuint compile_shader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    GLint ok = GL_FALSE;

    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        char info_log[512];
        glGetShaderInfoLog(shader, (GLsizei)sizeof(info_log), NULL, info_log);
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "[Renderer] Errore compilazione shader: %s", info_log);
        glDeleteShader(shader);
        return 0u;
    }
    return shader;
}

static void renderer_flush(Renderer *renderer)
{
    if (!renderer || renderer->quad_count == 0u) {
        return;
    }

    uint32_t vert_count  = renderer->quad_count * 4u;
    uint32_t index_count = renderer->quad_count * 6u;

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, renderer->current_texture_id);

    glBindVertexArray(renderer->batch_vao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer->batch_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(vert_count * sizeof(Vertex3D)), renderer->vertices);

    glDrawElements(GL_TRIANGLES, (GLsizei)index_count, GL_UNSIGNED_INT, (const void *)0);

    renderer->stats_quads      += renderer->quad_count;
    renderer->stats_draw_calls += 1u;
    renderer->quad_count        = 0u;
}

bool renderer_init(Renderer *renderer, int logical_width, int logical_height, int pixel_width, int pixel_height)
{
    if (!renderer) {
        return false;
    }
    memset(renderer, 0, sizeof(*renderer));

    /* 1. Caricamento shader da assets/shaders/ con fallback sicuro */
    char *vert_file = read_text_file("assets/shaders/world25d.vert");
    char *frag_file = read_text_file("assets/shaders/world25d.frag");

    const char *vert_src = vert_file ? vert_file : k_fallback_vert_src;
    const char *frag_src = frag_file ? frag_file : k_fallback_frag_src;

    GLuint vs = compile_shader(GL_VERTEX_SHADER, vert_src);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, frag_src);
    free(vert_file);
    free(frag_file);

    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    GLuint program = glCreateProgram();
    GLint linked = GL_FALSE;
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char info_log[512];
        glGetProgramInfoLog(program, (GLsizei)sizeof(info_log), NULL, info_log);
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "[Renderer] Errore linking shader program: %s", info_log);
        glDeleteProgram(program);
        return false;
    }

    renderer->shader_program  = program;
    renderer->u_view_proj_loc = glGetUniformLocation(program, "u_view_proj");
    renderer->u_texture_loc   = glGetUniformLocation(program, "u_texture");

    /* 2. Allocazione buffer CPU e VAO/VBO/EBO per il Dynamic Quad Batcher */
    size_t max_vertices = (size_t)RENDERER_MAX_BATCH_QUADS * 4u;
    size_t max_indices  = (size_t)RENDERER_MAX_BATCH_QUADS * 6u;

    renderer->vertices = (Vertex3D *)malloc(max_vertices * sizeof(Vertex3D));
    uint32_t *indices  = (uint32_t *)malloc(max_indices * sizeof(uint32_t));
    if (!renderer->vertices || !indices) {
        free(renderer->vertices);
        free(indices);
        renderer->vertices = NULL;
        glDeleteProgram(program);
        return false;
    }

    for (uint32_t q = 0; q < RENDERER_MAX_BATCH_QUADS; ++q) {
        uint32_t base_v = q * 4u;
        uint32_t base_i = q * 6u;
        indices[base_i + 0u] = base_v + 0u;
        indices[base_i + 1u] = base_v + 1u;
        indices[base_i + 2u] = base_v + 2u;
        indices[base_i + 3u] = base_v + 2u;
        indices[base_i + 4u] = base_v + 3u;
        indices[base_i + 5u] = base_v + 0u;
    }

    glGenVertexArrays(1, &renderer->batch_vao);
    glGenBuffers(1, &renderer->batch_vbo);
    glGenBuffers(1, &renderer->batch_ebo);

    glBindVertexArray(renderer->batch_vao);

    glBindBuffer(GL_ARRAY_BUFFER, renderer->batch_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(max_vertices * sizeof(Vertex3D)), NULL, GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer->batch_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(max_indices * sizeof(uint32_t)), indices, GL_STATIC_DRAW);

    free(indices);

    GLsizei stride = (GLsizei)sizeof(Vertex3D);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (const void *)offsetof(Vertex3D, x));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (const void *)offsetof(Vertex3D, u));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, (const void *)offsetof(Vertex3D, r));

    glBindVertexArray(0);

    /* 3. Texture bianca 1x1 di fallback per disegnare linee/cursori e tinte piene */
    const uint8_t white_pixel[4] = { 255u, 255u, 255u, 255u };
    GLuint white_tex = 0u;
    glGenTextures(1, &white_tex);
    glBindTexture(GL_TEXTURE_2D, white_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white_pixel);
    glBindTexture(GL_TEXTURE_2D, 0);

    renderer->white_texture.id     = white_tex;
    renderer->white_texture.width  = 1;
    renderer->white_texture.height = 1;

    renderer_set_viewport(renderer, logical_width, logical_height, pixel_width, pixel_height);
    return true;
}

void renderer_shutdown(Renderer *renderer)
{
    if (!renderer) {
        return;
    }
    renderer_destroy_texture(&renderer->white_texture);

    if (renderer->batch_ebo) {
        glDeleteBuffers(1, &renderer->batch_ebo);
    }
    if (renderer->batch_vbo) {
        glDeleteBuffers(1, &renderer->batch_vbo);
    }
    if (renderer->batch_vao) {
        glDeleteVertexArrays(1, &renderer->batch_vao);
    }
    if (renderer->shader_program) {
        glDeleteProgram(renderer->shader_program);
    }
    free(renderer->vertices);
    memset(renderer, 0, sizeof(*renderer));
}

void renderer_set_viewport(Renderer *renderer, int logical_width, int logical_height, int pixel_width, int pixel_height)
{
    if (!renderer) {
        return;
    }
    if (logical_width <= 0)  logical_width  = 1;
    if (logical_height <= 0) logical_height = 1;
    if (pixel_width <= 0)    pixel_width    = logical_width;
    if (pixel_height <= 0)   pixel_height   = logical_height;

    renderer->logical_width   = logical_width;
    renderer->logical_height  = logical_height;
    renderer->viewport_width  = pixel_width;
    renderer->viewport_height = pixel_height;
    glViewport(0, 0, (GLsizei)pixel_width, (GLsizei)pixel_height);
}

void renderer_begin_scene_25d(Renderer *renderer, const Mat4 *view_proj, Color clear_color)
{
    if (!renderer || !view_proj) {
        return;
    }

    glViewport(0, 0, (GLsizei)renderer->viewport_width, (GLsizei)renderer->viewport_height);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glClearColor(clear_color.r, clear_color.g, clear_color.b, clear_color.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(renderer->shader_program);
    glUniformMatrix4fv(renderer->u_view_proj_loc, 1, GL_FALSE, view_proj->m);
    glUniform1i(renderer->u_texture_loc, 0);

    renderer->quad_count         = 0u;
    renderer->current_texture_id = renderer->white_texture.id;
    renderer->stats_quads        = 0u;
    renderer->stats_draw_calls   = 0u;
}

void renderer_end_scene_25d(Renderer *renderer)
{
    if (!renderer) {
        return;
    }
    renderer_flush(renderer);
    glBindVertexArray(0);
}

void renderer_draw_quad_3d(Renderer *renderer,
                           Texture2D texture,
                           RectUV uv,
                           Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3,
                           Color tint)
{
    if (!renderer || !renderer->vertices) {
        return;
    }

    uint32_t tex_id = (texture.id != 0u) ? texture.id : renderer->white_texture.id;
    if (renderer->quad_count > 0u && tex_id != renderer->current_texture_id) {
        renderer_flush(renderer);
    }
    if (renderer->quad_count >= RENDERER_MAX_BATCH_QUADS) {
        renderer_flush(renderer);
    }

    renderer->current_texture_id = tex_id;

    Vertex3D *v = &renderer->vertices[renderer->quad_count * 4u];
    v[0] = (Vertex3D){ p0.x, p0.y, p0.z, uv.u0, uv.v0, tint.r, tint.g, tint.b, tint.a };
    v[1] = (Vertex3D){ p1.x, p1.y, p1.z, uv.u1, uv.v0, tint.r, tint.g, tint.b, tint.a };
    v[2] = (Vertex3D){ p2.x, p2.y, p2.z, uv.u1, uv.v1, tint.r, tint.g, tint.b, tint.a };
    v[3] = (Vertex3D){ p3.x, p3.y, p3.z, uv.u0, uv.v1, tint.r, tint.g, tint.b, tint.a };

    renderer->quad_count += 1u;
}

void renderer_draw_tile_xz(Renderer *renderer,
                           Texture2D texture,
                           RectUV uv,
                           float x, float y, float z,
                           float w, float d,
                           Color tint)
{
    Vec3 p0 = vec3_make(x,     y, z);
    Vec3 p1 = vec3_make(x + w, y, z);
    Vec3 p2 = vec3_make(x + w, y, z + d);
    Vec3 p3 = vec3_make(x,     y, z + d);
    renderer_draw_quad_3d(renderer, texture, uv, p0, p1, p2, p3, tint);
}

void renderer_draw_billboard(Renderer *renderer,
                             Texture2D texture,
                             RectUV uv,
                             Vec3 foot_pos,
                             float width, float height,
                             float tilt_deg,
                             Color tint)
{
    float half_w   = width * 0.5f;
    float tilt_rad = math_deg_to_rad(tilt_deg);
    /*
     * Il billboard poggia sulla quota foot_pos.y e si inclina leggermente indietro (-Z)
     * per restare parallelo/leggibile rispetto alla camera inclinata stile Nintendo DS
     * senza mai intersecare il pavimento sotto foot_pos.y.
     */
    float top_dy =  height * cosf(tilt_rad);
    float top_dz = -height * sinf(tilt_rad);

    Vec3 p0 = vec3_make(foot_pos.x - half_w, foot_pos.y + top_dy, foot_pos.z + top_dz);
    Vec3 p1 = vec3_make(foot_pos.x + half_w, foot_pos.y + top_dy, foot_pos.z + top_dz);
    Vec3 p2 = vec3_make(foot_pos.x + half_w, foot_pos.y,          foot_pos.z);
    Vec3 p3 = vec3_make(foot_pos.x - half_w, foot_pos.y,          foot_pos.z);

    renderer_draw_quad_3d(renderer, texture, uv, p0, p1, p2, p3, tint);
}

void renderer_draw_tile_outline(Renderer *renderer,
                                float x, float y, float z,
                                float w, float d,
                                float thickness,
                                Color color)
{
    if (!renderer) {
        return;
    }
    RectUV uv = renderer_uv_full();
    float y_off = y + 0.006f;

    /* Nord, Sud, Ovest, Est */
    renderer_draw_tile_xz(renderer, renderer->white_texture, uv, x, y_off, z, w, thickness, color);
    renderer_draw_tile_xz(renderer, renderer->white_texture, uv, x, y_off, z + d - thickness, w, thickness, color);
    renderer_draw_tile_xz(renderer, renderer->white_texture, uv, x, y_off, z, thickness, d, color);
    renderer_draw_tile_xz(renderer, renderer->white_texture, uv, x + w - thickness, y_off, z, thickness, d, color);
}

RectUV renderer_uv_full(void)
{
    RectUV uv = { 0.0f, 0.0f, 1.0f, 1.0f };
    return uv;
}

Texture2D renderer_load_texture(const char *filepath)
{
    Texture2D tex = { 0u, 0, 0 };
    if (!filepath) {
        return tex;
    }

    char resolved[512];
    renderer_resolve_asset_path(filepath, resolved, sizeof(resolved));

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_set_flip_vertically_on_load(0);
    unsigned char *pixels = stbi_load(resolved, &width, &height, &channels, 4);
    if (!pixels) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,
                     "[Renderer] Impossibile caricare la texture '%s': %s",
                     resolved, stbi_failure_reason());
        return tex;
    }

    GLuint gl_tex = 0u;
    glGenTextures(1, &gl_tex);
    glBindTexture(GL_TEXTURE_2D, gl_tex);

    /* Filtro GL_NEAREST fondamentale per mantenere i pixel 16x16 nitidi senza blur */
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)width, (GLsizei)height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);

    tex.id     = gl_tex;
    tex.width  = width;
    tex.height = height;
    return tex;
}

void renderer_destroy_texture(Texture2D *texture)
{
    if (!texture || texture->id == 0u) {
        return;
    }
    GLuint id = texture->id;
    glDeleteTextures(1, &id);
    texture->id     = 0u;
    texture->width  = 0;
    texture->height = 0;
}
