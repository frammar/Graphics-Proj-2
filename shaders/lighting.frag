#version 430 core
in vec2 TexCoords;
out vec4 FragColor;

// Texture names match what mesh.h sets: "material.texture_diffuse1", etc.
struct Material {
    sampler2D texture_diffuse1;   // the model's color image
    sampler2D texture_emissive1;  // glow image (e.g. lamp rings), only some models have one
};
uniform Material material;
uniform int hasEmissive;
uniform vec3 tint;                // per-object color from main.cpp (interaction color change, fades, highlight)          // 1 if this mesh has a glow image, set in mesh.h

void main()
{
    vec4 texColor = texture(material.texture_diffuse1, TexCoords);
    // skip see-through pixels (e.g. around the bloody handprint) so only the print is drawn
    if (texColor.a < 0.1)
        discard;
    vec3 color = texColor.rgb;
    if (hasEmissive == 1)
        color += texture(material.texture_emissive1, TexCoords).rgb;
    FragColor = vec4(color * tint, 1.0);
}
