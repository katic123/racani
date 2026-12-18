#version 460 core
layout (location = 0) in vec2 corner;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 center;
uniform vec2 size;
uniform vec3 eye;      
out vec2 uv;

void main()
{
    vec3 normal = normalize(eye - center);              // normala quada gleda prema kameri
    vec3 right  = normalize(cross(vec3(0.0, 1.0, 0.0), normal));
    vec3 up     = cross(normal, right);

    vec3 worldPos = center + right * corner.x * size.x + up * corner.y * size.y;
    gl_Position = projection * view * vec4(worldPos, 1.0);
    uv = corner + 0.5;
}