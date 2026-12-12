#version 430 core
// Lighting from LearnOpenGL "Multiple lights" (reference/lab5/6_multiple_lights.cpp):
// one directional light, up to 4 point lights and one spotlight, Phong shading.

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec4 FragPosLightSpace;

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

#define MAX_POINT_LIGHTS 16

uniform Material material;
uniform int seeThrough;           // 1 for glass (map_d): keep the image's alpha and blend, set in mesh.h
uniform int hasEmissive;          // 1 if this mesh has a glow image, set in mesh.h
uniform float highlight;          // 0 = normal; above 0 = the object the player can press E on glows at its edges
uniform vec3 tint;                // per-object color from main.cpp (interaction color change, fades, highlight)

uniform vec3 viewPos;             // camera position, for specular highlights
uniform float shininess;          // how small and sharp the specular highlight is
uniform float specularStrength;   // our models have no specular maps, so one number for all of them

uniform DirLight dirLight;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;       // how many of the 4 the current scene really uses
uniform SpotLight spotLight;
uniform SpotLight flashLight;     // the player's flashlight: a second spotlight that follows the camera
uniform float flashlightOnThis;   // 1 = the flashlight lights this object, 0 = not (the player's own model)
uniform PointLight eventLight;    // extra point light for game events (strength 0 = black = off)

uniform sampler2D shadowMap;      // depth seen from the spotlight (shadows.h)
uniform int shadowsOn;            // 1 = shadows, 0 = off (O key)

uniform vec3 playerPos;           // darkness is measured from the player (lights.h)
uniform float fogDensity;         // how fast things fade to black with distance
uniform vec3 fogColor;
uniform float emissiveLevel;      // 1 = full glow; the horror flicker lowers it

// screen effects (setScreenEffects in lights.h)
uniform vec2 screenSize;          // window size in pixels
uniform float time;               // seconds, makes the grain change every frame
uniform float vignetteStrength;   // how dark the screen edges get
uniform vec3 vignetteColor;       // what the edges darken toward (black, or dark red in horror)
uniform float desaturate;         // 0 = normal colors, 1 = grey except red things (blood)
uniform float grainAmount;        // film grain strength
uniform float vignetteStart;      // how far from the center the edges start to darken
uniform float grainFps;           // how many times a second the grain changes
uniform float redKeep;            // how strongly red things keep their color when colors drain
uniform vec3 highlightColor;      // the E glow: color, faint glow all over, strong glow at the outline
uniform float highlightBase;
uniform float highlightRim;
uniform float shadowBias;         // shadow acne offset (shadows.h)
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
    // skip see-through pixels (e.g. around the bloody handprint) so only the print is drawn
    if (texColor.a < (seeThrough == 1 ? 0.01 : 0.1))
        discard;
    vec3 color = texColor.rgb;

    // drained colors: fade toward grey, but keep strongly red things (blood) in color.
    // gray = brightness of the color; redness = how much more red it has than green/blue
    float gray = dot(color, vec3(0.299, 0.587, 0.114));
    float redness = clamp((color.r - max(color.g, color.b)) * redKeep, 0.0, 1.0);
    color = mix(color, vec3(gray), desaturate * (1.0 - redness));

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    // two-sided lighting: thin flat objects (curtains, blood splats, the door) are seen from
    // both sides. If we're looking at the back, flip the normal so the back isn't black.
    if (dot(norm, viewDir) < 0.0)
        norm = -norm;

    // add up the light from every source
    vec3 result = CalcDirLight(dirLight, norm, viewDir, color);
    for (int i = 0; i < numPointLights; i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir, color);
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir, color, true);
    // the shadow map is only for the room's spotlight, so the flashlight has none
    result += CalcSpotLight(flashLight, norm, FragPos, viewDir, color, false) * flashlightOnThis;
    result += CalcPointLight(eventLight, norm, FragPos, viewDir, color);

    // glowing parts are added after the lighting, so they still glow in the dark
    if (hasEmissive == 1)
        result += texture(material.texture_emissive1, TexCoords).rgb * emissiveLevel;

    // darkness: the farther from the player, the more this point fades into black.
    // fog = 1 right next to the player and drops toward 0 with distance (fogDensity in lights.h)
    float dist = length(FragPos - playerPos);
    float fog = exp(-(dist * fogDensity) * (dist * fogDensity));
    result = mix(fogColor, result, fog);

    // interactable glow (added after the darkness, so it shows even far away): strongest at the
    // object's outline, where the surface turns away from the camera, plus a faint glow all over
    float rim = pow(1.0 - max(dot(norm, viewDir), 0.0), 2.0);
    result += highlightColor * (highlightBase + highlightRim * rim) * highlight;

    // vignette: pixels far from the center of the screen get darker.
    // uv = 0..1 across the screen; edge = 0 in the center, about 1 in the corners
    vec2 uv = gl_FragCoord.xy / screenSize;
    float edge = length(uv - vec2(0.5)) * 1.414;
    float v = smoothstep(vignetteStart, 1.0, edge) * vignetteStrength;
    result = mix(result, vignetteColor, v);

    // film grain: a random number per pixel that changes grainFps times a second, like old CCTV footage
    vec2 seed = gl_FragCoord.xy + vec2(floor(time * grainFps) * 13.7);
    float noise = fract(sin(dot(seed, vec2(12.9898, 78.233))) * 43758.5453);
    result += (noise - 0.5) * grainAmount;

    FragColor = vec4(result * tint, seeThrough == 1 ? texColor.a : 1.0);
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
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 color, bool withShadow)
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

    // 0 = fully lit, 1 = fully in shadow; only the spotlight's direct light is blocked
    float shadow = 0.0;
    if (withShadow)
        shadow = CalcShadow(normal, lightDir);

    vec3 ambient  = light.ambient * color;
    vec3 diffuse  = light.diffuse * diff * color;
    vec3 specular = light.specular * spec * specularStrength;
    return (ambient + (1.0 - shadow) * (diffuse + specular) * intensity) * attenuation;
}

// Is something between the spotlight and this point? Returns 0 (lit) to 1 (in shadow).
float CalcShadow(vec3 normal, vec3 lightDir)
{
    if (shadowsOn == 0)
        return 0.0;

    // perspective divide, then -1..1 -> 0..1, so xy is a position in the shadow map
    // and z is this point's depth as seen from the lamp
    vec3 proj = FragPosLightSpace.xyz / FragPosLightSpace.w;
    proj = proj * 0.5 + 0.5;

    // behind the lamp or farther than its far plane: not in shadow
    if (FragPosLightSpace.w <= 0.0 || proj.z > 1.0)
        return 0.0;

    // bias: a small offset so a surface doesn't shadow itself (stripy "shadow acne").
    // Surfaces at a steep angle to the light need a bigger one.
    float bias = max(shadowBias * (1.0 - dot(normal, lightDir)), shadowMinBias);

    // PCF: test the 3x3 neighboring shadow map pixels and average them, for soft edges
    float shadow = 0.0;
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
