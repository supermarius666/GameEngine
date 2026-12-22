/*
 * nuklear_sdl3_gl3.c
 * Implementazione C11 del backend Nuklear per SDL3 + OpenGL 3.3 Core Profile.
 */
#define NK_IMPLEMENTATION
#include "nuklear_sdl3_gl3.h"

#include <glad/gl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct NkSdlDevice {
    struct nk_buffer            cmds;
    struct nk_draw_null_texture tex_null;
    GLuint                      vbo;
    GLuint                      vao;
    GLuint                      ebo;
    GLuint                      prog;
    GLuint                      vert_shdr;
    GLuint                      frag_shdr;
    GLint                       attrib_pos;
    GLint                       attrib_uv;
    GLint                       attrib_col;
    GLint                       uniform_tex;
    GLint                       uniform_proj;
    GLuint                      font_tex;
} NkSdlDevice;

typedef struct NkSdlVertex {
    float   position[2];
    float   uv[2];
    nk_byte col[4];
} NkSdlVertex;

static struct {
    SDL_Window            *win;
    NkSdlDevice            ogl;
    struct nk_context      ctx;
    struct nk_font_atlas   atlas;
    uint64_t               time_of_last_frame_ns;
    bool                   initialized;
} g_nk_sdl;

static GLuint nk_sdl3_compile_shader(GLenum type, const GLchar *source)
{
    GLuint shdr = glCreateShader(type);
    GLint status = GL_FALSE;

    glShaderSource(shdr, 1, &source, NULL);
    glCompileShader(shdr);
    glGetShaderiv(shdr, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE) {
        char log[512];
        glGetShaderInfoLog(shdr, (GLsizei)sizeof(log), NULL, log);
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "[Nuklear GL3] Errore compilazione shader: %s", log);
        glDeleteShader(shdr);
        return 0;
    }
    return shdr;
}

static bool nk_sdl3_device_create(void)
{
    static const GLchar *vertex_shader =
        "#version 330 core\n"
        "uniform mat4 ProjMtx;\n"
        "in vec2 Position;\n"
        "in vec2 TexCoord;\n"
        "in vec4 Color;\n"
        "out vec2 Frag_UV;\n"
        "out vec4 Frag_Color;\n"
        "void main(void) {\n"
        "    Frag_UV = TexCoord;\n"
        "    Frag_Color = Color;\n"
        "    gl_Position = ProjMtx * vec4(Position.xy, 0.0, 1.0);\n"
        "}\n";

    static const GLchar *fragment_shader =
        "#version 330 core\n"
        "precision mediump float;\n"
        "uniform sampler2D Texture;\n"
        "in vec2 Frag_UV;\n"
        "in vec4 Frag_Color;\n"
        "out vec4 Out_Color;\n"
        "void main(void) {\n"
        "    Out_Color = Frag_Color * texture(Texture, Frag_UV.st);\n"
        "}\n";

    NkSdlDevice *dev = &g_nk_sdl.ogl;
    GLint status = GL_FALSE;

    nk_buffer_init_default(&dev->cmds);

    dev->vert_shdr = nk_sdl3_compile_shader(GL_VERTEX_SHADER, vertex_shader);
    dev->frag_shdr = nk_sdl3_compile_shader(GL_FRAGMENT_SHADER, fragment_shader);
    if (!dev->vert_shdr || !dev->frag_shdr) {
        return false;
    }

    dev->prog = glCreateProgram();
    glAttachShader(dev->prog, dev->vert_shdr);
    glAttachShader(dev->prog, dev->frag_shdr);
    glLinkProgram(dev->prog);
    glGetProgramiv(dev->prog, GL_LINK_STATUS, &status);
    if (status != GL_TRUE) {
        char log[512];
        glGetProgramInfoLog(dev->prog, (GLsizei)sizeof(log), NULL, log);
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "[Nuklear GL3] Errore linking program: %s", log);
        return false;
    }

    dev->uniform_tex  = glGetUniformLocation(dev->prog, "Texture");
    dev->uniform_proj = glGetUniformLocation(dev->prog, "ProjMtx");
    dev->attrib_pos   = glGetAttribLocation(dev->prog, "Position");
    dev->attrib_uv    = glGetAttribLocation(dev->prog, "TexCoord");
    dev->attrib_col   = glGetAttribLocation(dev->prog, "Color");

    {
        GLsizei vs = (GLsizei)sizeof(NkSdlVertex);
        size_t vp = offsetof(NkSdlVertex, position);
        size_t vt = offsetof(NkSdlVertex, uv);
        size_t vc = offsetof(NkSdlVertex, col);

        glGenBuffers(1, &dev->vbo);
        glGenBuffers(1, &dev->ebo);
        glGenVertexArrays(1, &dev->vao);

        glBindVertexArray(dev->vao);
        glBindBuffer(GL_ARRAY_BUFFER, dev->vbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, dev->ebo);

        glEnableVertexAttribArray((GLuint)dev->attrib_pos);
        glEnableVertexAttribArray((GLuint)dev->attrib_uv);
        glEnableVertexAttribArray((GLuint)dev->attrib_col);

        glVertexAttribPointer((GLuint)dev->attrib_pos, 2, GL_FLOAT, GL_FALSE, vs, (const void *)vp);
        glVertexAttribPointer((GLuint)dev->attrib_uv,  2, GL_FLOAT, GL_FALSE, vs, (const void *)vt);
        glVertexAttribPointer((GLuint)dev->attrib_col, 4, GL_UNSIGNED_BYTE, GL_TRUE, vs, (const void *)vc);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return true;
}

