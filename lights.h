#pragma once

#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "scene.h"
#include "config.h"

// The three light types (directional, point, spot), sent to shaders/lighting.frag every frame.
// Positions come from the current Scene; colors and brightness live here so the
// light keys and the horror effect can change them.

// colors, strengths, angles and fall-offs of every light: config.h, section 8

// ---- set by the light keys (main.cpp key_callback) ----
bool lampsOn = START_LAMPS_ON;                             // L: wall lamps on/off
float lightLevel = START_LIGHT_LEVEL;                      // [ and ]: wall lamp brightness
int spotColorIndex = START_SPOT_COLOR;                     // K: which spotlight color
bool flashlightOn = START_FLASHLIGHT_ON;                   // F: the player's flashlight on/off

// ---- set by the horror effect (horror.h); these neutral values mean "no effect" ----
float flicker = 1.0f;                                      // multiplies every lamp and glow (flickering)
glm::vec3 colorShift = glm::vec3(1.0f);                    // multiplies every lamp's color (turns red) 
float extraFog = 0.0f;                                     // added to fogDensity (darkness closes in)
float spotLevel = 1.0f;                                    // 0..1: the surgical lamp is dead / flickering / on (interaction.h)
glm::vec3 spotDirOffset = glm::vec3(0.0f);                 // added to the spot direction (the lamp sways)
float lampFlicker[MAX_POINT_LIGHTS];                       // each lamp flickers on its own (1 = steady, set in initHorror)
float lightning = 0.0f;                                    // 0..1, a flash of the moonlight
float flashFlicker = 1.0f;                                 // multiplies the flashlight (horror: flickers, dies)
float roomPower = 1.0f;                                    // 0..1: the room's lamps and glows (0 = blackout, blackout.h)
float flashPower = 1.0f;                                   // 0..1: the flashlight's battery in the blackout
bool flashDead = false;                                    // true: F does nothing (the flashlight died in the blackout)

// screen effects (setScreenEffects); horror.h makes them stronger. Base values: config.h, section 10
float vignetteStrength = BASE_VIGNETTE;                    // 0 = none, 1 = edges fully dark
glm::vec3 vignetteColor = glm::vec3(0.0f);                 // what the edges darken toward (horror: dark red)
float desaturate = 0.0f;                                   // 0 = normal colors, 1 = grey (except red)
float grainAmount = BASE_GRAIN;                            // how strong the noise is

// event light: one extra point light the game turns on for effects
// (M4: specimen jar glow, heart monitor flash). Set these from main.cpp each frame.
glm::vec3 eventLightPos = glm::vec3(0.0f);
glm::vec3 eventLightColor = glm::vec3(1.0f);
float eventLightStrength = 0.0f;                           // 0 = off

// darkness around the player: things fade into black the farther they are.
// 0 = no darkness; bigger = it closes in more.
float fogDensity = FOG_DENSITY;
glm::vec3 fogColor = FOG_COLOR;                            // almost black; also the background color
bool overviewView = false;   // true in the Top/Front/Side views (main.cpp): no darkness, the whole room shows

