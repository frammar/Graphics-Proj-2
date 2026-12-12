#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "model.h"
#include "interactable.h"

struct SceneObject
{
    Model* model = nullptr;
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 rotation = glm::vec3(0.0f);   // degrees
    glm::vec3 scale = glm::vec3(1.0f);
    glm::vec3 color = glm::vec3(1.0f);
    bool visible = true;
    bool ownPower = false;   // stays lit in the blackout
    float glow = 1.0f;
    bool flickerSign = false;
    int signLight = -1;   // point light next to the sign
};

struct Scene
{
    std::vector<SceneObject> objects;
    std::vector<Interactable> interactables;

    float minX = -10.0f, maxX = 10.0f;
    float minZ = -10.0f, maxZ = 10.0f;

    std::vector<glm::vec3> pointLightPositions;
    std::vector<float> pointLightLevels;   // 0..1, missing = 1
    glm::vec3 spotLightPosition = glm::vec3(0.0f);
    glm::vec3 spotLightDirection = glm::vec3(0.0f, -1.0f, 0.0f);

    glm::vec3 playerStart = glm::vec3(0.0f);
    float playerStartYaw = -90.0f;
    glm::vec3 gameStart = glm::vec3(0.0f);
    float gameStartYaw = -90.0f;
};