static void nk_sdl3_device_upload_atlas(const void *image, int width, int height)
{
    NkSdlDevice *dev = &g_nk_sdl.ogl;
    glGenTextures(1, &dev->font_tex);
    glBindTexture(GL_TEXTURE_2D, dev->font_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)width, (GLsizei)height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, image);
    glBindTexture(GL_TEXTURE_2D, 0);
}

static void nk_sdl3_device_destroy(void)
{
    NkSdlDevice *dev = &g_nk_sdl.ogl;
    if (dev->prog) {
        if (dev->vert_shdr) {
            glDetachShader(dev->prog, dev->vert_shdr);
        }
        if (dev->frag_shdr) {
            glDetachShader(dev->prog, dev->frag_shdr);
        }
        glDeleteProgram(dev->prog);
    }
    if (dev->vert_shdr) {
        glDeleteShader(dev->vert_shdr);
    }
    if (dev->frag_shdr) {
        glDeleteShader(dev->frag_shdr);
    }
    if (dev->font_tex) {
        glDeleteTextures(1, &dev->font_tex);
    }
    if (dev->vao) {
        glDeleteVertexArrays(1, &dev->vao);
    }
    if (dev->vbo) {
        glDeleteBuffers(1, &dev->vbo);
    }
    if (dev->ebo) {
        glDeleteBuffers(1, &dev->ebo);
    }
    nk_buffer_free(&dev->cmds);
}

static void nk_sdl3_clipboard_paste(nk_handle usr, struct nk_text_edit *edit)
{
    (void)usr;
    char *text = SDL_GetClipboardText();
    if (text) {
        if (text[0] != '\0') {
            nk_textedit_paste(edit, text, nk_strlen(text));
        }
        SDL_free(text);
    }
}

static void nk_sdl3_clipboard_copy(nk_handle usr, const char *text, int len)
{
    (void)usr;
    if (!text || len <= 0) {
        return;
    }
    char *str = (char *)malloc((size_t)len + 1u);
    if (!str) {
        return;
    }
    memcpy(str, text, (size_t)len);
    str[len] = '\0';
    SDL_SetClipboardText(str);
    free(str);
}

