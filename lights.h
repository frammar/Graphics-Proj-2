#pragma once

#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "scene.h"

// The three light types (directional, point, spot), sent to shaders/lighting.frag every frame.
// Positions come from the current Scene; colors and brightness live here so the
// light keys and the horror effect can change them.

const int MAX_POINT_LIGHTS = 6;   // must match MAX_POINT_LIGHTS in lighting.frag

// ---- set by the light keys (main.cpp key_callback) ----
bool lampsOn = true;                                       // L: wall lamps on/off
float lightLevel = 1.0f;                                   // [ and ]: wall lamp brightness, 0 to 1.5
int spotColorIndex = 0;                                    // K: which spotlight color
bool flashlightOn = true;                                  // F: the player's flashlight on/off

// the point lights of each scene: color, strength and how far they reach
glm::vec3 sceneLampColors[2] = {
    glm::vec3(0.35f, 0.55f, 1.0f),  // 0 lobby: the blue glow of the crashed TV and monitor screens
    glm::vec3(0.9f, 1.0f, 1.2f)     // 1 surgery: cold blue-grey wall lamps
};
float sceneLampStrength[2] = { 1.2f, 0.5f };
// fall-off with distance (LearnOpenGL table): the screens only light what is in front of them
// (7 units row), the surgery wall lamps reach further (13 units row)
float sceneLampLinear[2]    = { 0.7f, 0.35f };
float sceneLampQuadratic[2] = { 1.8f, 0.44f };

// spotlight colors the K key cycles through
const int NUM_SPOT_COLORS = 4;
glm::vec3 spotColors[NUM_SPOT_COLORS] = {
    glm::vec3(1.0f, 0.97f, 0.9f),   // harsh cool white (surgical lamp)
    glm::vec3(1.0f, 0.15f, 0.1f),   // red
    glm::vec3(0.4f, 1.0f, 0.4f),    // sickly green
    glm::vec3(0.4f, 0.6f, 1.0f)     // cold blue
};

// ---- set by the horror effect (horror.h); these neutral values mean "no effect" ----
float flicker = 1.0f;                                      // multiplies every lamp and glow (flickering)
glm::vec3 colorShift = glm::vec3(1.0f);                    // multiplies every lamp's color (turns red)
float extraFog = 0.0f;                                     // added to fogDensity (darkness closes in)
glm::vec3 spotDirOffset = glm::vec3(0.0f);                 // added to the spot direction (the lamp sways)
float lampFlicker[MAX_POINT_LIGHTS] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };  // each lamp flickers on its own
float lightning = 0.0f;                                    // 0..1, a flash of the moonlight
float flashFlicker = 1.0f;                                 // multiplies the flashlight (horror: flickers, dies)

// screen effects (setScreenEffects); horror.h makes them stronger
const float BASE_VIGNETTE = 0.3f;                          // the screen edges are always a bit darker
const float BASE_GRAIN = 0.015f;                           // always a little film grain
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
float fogDensity = 0.10f;
glm::vec3 fogColor = glm::vec3(0.005f, 0.005f, 0.008f);   // almost black; also the background color
bool overviewView = false;   // true in the Top/Front/Side views (main.cpp): no darkness, the whole room shows

