#version 330 core

in vec2 v_uv;
in vec4 v_color;

uniform sampler2D u_texture;

out vec4 frag_color;

void main(void)
{
    vec4 tex_color = texture(u_texture, v_uv);
    vec4 out_color = tex_color * v_color;

    /* Alpha cutout per billboard pixel-art nitidi con GL_DEPTH_TEST attivo */
    if (out_color.a < 0.1) {
        discard;
    }

    frag_color = out_color;
}
