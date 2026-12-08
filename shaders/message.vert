#version 430 core
// On-screen message: a textured square placed straight in screen coordinates (-1..1).
layout (location = 0) in vec4 vertex;   // xy = corner of a 1 x 1 square, zw = texture coordinates

out vec2 TexCoords;

uniform vec2 offset;   // bottom-left corner on the screen
uniform vec2 size;     // width and height on the screen

void main()
{
    TexCoords = vertex.zw;
    gl_Position = vec4(offset + vertex.xy * size, 0.0, 1.0);
}