struct nk_context *nk_sdl3_init(SDL_Window *win)
{
    memset(&g_nk_sdl, 0, sizeof(g_nk_sdl));
    g_nk_sdl.win = win;

    nk_init_default(&g_nk_sdl.ctx, NULL);
    g_nk_sdl.ctx.clip.copy     = nk_sdl3_clipboard_copy;
    g_nk_sdl.ctx.clip.paste    = nk_sdl3_clipboard_paste;
    g_nk_sdl.ctx.clip.userdata = nk_handle_ptr(NULL);

    if (!nk_sdl3_device_create()) {
        nk_free(&g_nk_sdl.ctx);
        return NULL;
    }

    /* Baking dell'atlas con il font integrato ProggyClean di Nuklear */
    {
        const void *image = NULL;
        int w = 0;
        int h = 0;

        nk_font_atlas_init_default(&g_nk_sdl.atlas);
        nk_font_atlas_begin(&g_nk_sdl.atlas);
        image = nk_font_atlas_bake(&g_nk_sdl.atlas, &w, &h, NK_FONT_ATLAS_RGBA32);
        nk_sdl3_device_upload_atlas(image, w, h);
        nk_font_atlas_end(&g_nk_sdl.atlas, nk_handle_id((int)g_nk_sdl.ogl.font_tex), &g_nk_sdl.ogl.tex_null);

        if (g_nk_sdl.atlas.default_font) {
            nk_style_set_font(&g_nk_sdl.ctx, &g_nk_sdl.atlas.default_font->handle);
        }
    }

    g_nk_sdl.time_of_last_frame_ns = SDL_GetTicksNS();
    g_nk_sdl.initialized = true;
    return &g_nk_sdl.ctx;
}

void nk_sdl3_input_begin(void)
{
    if (!g_nk_sdl.initialized) {
        return;
    }
    nk_input_begin(&g_nk_sdl.ctx);
}

void nk_sdl3_input_end(void)
{
    if (!g_nk_sdl.initialized) {
        return;
    }
    nk_input_end(&g_nk_sdl.ctx);
}

