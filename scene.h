#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "model.h"
#include "interactable.h"

// One placed model in a scene, with its own transform (its model matrix is
// built from these: translate, then rotate, then scale).
struct SceneObject
{
    Model* model = nullptr;
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 rotation = glm::vec3(0.0f);   // degrees around x, y, z
    glm::vec3 scale = glm::vec3(1.0f);
    glm::vec3 color = glm::vec3(1.0f);      // tint, used by color-change animations
    bool visible = true;                    // false = not drawn (e.g. a key after it is picked up)
    bool ownPower = false;                  // its glow ignores a blackout (the surgical lamp)
    float glow = 1.0f;                      // how bright its glow (emissive texture) is, 0..1
    bool flickerSign = false;               // a lit sign: always on, now and then it sputters (updateSigns)
    int signLight = -1;                     // the point light in front of that sign, which sputters with it
};

// One room (venue). The game holds two of these and switches between them.
struct Scene
{
    std::vector<SceneObject> objects;
    std::vector<Interactable> interactables;

    // boundaries the player cannot walk past
    float minX = -10.0f, maxX = 10.0f;
    float minZ = -10.0f, maxZ = 10.0f;

    // light positions for this room
    std::vector<glm::vec3> pointLightPositions;
    std::vector<float> pointLightLevels;      // brightness of each one, 0..1 (missing = 1)
    glm::vec3 spotLightPosition = glm::vec3(0.0f);
    glm::vec3 spotLightDirection = glm::vec3(0.0f, -1.0f, 0.0f);

    glm::vec3 playerStart = glm::vec3(0.0f);  // where the player appears when switching to this scene
    float playerStartYaw = -90.0f;            // which way they face there (degrees, like Player::yaw)
    glm::vec3 gameStart = glm::vec3(0.0f);    // where the game begins, if it starts in this scene
    float gameStartYaw = -90.0f;
};
