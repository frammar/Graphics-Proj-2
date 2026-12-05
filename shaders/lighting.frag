#version 430 core
in vec2 TexCoords;
out vec4 FragColor;

// Texture names match what mesh.h sets: "material.texture_diffuse1", etc.
struct Material {
    sampler2D texture_diffuse1;   // the model's color image
    sampler2D texture_emissive1;  // glow image (e.g. lamp rings), only some models have one
};
uniform Material material;
uniform int hasEmissive;          // 1 if this mesh has a glow image, set in mesh.h

void main()
{
    vec3 color = texture(material.texture_diffuse1, TexCoords).rgb;
    if (hasEmissive == 1)
        color += texture(material.texture_emissive1, TexCoords).rgb;
    FragColor = vec4(color, 1.0);
}
