#version 430 core
// Shadow pass: writes no color, OpenGL stores the depth by itself.
// We only skip see-through pixels, so e.g. the blood decals don't cast square shadows.
in vec2 TexCoords;

struct Material {
    sampler2D texture_diffuse1;   // same name mesh.h sets
};
uniform Material material;

void main()
{
    if (texture(material.texture_diffuse1, TexCoords).a < 0.1)
        discard;
}
