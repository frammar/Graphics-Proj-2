#version 430 core
layout (location = 0) in vec4 vertex;   // xy = corner, zw = texture coords

out vec2 TexCoords;

uniform vec2 offset;
uniform vec2 size;

void main()
{
    TexCoords = vertex.zw;
    gl_Position = vec4(offset + vertex.xy * size, 0.0, 1.0);
}