bool nk_sdl3_handle_event(const SDL_Event *evt)
{
    struct nk_context *ctx = &g_nk_sdl.ctx;
    if (!g_nk_sdl.initialized || !evt) {
        return false;
    }

    switch (evt->type) {
        case SDL_EVENT_KEY_UP:
        case SDL_EVENT_KEY_DOWN: {
            int down = evt->key.down ? 1 : 0;
            bool ctrl = (evt->key.mod & SDL_KMOD_CTRL) != 0;
            SDL_Keycode sym = evt->key.key;

            if (sym == SDLK_RSHIFT || sym == SDLK_LSHIFT) {
                nk_input_key(ctx, NK_KEY_SHIFT, down);
            } else if (sym == SDLK_DELETE) {
                nk_input_key(ctx, NK_KEY_DEL, down);
            } else if (sym == SDLK_RETURN || sym == SDLK_KP_ENTER) {
                nk_input_key(ctx, NK_KEY_ENTER, down);
            } else if (sym == SDLK_TAB) {
                nk_input_key(ctx, NK_KEY_TAB, down);
            } else if (sym == SDLK_BACKSPACE) {
                nk_input_key(ctx, NK_KEY_BACKSPACE, down);
            } else if (sym == SDLK_HOME) {
                nk_input_key(ctx, NK_KEY_TEXT_START, down);
                nk_input_key(ctx, NK_KEY_SCROLL_START, down);
            } else if (sym == SDLK_END) {
                nk_input_key(ctx, NK_KEY_TEXT_END, down);
                nk_input_key(ctx, NK_KEY_SCROLL_END, down);
            } else if (sym == SDLK_PAGEDOWN) {
                nk_input_key(ctx, NK_KEY_SCROLL_DOWN, down);
            } else if (sym == SDLK_PAGEUP) {
                nk_input_key(ctx, NK_KEY_SCROLL_UP, down);
            } else if (sym == SDLK_Z && ctrl) {
                nk_input_key(ctx, NK_KEY_TEXT_UNDO, down);
            } else if (sym == SDLK_R && ctrl) {
                nk_input_key(ctx, NK_KEY_TEXT_REDO, down);
            } else if (sym == SDLK_C && ctrl) {
                nk_input_key(ctx, NK_KEY_COPY, down);
            } else if (sym == SDLK_V && ctrl) {
                nk_input_key(ctx, NK_KEY_PASTE, down);
            } else if (sym == SDLK_X && ctrl) {
                nk_input_key(ctx, NK_KEY_CUT, down);
            } else if (sym == SDLK_B && ctrl) {
                nk_input_key(ctx, NK_KEY_TEXT_LINE_START, down);
            } else if (sym == SDLK_E && ctrl) {
                nk_input_key(ctx, NK_KEY_TEXT_LINE_END, down);
            } else if (sym == SDLK_UP) {
                nk_input_key(ctx, NK_KEY_UP, down);
            } else if (sym == SDLK_DOWN) {
                nk_input_key(ctx, NK_KEY_DOWN, down);
            } else if (sym == SDLK_LEFT) {
                if (ctrl) {
                    nk_input_key(ctx, NK_KEY_TEXT_WORD_LEFT, down);
                } else {
                    nk_input_key(ctx, NK_KEY_LEFT, down);
                }
            } else if (sym == SDLK_RIGHT) {
                if (ctrl) {
                    nk_input_key(ctx, NK_KEY_TEXT_WORD_RIGHT, down);
                } else {
                    nk_input_key(ctx, NK_KEY_RIGHT, down);
                }
            } else {
                return false;
            }
            return true;
        }

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            int down = evt->button.down ? 1 : 0;
            int x = (int)evt->button.x;
            int y = (int)evt->button.y;

            if (evt->button.button == SDL_BUTTON_LEFT) {
                if (evt->button.clicks > 1) {
                    nk_input_button(ctx, NK_BUTTON_DOUBLE, x, y, down);
                }
                nk_input_button(ctx, NK_BUTTON_LEFT, x, y, down);
            } else if (evt->button.button == SDL_BUTTON_MIDDLE) {
                nk_input_button(ctx, NK_BUTTON_MIDDLE, x, y, down);
            } else if (evt->button.button == SDL_BUTTON_RIGHT) {
                nk_input_button(ctx, NK_BUTTON_RIGHT, x, y, down);
            } else {
                return false;
            }
            return true;
        }

        case SDL_EVENT_MOUSE_MOTION: {
            nk_input_motion(ctx, (int)evt->motion.x, (int)evt->motion.y);
            return true;
        }

        case SDL_EVENT_TEXT_INPUT: {
            if (evt->text.text) {
                const char *s = evt->text.text;
                int total_len = (int)strlen(s);
                int offset = 0;
                while (offset < total_len) {
                    nk_rune unicode = 0;
                    int glyph_len = nk_utf_decode(s + offset, &unicode, total_len - offset);
                    if (glyph_len <= 0) {
                        break;
                    }
                    nk_input_unicode(ctx, unicode);
                    offset += glyph_len;
                }
            }
            return true;
        }

        case SDL_EVENT_MOUSE_WHEEL: {
            nk_input_scroll(ctx, nk_vec2(evt->wheel.x, evt->wheel.y));
            return true;
        }

        default:
            break;
    }

    return false;
}

