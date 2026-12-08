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

float lightLevel = 1.0f;                                   // room lights: 0 = off, 1 = normal
glm::vec3 pointColor = glm::vec3(0.9f, 0.75f, 0.5f);       // dim, yellowish, dying bulbs
glm::vec3 spotColor = glm::vec3(1.0f, 1.0f, 0.95f);        // surgical lamp: almost white (the one bright spot)
glm::vec3 spotDirOffset = glm::vec3(0.0f);                 // added to the spot direction (horror makes it sway)

// darkness around the player: things fade into black the farther they are.
// 0 = no darkness; bigger = it closes in more. The overview views (top/front/side)
// should set this lower so the whole scene can still be seen.
float fogDensity = 0.10f;
glm::vec3 fogColor = glm::vec3(0.005f, 0.005f, 0.008f);   // almost black; also the background color

void setLights(Shader& s, const Scene& sc, glm::vec3 viewPos, glm::vec3 playerPos)
{
    s.setVec3("viewPos", viewPos);
    s.setFloat("shininess", 32.0f);
    s.setFloat("specularStrength", 0.3f);

    s.setVec3("playerPos", playerPos);
    s.setFloat("fogDensity", fogDensity);
    s.setVec3("fogColor", fogColor);

    // directional: very faint, cold moonlight, just enough to see shapes in the dark
    s.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
    s.setVec3("dirLight.ambient", 0.01f, 0.01f, 0.015f);
    s.setVec3("dirLight.diffuse", 0.04f, 0.04f, 0.07f);
    s.setVec3("dirLight.specular", 0.02f, 0.02f, 0.03f);

    // point lights: the room's lamps, at the positions the scene file gives
    int count = (int)sc.pointLightPositions.size();
    if (count > MAX_POINT_LIGHTS)
        count = MAX_POINT_LIGHTS;
    for (int i = 0; i < count; i++)
    {
        std::string name = "pointLights[" + std::to_string(i) + "]";
        s.setVec3(name + ".position", sc.pointLightPositions[i]);
        s.setVec3(name + ".ambient", pointColor * 0.01f * lightLevel);
        s.setVec3(name + ".diffuse", pointColor * 0.5f * lightLevel);
        s.setVec3(name + ".specular", pointColor * 0.2f * lightLevel);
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
    s.setFloat("spotLight.cutOff", glm::cos(glm::radians(20.0f)));       // full brightness inside 20 degrees
    s.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(28.0f)));  // fades out by 28 degrees
    s.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("spotLight.diffuse", spotColor * 1.5f);
    s.setVec3("spotLight.specular", spotColor);
    s.setFloat("spotLight.constant", 1.0f);
    s.setFloat("spotLight.linear", 0.09f);
    s.setFloat("spotLight.quadratic", 0.032f);
}
