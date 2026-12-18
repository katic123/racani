#version 460 core
in vec2 uv;
uniform sampler2D tex;
out vec4 color;

void main()
{
    color = texture(tex, uv);
    if (color.a < 0.1) discard;
    if (color.r + color.g + color.b < 0.05) discard;
}