void nk_sdl3_render(enum nk_anti_aliasing AA, int max_vertex_buffer, int max_element_buffer)
{
    NkSdlDevice *dev = &g_nk_sdl.ogl;
    int width = 0;
    int height = 0;
    int display_width = 0;
    int display_height = 0;
    struct nk_vec2 scale;
    GLfloat ortho[4][4] = {
        { 2.0f,  0.0f,  0.0f, 0.0f },
        { 0.0f, -2.0f,  0.0f, 0.0f },
        { 0.0f,  0.0f, -1.0f, 0.0f },
        {-1.0f,  1.0f,  0.0f, 1.0f },
    };

    if (!g_nk_sdl.initialized) {
        return;
    }

    uint64_t now_ns = SDL_GetTicksNS();
    g_nk_sdl.ctx.delta_time_seconds = (float)(now_ns - g_nk_sdl.time_of_last_frame_ns) / 1000000000.0f;
    g_nk_sdl.time_of_last_frame_ns = now_ns;

    SDL_GetWindowSize(g_nk_sdl.win, &width, &height);
    SDL_GetWindowSizeInPixels(g_nk_sdl.win, &display_width, &display_height);
    if (width <= 0 || height <= 0 || display_width <= 0 || display_height <= 0) {
        nk_clear(&g_nk_sdl.ctx);
        return;
    }

    ortho[0][0] /= (GLfloat)width;
    ortho[1][1] /= (GLfloat)height;

    scale.x = (float)display_width / (float)width;
    scale.y = (float)display_height / (float)height;

    /* Backup dello stato OpenGL corrente per non alterare il renderer del motore */
    GLint last_prog = 0;
    GLint last_tex = 0;
    GLint last_active_tex = 0;
    GLint last_array_buf = 0;
    GLint last_vao = 0;
    GLint last_viewport[4] = {0};
    GLint last_scissor[4] = {0};
    GLint last_blend_src_rgb = 0;
    GLint last_blend_dst_rgb = 0;
    GLint last_blend_src_alpha = 0;
    GLint last_blend_dst_alpha = 0;
    GLint last_blend_eq_rgb = 0;
    GLint last_blend_eq_alpha = 0;

    glGetIntegerv(GL_CURRENT_PROGRAM, &last_prog);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &last_active_tex);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &last_tex);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &last_array_buf);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &last_vao);
    glGetIntegerv(GL_VIEWPORT, last_viewport);
    glGetIntegerv(GL_SCISSOR_BOX, last_scissor);
    glGetIntegerv(GL_BLEND_SRC_RGB, &last_blend_src_rgb);
    glGetIntegerv(GL_BLEND_DST_RGB, &last_blend_dst_rgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &last_blend_src_alpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &last_blend_dst_alpha);
    glGetIntegerv(GL_BLEND_EQUATION_RGB, &last_blend_eq_rgb);
    glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &last_blend_eq_alpha);

    GLboolean last_enable_blend = glIsEnabled(GL_BLEND);
    GLboolean last_enable_cull  = glIsEnabled(GL_CULL_FACE);
    GLboolean last_enable_depth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean last_enable_scissor = glIsEnabled(GL_SCISSOR_TEST);

    /* Stato OpenGL richiesto dalla pipeline UI 2D di Nuklear */
    glViewport(0, 0, (GLsizei)display_width, (GLsizei)display_height);
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_SCISSOR_TEST);

    glUseProgram(dev->prog);
    glUniform1i(dev->uniform_tex, 0);
    glUniformMatrix4fv(dev->uniform_proj, 1, GL_FALSE, &ortho[0][0]);

    {
        const struct nk_draw_command *cmd = NULL;
        void *vertices = malloc((size_t)max_vertex_buffer);
        void *elements = malloc((size_t)max_element_buffer);

        if (vertices && elements) {
            static const struct nk_draw_vertex_layout_element vertex_layout[] = {
                {NK_VERTEX_POSITION, NK_FORMAT_FLOAT,    offsetof(NkSdlVertex, position)},
                {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT,    offsetof(NkSdlVertex, uv)},
                {NK_VERTEX_COLOR,    NK_FORMAT_R8G8B8A8, offsetof(NkSdlVertex, col)},
                {NK_VERTEX_LAYOUT_END}
            };

            struct nk_convert_config config;
            struct nk_buffer vbuf;
            struct nk_buffer ebuf;

            memset(&config, 0, sizeof(config));
            config.vertex_layout        = vertex_layout;
            config.vertex_size          = sizeof(NkSdlVertex);
            config.vertex_alignment     = NK_ALIGNOF(NkSdlVertex);
            config.tex_null             = dev->tex_null;
            config.circle_segment_count = 22;
            config.curve_segment_count  = 22;
            config.arc_segment_count    = 22;
            config.global_alpha         = 1.0f;
            config.shape_AA             = AA;
            config.line_AA              = AA;

            nk_buffer_init_fixed(&vbuf, vertices, (nk_size)max_vertex_buffer);
            nk_buffer_init_fixed(&ebuf, elements, (nk_size)max_element_buffer);
            nk_convert(&g_nk_sdl.ctx, &dev->cmds, &vbuf, &ebuf, &config);

            glBindVertexArray(dev->vao);
            glBindBuffer(GL_ARRAY_BUFFER, dev->vbo);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, dev->ebo);

            glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)max_vertex_buffer, vertices, GL_STREAM_DRAW);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)max_element_buffer, elements, GL_STREAM_DRAW);

            const nk_draw_index *offset = NULL;
            nk_draw_foreach(cmd, &g_nk_sdl.ctx, &dev->cmds)
            {
                if (!cmd->elem_count) {
                    continue;
                }
                glBindTexture(GL_TEXTURE_2D, (GLuint)cmd->texture.id);
                glScissor(
                    (GLint)(cmd->clip_rect.x * scale.x),
                    (GLint)((float)(height - (int)(cmd->clip_rect.y + cmd->clip_rect.h)) * scale.y),
                    (GLsizei)(cmd->clip_rect.w * scale.x),
                    (GLsizei)(cmd->clip_rect.h * scale.y));
                glDrawElements(GL_TRIANGLES, (GLsizei)cmd->elem_count, GL_UNSIGNED_SHORT, (const void *)offset);
                offset += cmd->elem_count;
            }
        }

        free(vertices);
        free(elements);
    }

    nk_clear(&g_nk_sdl.ctx);
    nk_buffer_clear(&dev->cmds);

    /* Ripristino dello stato OpenGL precedente */
    glUseProgram((GLuint)last_prog);
    glBindTexture(GL_TEXTURE_2D, (GLuint)last_tex);
    glActiveTexture((GLenum)last_active_tex);
    glBindVertexArray((GLuint)last_vao);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)last_array_buf);
    glBlendEquationSeparate((GLenum)last_blend_eq_rgb, (GLenum)last_blend_eq_alpha);
    glBlendFuncSeparate((GLenum)last_blend_src_rgb, (GLenum)last_blend_dst_rgb,
                        (GLenum)last_blend_src_alpha, (GLenum)last_blend_dst_alpha);
    if (last_enable_blend)   glEnable(GL_BLEND);        else glDisable(GL_BLEND);
    if (last_enable_cull)    glEnable(GL_CULL_FACE);    else glDisable(GL_CULL_FACE);
    if (last_enable_depth)   glEnable(GL_DEPTH_TEST);   else glDisable(GL_DEPTH_TEST);
    if (last_enable_scissor) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    glViewport(last_viewport[0], last_viewport[1], (GLsizei)last_viewport[2], (GLsizei)last_viewport[3]);
    glScissor(last_scissor[0], last_scissor[1], (GLsizei)last_scissor[2], (GLsizei)last_scissor[3]);
}

void nk_sdl3_shutdown(void)
{
    if (!g_nk_sdl.initialized) {
        return;
    }
    nk_font_atlas_clear(&g_nk_sdl.atlas);
    nk_free(&g_nk_sdl.ctx);
    nk_sdl3_device_destroy();
    memset(&g_nk_sdl, 0, sizeof(g_nk_sdl));
}