void setLights(Shader& s, const Scene& sc, int sceneIndex, glm::vec3 viewPos, glm::vec3 playerPos)
{
    s.setVec3("viewPos", viewPos);
    s.setFloat("shininess", 32.0f);
    s.setFloat("specularStrength", 0.3f);

    s.setVec3("playerPos", playerPos);
    if (overviewView)
        s.setFloat("fogDensity", 0.0f);
    else
        s.setFloat("fogDensity", fogDensity + extraFog);
    s.setVec3("fogColor", fogColor);
    s.setFloat("emissiveLevel", flicker);   // glowing lamp rings and screens flicker with the lights

    // directional: faint, cold moonlight coming in through the window on the +X wall.
    // A lightning flash adds a bright blue-white light on top for a moment.
    glm::vec3 flash = glm::vec3(0.9f, 0.95f, 1.2f) * lightning;
    s.setVec3("dirLight.direction", -1.0f, -0.6f, -0.2f);
    s.setVec3("dirLight.ambient", glm::vec3(0.01f, 0.01f, 0.015f) + flash * 0.15f);
    s.setVec3("dirLight.diffuse", glm::vec3(0.10f, 0.12f, 0.18f) + flash);
    s.setVec3("dirLight.specular", glm::vec3(0.05f, 0.05f, 0.07f) + flash * 0.5f);

    // point lights: the room's lamps, at the positions the scene file gives
    // the lamps' color: base color, horror color shift, key brightness, on/off
    // (each lamp's own flicker is multiplied in the loop below)
    glm::vec3 base = sceneLampColors[sceneIndex] * colorShift * lightLevel;
    if (!lampsOn)
        base = glm::vec3(0.0f);

    int count = (int)sc.pointLightPositions.size();
    if (count > MAX_POINT_LIGHTS)
        count = MAX_POINT_LIGHTS;
    for (int i = 0; i < count; i++)
    {
        std::string name = "pointLights[" + std::to_string(i) + "]";
        glm::vec3 lamp = base * lampFlicker[i];
        s.setVec3(name + ".position", sc.pointLightPositions[i]);
        float strength = sceneLampStrength[sceneIndex];
        s.setVec3(name + ".ambient", lamp * 0.01f);
        s.setVec3(name + ".diffuse", lamp * strength);
        s.setVec3(name + ".specular", lamp * strength * 0.4f);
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
    s.setFloat("spotLight.cutOff", glm::cos(glm::radians(18.0f)));       // full brightness inside 18 degrees
    s.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(25.0f)));  // fades out by 25 degrees
    glm::vec3 spot = spotColors[spotColorIndex] * colorShift * flicker;
    s.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("spotLight.diffuse", spot);
    s.setVec3("spotLight.specular", spot);
    // about 70% strength at the table, 1.8 units below the lamp (LearnOpenGL table, 32 units row)
    s.setFloat("spotLight.constant", 1.0f);
    s.setFloat("spotLight.linear", 0.14f);
    s.setFloat("spotLight.quadratic", 0.07f);

    // event light: a small point light with a short reach (LearnOpenGL table, 7 units row)
    s.setVec3("eventLight.position", eventLightPos);
    s.setVec3("eventLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("eventLight.diffuse", eventLightColor * eventLightStrength);
    s.setVec3("eventLight.specular", eventLightColor * eventLightStrength * 0.3f);
    s.setFloat("eventLight.constant", 1.0f);
    s.setFloat("eventLight.linear", 0.7f);
    s.setFloat("eventLight.quadratic", 1.8f);
}

// The player's flashlight: a second spotlight that starts at the camera and points where it looks.
// Call after setLights, with the camera's position and forward direction.
void setFlashlight(Shader& s, glm::vec3 camPos, glm::vec3 camFront)
{
    // a warm white torch beam; off when switched off with F, and in the overview views
    // (there the camera is outside the room, so a beam from it would look wrong)
    glm::vec3 beam = glm::vec3(1.0f, 0.95f, 0.8f) * 1.2f * flashFlicker;
    if (!flashlightOn || overviewView)
        beam = glm::vec3(0.0f);

    // start a little below the eyes, like a torch held at the chest
    s.setVec3("flashLight.position", camPos - glm::vec3(0.0f, 0.1f, 0.0f));
    s.setVec3("flashLight.direction", camFront);
    s.setFloat("flashLight.cutOff", glm::cos(glm::radians(12.0f)));      // bright center
    s.setFloat("flashLight.outerCutOff", glm::cos(glm::radians(20.0f))); // soft edge of the beam
    s.setVec3("flashLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("flashLight.diffuse", beam);
    s.setVec3("flashLight.specular", beam * 0.5f);
    // reaches across a room (LearnOpenGL table, 50 units row); the darkness still swallows far things
    s.setFloat("flashLight.constant", 1.0f);
    s.setFloat("flashLight.linear", 0.09f);
    s.setFloat("flashLight.quadratic", 0.032f);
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
}
