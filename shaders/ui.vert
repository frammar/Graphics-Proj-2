#version 430 core
// On-screen view button: a textured square placed in pixels on the window.
layout (location = 0) in vec4 vertex;   // xy = corner of a 1 x 1 square, zw = texture coordinates

out vec2 TexCoords;

uniform mat4 projection;   // glm::ortho(0, width, 0, height): turns pixels into screen coordinates
uniform vec2 offset;       // bottom-left corner of the button, in pixels
uniform vec2 size;         // width and height of the button, in pixels

void main()
{
    TexCoords = vertex.zw;
    gl_Position = projection * vec4(offset + vertex.xy * size, 0.0, 1.0);
}
