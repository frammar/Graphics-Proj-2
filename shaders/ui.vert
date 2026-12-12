#version 430 core
layout (location = 0) in vec4 vertex;

out vec2 TexCoords;


uniform mat4 projection;
uniform vec2 offset;
uniform vec2 size;

void main()
{
    TexCoords = vertex.zw;


    gl_Position = projection * vec4(offset + vertex.xy * size, 0.0, 1.0);
}
