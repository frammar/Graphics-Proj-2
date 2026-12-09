#pragma once

#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "scene.h"

// The three light types (directional, point, spot), sent to shaders/lighting.frag every frame.
// Positions come from the current Scene; colors and brightness live here so the
// light keys and the horror effect can change them.

const int MAX_POINT_LIGHTS = 4;   // must match MAX_POINT_LIGHTS in lighting.frag

// ---- set by the light keys (main.cpp key_callback) ----
bool lampsOn = true;                                       // L: wall lamps on/off
float lightLevel = 1.0f;                                   // [ and ]: wall lamp brightness, 0 to 1.5
int spotColorIndex = 0;                                    // K: which spotlight color

// lamp color for each scene (times 0.5 below)
glm::vec3 sceneLampColors[2] = {
    glm::vec3(0.8f, 1.0f, 0.85f),   // 0 lobby: sickly greenish fluorescent tubes
    glm::vec3(0.9f, 1.0f, 1.2f)     // 1 surgery: cold blue-grey wall lamps
};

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

    // directional: faint, cold moonlight coming in through the window on the +X wall
    s.setVec3("dirLight.direction", -1.0f, -0.6f, -0.2f);
    s.setVec3("dirLight.ambient", 0.01f, 0.01f, 0.015f);
    s.setVec3("dirLight.diffuse", 0.10f, 0.12f, 0.18f);
    s.setVec3("dirLight.specular", 0.05f, 0.05f, 0.07f);

    // point lights: the room's lamps, at the positions the scene file gives
    // the lamps' final color: base color, horror color shift, key brightness, horror flicker, on/off
    glm::vec3 lamp = sceneLampColors[sceneIndex] * colorShift * lightLevel * flicker;
    if (!lampsOn)
        lamp = glm::vec3(0.0f);

    int count = (int)sc.pointLightPositions.size();
    if (count > MAX_POINT_LIGHTS)
        count = MAX_POINT_LIGHTS;
    for (int i = 0; i < count; i++)
    {
        std::string name = "pointLights[" + std::to_string(i) + "]";
        s.setVec3(name + ".position", sc.pointLightPositions[i]);
        s.setVec3(name + ".ambient", lamp * 0.01f);
        s.setVec3(name + ".diffuse", lamp * 0.5f);
        s.setVec3(name + ".specular", lamp * 0.2f);
        // how fast the light fades with distance (LearnOpenGL table, about 13 units of reach):
        // each lamp only lights a small pool around itself, the rest of the room stays dark
        s.setFloat(name + ".constant", 1.0f);
        s.setFloat(name + ".linear", 0.35f);
        s.setFloat(name + ".quadratic", 0.44f);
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
