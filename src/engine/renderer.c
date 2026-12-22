/*
 * renderer.c
 * Implementazione OpenGL 3.3 Core Profile per il rendering 2D del motore.
 */
#include "engine/renderer.h"

#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <stb_image.h>
#include <string.h>

/* Shader base 2D compatibili con OpenGL 3.3 Core Profile */
static const char *k_quad_vertex_shader_src =
    "#version 330 core\n"
    "layout (location = 0) in vec2 a_pos;\n"
    "layout (location = 1) in vec2 a_uv;\n"
    "uniform mat4 u_projection;\n"
    "uniform mat4 u_model;\n"
    "out vec2 v_uv;\n"
    "void main(void) {\n"
    "    v_uv = a_uv;\n"
    "    gl_Position = u_projection * u_model * vec4(a_pos, 0.0, 1.0);\n"
    "}\n";

static const char *k_quad_fragment_shader_src =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "uniform sampler2D u_texture;\n"
    "uniform vec4 u_color;\n"
    "out vec4 frag_color;\n"
    "void main(void) {\n"
    "    frag_color = texture(u_texture, v_uv) * u_color;\n"
    "}\n";

/* Costruisce una matrice di proiezione ortografica column-major per OpenGL. */
static void mat4_ortho(float out[16], float left, float right, float bottom, float top, float near_val, float far_val)
{
    memset(out, 0, sizeof(float) * 16u);
    out[0]  =  2.0f / (right - left);
    out[5]  =  2.0f / (top - bottom);
    out[10] = -2.0f / (far_val - near_val);
    out[12] = -(right + left) / (right - left);
    out[13] = -(top + bottom) / (top - bottom);
    out[14] = -(far_val + near_val) / (far_val - near_val);
    out[15] =  1.0f;
}

/* Costruisce una matrice modello 2D column-major (traslazione + scala). */
static void mat4_model_2d(float out[16], float x, float y, float w, float h)
{
    memset(out, 0, sizeof(float) * 16u);
    out[0]  = w;
    out[5]  = h;
    out[10] = 1.0f;
    out[12] = x;
    out[13] = y;
    out[15] = 1.0f;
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

bool renderer_init(Renderer *renderer, int logical_width, int logical_height, int pixel_width, int pixel_height)
{
    if (!renderer) {
        return false;
    }
    memset(renderer, 0, sizeof(*renderer));

    /* 1. Compilazione e linking dello shader 2D */
    GLuint vs = compile_shader(GL_VERTEX_SHADER, k_quad_vertex_shader_src);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, k_quad_fragment_shader_src);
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

    renderer->shader_program   = program;
    renderer->u_projection_loc = glGetUniformLocation(program, "u_projection");
    renderer->u_model_loc      = glGetUniformLocation(program, "u_model");
    renderer->u_color_loc      = glGetUniformLocation(program, "u_color");
    renderer->u_texture_loc    = glGetUniformLocation(program, "u_texture");

    /* 2. Creazione VAO/VBO/EBO per un quad unitario [0,1]x[0,1] */
    const float quad_vertices[] = {
        /* pos.x, pos.y, uv.u, uv.v */
        0.0f, 0.0f, 0.0f, 0.0f, /* In alto a sinistra */
        1.0f, 0.0f, 1.0f, 0.0f, /* In alto a destra   */
        1.0f, 1.0f, 1.0f, 1.0f, /* In basso a destra  */
        0.0f, 1.0f, 0.0f, 1.0f  /* In basso a sinistra*/
    };
    const uint32_t quad_indices[] = {
        0u, 1u, 2u,
        2u, 3u, 0u
    };

    glGenVertexArrays(1, &renderer->quad_vao);
    glGenBuffers(1, &renderer->quad_vbo);
    glGenBuffers(1, &renderer->quad_ebo);

    glBindVertexArray(renderer->quad_vao);

    glBindBuffer(GL_ARRAY_BUFFER, renderer->quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer->quad_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)sizeof(quad_indices), quad_indices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, (GLsizei)(4u * sizeof(float)), (const void *)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, (GLsizei)(4u * sizeof(float)), (const void *)(2u * sizeof(float)));

    glBindVertexArray(0);

    /* 3. Texture bianca 1x1 di fallback per disegnare quad colorati con lo stesso shader */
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

    /* 4. Configurazione iniziale viewport e matrice ortografica */
    renderer_set_viewport(renderer, logical_width, logical_height, pixel_width, pixel_height);

    return true;
}

void renderer_shutdown(Renderer *renderer)
{
    if (!renderer) {
        return;
    }
    renderer_destroy_texture(&renderer->white_texture);

    if (renderer->quad_ebo) {
        glDeleteBuffers(1, &renderer->quad_ebo);
    }
    if (renderer->quad_vbo) {
        glDeleteBuffers(1, &renderer->quad_vbo);
    }
    if (renderer->quad_vao) {
        glDeleteVertexArrays(1, &renderer->quad_vao);
    }
    if (renderer->shader_program) {
        glDeleteProgram(renderer->shader_program);
    }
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

    /* Origine (0,0) in alto a sinistra, (logical_width, logical_height) in basso a destra */
    mat4_ortho(renderer->projection, 0.0f, (float)logical_width, (float)logical_height, 0.0f, -1.0f, 1.0f);
    glViewport(0, 0, (GLsizei)pixel_width, (GLsizei)pixel_height);
}

void renderer_begin_frame(Renderer *renderer, Color clear_color)
{
    if (!renderer) {
        return;
    }
    glViewport(0, 0, (GLsizei)renderer->viewport_width, (GLsizei)renderer->viewport_height);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glClearColor(clear_color.r, clear_color.g, clear_color.b, clear_color.a);
    glClear(GL_COLOR_BUFFER_BIT);
}

void renderer_draw_sprite(Renderer *renderer, Texture2D texture, float x, float y, float w, float h, Color tint)
{
    if (!renderer || !renderer->shader_program) {
        return;
    }

    uint32_t tex_id = (texture.id != 0u) ? texture.id : renderer->white_texture.id;
    float model[16];
    mat4_model_2d(model, x, y, w, h);

    glUseProgram(renderer->shader_program);
    glUniformMatrix4fv(renderer->u_projection_loc, 1, GL_FALSE, renderer->projection);
    glUniformMatrix4fv(renderer->u_model_loc, 1, GL_FALSE, model);
    glUniform4f(renderer->u_color_loc, tint.r, tint.g, tint.b, tint.a);
    glUniform1i(renderer->u_texture_loc, 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex_id);

    glBindVertexArray(renderer->quad_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (const void *)0);
    glBindVertexArray(0);
}

void renderer_draw_quad(Renderer *renderer, float x, float y, float w, float h, Color color)
{
    if (!renderer) {
        return;
    }
    renderer_draw_sprite(renderer, renderer->white_texture, x, y, w, h, color);
}

Texture2D renderer_load_texture(const char *filepath)
{
    Texture2D tex = { 0u, 0, 0 };
    if (!filepath) {
        return tex;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_set_flip_vertically_on_load(0);
    unsigned char *pixels = stbi_load(filepath, &width, &height, &channels, 4);
    if (!pixels) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER,
                     "[Renderer] Impossibile caricare la texture '%s': %s",
                     filepath, stbi_failure_reason());
        return tex;
    }

    GLuint gl_tex = 0u;
    glGenTextures(1, &gl_tex);
    glBindTexture(GL_TEXTURE_2D, gl_tex);

    /* Filtro GL_NEAREST ideale per sprite pixel-art stile Nintendo DS / SoulSilver */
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
