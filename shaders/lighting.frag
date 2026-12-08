#version 430 core
// Lighting from LearnOpenGL "Multiple lights" (reference/lab5/6_multiple_lights.cpp):
// one directional light, up to 4 point lights and one spotlight, Phong shading.

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

out vec4 FragColor;

// Texture names match what mesh.h sets: "material.texture_diffuse1", etc.
struct Material {
    sampler2D texture_diffuse1;   // the model's color image
    sampler2D texture_emissive1;  // glow image (e.g. lamp rings), only some models have one
};

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;        // cos of the inner cone angle (full brightness inside)
    float outerCutOff;   // cos of the outer cone angle (fades to 0 between inner and outer)
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

#define MAX_POINT_LIGHTS 4

uniform Material material;
uniform int hasEmissive;          // 1 if this mesh has a glow image, set in mesh.h
uniform vec3 tint;                // per-object color from main.cpp (interaction color change, fades, highlight)

uniform vec3 viewPos;             // camera position, for specular highlights
uniform float shininess;          // how small and sharp the specular highlight is
uniform float specularStrength;   // our models have no specular maps, so one number for all of them

uniform DirLight dirLight;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;       // how many of the 4 the current scene really uses
uniform SpotLight spotLight;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 color);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 color);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 color);

void main()
{
    vec4 texColor = texture(material.texture_diffuse1, TexCoords);
    // skip see-through pixels (e.g. around the bloody handprint) so only the print is drawn
    if (texColor.a < 0.1)
        discard;
    vec3 color = texColor.rgb;

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // add up the light from every source
    vec3 result = CalcDirLight(dirLight, norm, viewDir, color);
    for (int i = 0; i < numPointLights; i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir, color);
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir, color);

    // glowing parts are added after the lighting, so they still glow in the dark
    if (hasEmissive == 1)
        result += texture(material.texture_emissive1, TexCoords).rgb;

    FragColor = vec4(result * tint, 1.0);
}

// light that comes from far away in one direction (moonlight)
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 color)
{
    vec3 lightDir = normalize(-light.direction);
    // diffuse: brighter when the surface faces the light
    float diff = max(dot(normal, lightDir), 0.0);
    // specular: bright spot when the light reflects toward the camera
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);

    vec3 ambient  = light.ambient * color;
    vec3 diffuse  = light.diffuse * diff * color;
    vec3 specular = light.specular * spec * specularStrength;
    return ambient + diffuse + specular;
}

// light bulb: shines in all directions and gets weaker with distance
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 color)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient  = light.ambient * color;
    vec3 diffuse  = light.diffuse * diff * color;
    vec3 specular = light.specular * spec * specularStrength;
    return (ambient + diffuse + specular) * attenuation;
}

// spotlight: like a point light, but only inside a cone, with a soft edge
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 color)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    // theta = cos of the angle between the cone's direction and this point
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    vec3 ambient  = light.ambient * color;
    vec3 diffuse  = light.diffuse * diff * color;
    vec3 specular = light.specular * spec * specularStrength;
    return (ambient + (diffuse + specular) * intensity) * attenuation;
}
