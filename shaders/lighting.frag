#version 430 core

// based on LearnOpenGL's multiple lights
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec4 FragPosLightSpace;

out vec4 FragColor;

// names have to match mesh.h
struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_emissive1;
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
    float cutOff;   // cos of the angle, not degrees
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

#define MAX_POINT_LIGHTS 16   // same as in config.h

uniform Material material;
uniform int seeThrough;   // 1 for glass, set in mesh.h
uniform int hasEmissive;
uniform float highlight;   // > 0 when you can press E on it
uniform vec3 tint;

uniform vec3 viewPos;
uniform float shininess;
uniform float specularStrength;   // our models have no specular maps

uniform DirLight dirLight;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;
uniform SpotLight spotLight;
uniform SpotLight flashLight;
uniform float flashlightOnThis;   // 0 for the player's own model
uniform PointLight eventLight;

uniform sampler2D shadowMap;
uniform int shadowsOn;

uniform vec3 playerPos;
uniform float fogDensity;
uniform vec3 fogColor;
uniform float emissiveLevel;

uniform vec2 screenSize;
uniform float time;
uniform float vignetteStrength;
uniform vec3 vignetteColor;
uniform float desaturate;
uniform float grainAmount;
uniform float vignetteStart;
uniform float grainFps;
uniform float redKeep;
uniform vec3 highlightColor;
uniform float highlightBase;
uniform float highlightRim;
uniform float shadowBias;
uniform float shadowMinBias;
uniform vec3 cutPoint;
uniform float lowWall;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 color);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 color);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 color, bool withShadow);
float CalcShadow(vec3 normal, vec3 lightDir);

void main()
{
    if (FragPos.y > cutPoint.y)
        discard;
    vec3 wall = cutPoint;
    if (FragPos.y > 1.2)
        wall -= vec3(0.15);
    if (FragPos.y > lowWall && (FragPos.x > wall.x || FragPos.z > wall.z))
        discard;

    vec4 texColor = texture(material.texture_diffuse1, TexCoords);
    // skip see-through pixels, like around the blood decals
    if (texColor.a < (seeThrough == 1 ? 0.01 : 0.1))
        discard;
    vec3 color = texColor.rgb;

    float gray = dot(color, vec3(0.299, 0.587, 0.114));
    // blood keeps its color
    float redness = clamp((color.r - max(color.g, color.b)) * redKeep, 0.0, 1.0);
    color = mix(color, vec3(gray), desaturate * (1.0 - redness));

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    // flat things are seen from both sides, so flip the normal
    if (dot(norm, viewDir) < 0.0)
        norm = -norm;

    vec3 result = CalcDirLight(dirLight, norm, viewDir, color);
    for (int i = 0; i < numPointLights; i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir, color);
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir, color, true);
    // no shadows here, the shadow map is only for the lamp
    result += CalcSpotLight(flashLight, norm, FragPos, viewDir, color, false) * flashlightOnThis;
    result += CalcPointLight(eventLight, norm, FragPos, viewDir, color);

    // after the lighting so it glows in the dark
    if (hasEmissive == 1)
        result += texture(material.texture_emissive1, TexCoords).rgb * emissiveLevel;

    float dist = length(FragPos - playerPos);
    float fog = exp(-(dist * fogDensity) * (dist * fogDensity));
    result = mix(fogColor, result, fog);

    // after the fog so it shows from far away, strongest at the edges
    float rim = pow(1.0 - max(dot(norm, viewDir), 0.0), 2.0);
    result += highlightColor * (highlightBase + highlightRim * rim) * highlight;

    vec2 uv = gl_FragCoord.xy / screenSize;
    float edge = length(uv - vec2(0.5)) * 1.414;   // about 1 in the corners
    float v = smoothstep(vignetteStart, 1.0, edge) * vignetteStrength;
    result = mix(result, vignetteColor, v);

    // random per pixel, changes grainFps times a second
    vec2 seed = gl_FragCoord.xy + vec2(floor(time * grainFps) * 13.7);
    float noise = fract(sin(dot(seed, vec2(12.9898, 78.233))) * 43758.5453);
    result += (noise - 0.5) * grainAmount;

    FragColor = vec4(result * tint, seeThrough == 1 ? texColor.a : 1.0);
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 color)
{
    vec3 lightDir = normalize(-light.direction);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);

    vec3 ambient  = light.ambient * color;
    vec3 diffuse  = light.diffuse * diff * color;
    vec3 specular = light.specular * spec * specularStrength;
    return ambient + diffuse + specular;
}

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

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 color, bool withShadow)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    float shadow = 0.0;
    if (withShadow)
        shadow = CalcShadow(normal, lightDir);

    vec3 ambient  = light.ambient * color;
    vec3 diffuse  = light.diffuse * diff * color;
    vec3 specular = light.specular * spec * specularStrength;
    return (ambient + (1.0 - shadow) * (diffuse + specular) * intensity) * attenuation;
}

float CalcShadow(vec3 normal, vec3 lightDir)
{
    if (shadowsOn == 0)
        return 0.0;

    vec3 proj = FragPosLightSpace.xyz / FragPosLightSpace.w;
    proj = proj * 0.5 + 0.5;   // -1..1 to 0..1

    // behind the lamp or past its far plane
    if (FragPosLightSpace.w <= 0.0 || proj.z > 1.0)
        return 0.0;

    // stops shadow acne, steeper angles need more
    float bias = max(shadowBias * (1.0 - dot(normal, lightDir)), shadowMinBias);

    float shadow = 0.0;
    // average 3x3 pixels for soft edges
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
    for (int x = -1; x <= 1; x++)
    {
        for (int y = -1; y <= 1; y++)
        {
            float closestDepth = texture(shadowMap, proj.xy + vec2(x, y) * texelSize).r;
            if (proj.z - bias > closestDepth)
                shadow += 1.0;
        }
    }
    return shadow / 9.0;
}
