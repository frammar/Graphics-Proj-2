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
glm::vec3 pointColor = glm::vec3(1.0f, 0.85f, 0.6f);       // warm, dirty bulbs
glm::vec3 spotColor = glm::vec3(1.0f, 1.0f, 0.95f);        // surgical lamp: almost white
glm::vec3 spotDirOffset = glm::vec3(0.0f);                 // added to the spot direction (horror makes it sway)

void setLights(Shader& s, const Scene& sc, glm::vec3 viewPos)
{
    s.setVec3("viewPos", viewPos);
    s.setFloat("shininess", 32.0f);
    s.setFloat("specularStrength", 0.3f);

    // directional: weak, cold moonlight from windows, so the room is never fully black
    s.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
    s.setVec3("dirLight.ambient", 0.04f, 0.04f, 0.06f);
    s.setVec3("dirLight.diffuse", 0.15f, 0.15f, 0.25f);
    s.setVec3("dirLight.specular", 0.1f, 0.1f, 0.15f);

    // point lights: the room's lamps, at the positions the scene file gives
    int count = (int)sc.pointLightPositions.size();
    if (count > MAX_POINT_LIGHTS)
        count = MAX_POINT_LIGHTS;
    for (int i = 0; i < count; i++)
    {
        std::string name = "pointLights[" + std::to_string(i) + "]";
        s.setVec3(name + ".position", sc.pointLightPositions[i]);
        s.setVec3(name + ".ambient", pointColor * 0.03f * lightLevel);
        s.setVec3(name + ".diffuse", pointColor * 0.8f * lightLevel);
        s.setVec3(name + ".specular", pointColor * 0.5f * lightLevel);
        // how fast the light fades with distance (LearnOpenGL table, about 32 units of reach)
        s.setFloat(name + ".constant", 1.0f);
        s.setFloat(name + ".linear", 0.14f);
        s.setFloat(name + ".quadratic", 0.07f);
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