void setLights(Shader& s, const Scene& sc, int sceneIndex, glm::vec3 viewPos, glm::vec3 playerPos)
{
    s.setVec3("viewPos", viewPos);
    s.setFloat("shininess", SHININESS);
    s.setFloat("specularStrength", SPECULAR_STRENGTH);

    s.setVec3("playerPos", playerPos);
    if (overviewView)
        s.setFloat("fogDensity", 0.0f);
    else
        s.setFloat("fogDensity", fogDensity + extraFog);
    s.setVec3("fogColor", fogColor);
    s.setFloat("emissiveLevel", flicker);   // glowing lamp rings and screens flicker with the lights

    // directional: faint, cold moonlight coming in through the window on the +X wall.
    // A lightning flash adds a bright blue-white light on top for a moment.
    glm::vec3 flash = LIGHTNING_COLOR * lightning;
    s.setVec3("dirLight.direction", MOON_DIRECTION);
    s.setVec3("dirLight.ambient", MOON_AMBIENT + flash * LIGHTNING_AMBIENT);
    s.setVec3("dirLight.diffuse", MOON_DIFFUSE + flash);
    s.setVec3("dirLight.specular", MOON_SPECULAR + flash * LIGHTNING_SPECULAR);

    // point lights: the room's lamps, at the positions the scene file gives
    // the lamps' color: base color, horror color shift, key brightness, on/off
    // (each lamp's own flicker is multiplied in the loop below)
    glm::vec3 base = sceneLampColors[sceneIndex] * colorShift * lightLevel * roomPower;
    if (!lampsOn)
        base = glm::vec3(0.0f);

    int count = (int)sc.pointLightPositions.size();
    if (count > MAX_POINT_LIGHTS)
        count = MAX_POINT_LIGHTS;
    for (int i = 0; i < count; i++)
    {
        std::string name = "pointLights[" + std::to_string(i) + "]";
        float level = i < (int)sc.pointLightLevels.size() ? sc.pointLightLevels[i] : 1.0f;
        glm::vec3 lamp = base * lampFlicker[i] * level;
        s.setVec3(name + ".position", sc.pointLightPositions[i]);
        float strength = sceneLampStrength[sceneIndex];
        s.setVec3(name + ".ambient", lamp * LAMP_AMBIENT);
        s.setVec3(name + ".diffuse", lamp * strength);
        s.setVec3(name + ".specular", lamp * strength * LAMP_SPECULAR);
        // how fast the light fades with distance: each light only lights a small pool
        // around itself, the rest of the room stays dark
        s.setFloat(name + ".constant", 1.0f);
        s.setFloat(name + ".linear", sceneLampLinear[sceneIndex]);
        s.setFloat(name + ".quadratic", sceneLampQuadratic[sceneIndex]);
    }
    s.setInt("numPointLights", count);

    // spotlight: a cone of light, e.g. the surgical lamp shining down on the table
    s.setVec3("spotLight.position", sc.spotLightPosition);
    s.setVec3("spotLight.direction", sc.spotLightDirection + spotDirOffset);
    s.setFloat("spotLight.cutOff", glm::cos(glm::radians(sceneSpotInner[sceneIndex])));       // full brightness inside
    s.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(sceneSpotOuter[sceneIndex])));  // fades out by here
    glm::vec3 spot = spotColors[spotColorIndex] * colorShift * flicker * spotLevel * sceneSpotStrength[sceneIndex];
    s.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("spotLight.diffuse", spot);
    s.setVec3("spotLight.specular", spot);
    s.setFloat("spotLight.constant", 1.0f);
    s.setFloat("spotLight.linear", SPOT_LINEAR);
    s.setFloat("spotLight.quadratic", SPOT_QUADRATIC);

    // event light: a small point light with a short reach
    s.setVec3("eventLight.position", eventLightPos);
    s.setVec3("eventLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("eventLight.diffuse", eventLightColor * eventLightStrength);
    s.setVec3("eventLight.specular", eventLightColor * eventLightStrength * EVENT_SPECULAR);
    s.setFloat("eventLight.constant", 1.0f);
    s.setFloat("eventLight.linear", EVENT_LINEAR);
    s.setFloat("eventLight.quadratic", EVENT_QUADRATIC);
}

// The player's flashlight: a second spotlight that starts at the camera and points where it looks.
// Call after setLights, with the camera's position and forward direction.
void setFlashlight(Shader& s, glm::vec3 camPos, glm::vec3 camFront)
{
    // a warm white torch beam; off when switched off with F, and in the overview views
    // (there the camera is outside the room, so a beam from it would look wrong)
    glm::vec3 beam = FLASH_COLOR * FLASH_STRENGTH * flashFlicker * flashPower;
    if (!flashlightOn || overviewView)
        beam = glm::vec3(0.0f);

    // start a little below the eyes, like a torch held at the chest
    s.setVec3("flashLight.position", camPos - glm::vec3(0.0f, FLASH_DROP, 0.0f));
    s.setVec3("flashLight.direction", camFront);
    s.setFloat("flashLight.cutOff", glm::cos(glm::radians(FLASH_INNER_DEG)));      // bright center
    s.setFloat("flashLight.outerCutOff", glm::cos(glm::radians(FLASH_OUTER_DEG))); // soft edge of the beam
    s.setVec3("flashLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("flashLight.diffuse", beam);
    s.setVec3("flashLight.specular", beam * FLASH_SPECULAR);
    s.setFloat("flashLight.constant", 1.0f);
    s.setFloat("flashLight.linear", FLASH_LINEAR);
    s.setFloat("flashLight.quadratic", FLASH_QUADRATIC);
    s.setFloat("flashlightOnThis", 1.0f);   // lights everything; main.cpp sets 0 while drawing the player
}

// Screen effects done in lighting.frag: darker edges (vignette), grey colors except red, film grain.
// Call after setLights, with the window size and the time in seconds.
void setScreenEffects(Shader& s, int width, int height, float time)
{
    s.setVec2("screenSize", glm::vec2((float)width, (float)height));
    s.setFloat("time", time);
    // the overview views (Top/Front/Side) must show the whole room, so no dark edges there
    if (overviewView)
        s.setFloat("vignetteStrength", 0.0f);
    else
        s.setFloat("vignetteStrength", vignetteStrength);
    s.setVec3("vignetteColor", vignetteColor);
    s.setFloat("desaturate", desaturate);
    s.setFloat("grainAmount", grainAmount);
    s.setFloat("vignetteStart", VIGNETTE_START);
    s.setFloat("grainFps", GRAIN_FPS);
    s.setFloat("redKeep", RED_KEEP);
    s.setVec3("highlightColor", HIGHLIGHT_COLOR);
    s.setFloat("highlightBase", HIGHLIGHT_BASE);
    s.setFloat("highlightRim", HIGHLIGHT_RIM);
}
