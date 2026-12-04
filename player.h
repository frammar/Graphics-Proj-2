#pragma once

#include <glm/glm.hpp>
#include "model.h"

// The character the user walks around with. The camera follows it in
// first-person (camera at the eyes) or third-person (behind the shoulder).
struct Player
{
    glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f);
    float yaw = -90.0f;           // facing direction in degrees (same convention as camera.h)
    float pitch = 0.0f;           // looking up / down
    float speed = 2.5f;           // units per second, multiplied by deltaTime

    Model* model = nullptr;       // the player's 3D model (set once it is loaded)
    bool thirdPerson = false;     // false = first-person, true = third-person
};
