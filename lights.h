#pragma once

#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "scene.h"
#include "config.h"

bool lampsOn = START_LAMPS_ON;
float lightLevel = START_LIGHT_LEVEL;
int spotColorIndex = START_SPOT_COLOR;
bool flashlightOn = START_FLASHLIGHT_ON;

// horror.h changes these, the defaults mean no effect
float flicker = 1.0f;
glm::vec3 colorShift = glm::vec3(1.0f);
float extraFog = 0.0f;
float spotLevel = 1.0f;   // surgical lamp, 0 = dead
glm::vec3 spotDirOffset = glm::vec3(0.0f);
float lampFlicker[MAX_POINT_LIGHTS];
float lightning = 0.0f;
float flashFlicker = 1.0f;
float roomPower = 1.0f;   // 0 = blackout
float flashPower = 1.0f;
bool flashDead = false;   // F does nothing

float vignetteStrength = BASE_VIGNETTE;
glm::vec3 vignetteColor = glm::vec3(0.0f);
float desaturate = 0.0f;   // 1 = grey, except red
float grainAmount = BASE_GRAIN;

// one extra light for effects (jar glow, monitor flash)
glm::vec3 eventLightPos = glm::vec3(0.0f);
glm::vec3 eventLightColor = glm::vec3(1.0f);
float eventLightStrength = 0.0f;

float fogDensity = FOG_DENSITY;   // bigger = darkness closes in more
glm::vec3 fogColor = FOG_COLOR;
bool overviewView = false;   // Top/Front/Side views, no darkness there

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
    s.setFloat("emissiveLevel", flicker);   // lamp rings and screens flicker too

    glm::vec3 flash = LIGHTNING_COLOR * lightning;
    s.setVec3("dirLight.direction", MOON_DIRECTION);
    s.setVec3("dirLight.ambient", MOON_AMBIENT + flash * LIGHTNING_AMBIENT);
    s.setVec3("dirLight.diffuse", MOON_DIFFUSE + flash);
    s.setVec3("dirLight.specular", MOON_SPECULAR + flash * LIGHTNING_SPECULAR);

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
        // fades fast, so each lamp only lights a small pool
        s.setFloat(name + ".constant", 1.0f);
        s.setFloat(name + ".linear", sceneLampLinear[sceneIndex]);
        s.setFloat(name + ".quadratic", sceneLampQuadratic[sceneIndex]);
    }
    s.setInt("numPointLights", count);

    s.setVec3("spotLight.position", sc.spotLightPosition);
    s.setVec3("spotLight.direction", sc.spotLightDirection + spotDirOffset);
    s.setFloat("spotLight.cutOff", glm::cos(glm::radians(sceneSpotInner[sceneIndex])));
    s.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(sceneSpotOuter[sceneIndex])));
    glm::vec3 spot = spotColors[spotColorIndex] * colorShift * flicker * spotLevel * sceneSpotStrength[sceneIndex];
    s.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("spotLight.diffuse", spot);
    s.setVec3("spotLight.specular", spot);
    s.setFloat("spotLight.constant", 1.0f);
    s.setFloat("spotLight.linear", SPOT_LINEAR);
    s.setFloat("spotLight.quadratic", SPOT_QUADRATIC);

    s.setVec3("eventLight.position", eventLightPos);
    s.setVec3("eventLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("eventLight.diffuse", eventLightColor * eventLightStrength);
    s.setVec3("eventLight.specular", eventLightColor * eventLightStrength * EVENT_SPECULAR);
    s.setFloat("eventLight.constant", 1.0f);
    s.setFloat("eventLight.linear", EVENT_LINEAR);
    s.setFloat("eventLight.quadratic", EVENT_QUADRATIC);
}

void setFlashlight(Shader& s, glm::vec3 camPos, glm::vec3 camFront)
{
    glm::vec3 beam = FLASH_COLOR * FLASH_STRENGTH * flashFlicker * flashPower;
    if (overviewView)
        beam *= VIEW_FLASH_BOOST;
    if (!flashlightOn)
        beam = glm::vec3(0.0f);

    // a bit below the eyes, like a torch at the chest
    s.setVec3("flashLight.position", camPos - glm::vec3(0.0f, FLASH_DROP, 0.0f));
    s.setVec3("flashLight.direction", camFront);
    s.setFloat("flashLight.cutOff", glm::cos(glm::radians(FLASH_INNER_DEG)));
    s.setFloat("flashLight.outerCutOff", glm::cos(glm::radians(FLASH_OUTER_DEG)));
    s.setVec3("flashLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("flashLight.diffuse", beam);
    s.setVec3("flashLight.specular", beam * FLASH_SPECULAR);
    s.setFloat("flashLight.constant", 1.0f);
    s.setFloat("flashLight.linear", FLASH_LINEAR);
    s.setFloat("flashLight.quadratic", FLASH_QUADRATIC);
    s.setFloat("flashlightOnThis", 1.0f);   // main.cpp sets 0 while drawing the player
}

void setScreenEffects(Shader& s, int width, int height, float time)
{
    s.setVec2("screenSize", glm::vec2((float)width, (float)height));
    s.setFloat("time", time);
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
