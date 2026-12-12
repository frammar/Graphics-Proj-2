#version 430 core
in vec2 TexCoords;

struct Material {
    sampler2D texture_diffuse1;
};
uniform Material material;

void main()
{
    // so blood decals don't cast square shadows
    if (texture(material.texture_diffuse1, TexCoords).a < 0.1)
        discard;
}
