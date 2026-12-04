#pragma once

#include <glm/glm.hpp>

// The kinds of animation an interactable object can play.
enum AnimationType
{
    ANIM_ROTATE,
    ANIM_TRANSLATE,
    ANIM_SCALE,
    ANIM_COLOR
};

// An object in a scene that the player can interact with by pressing E
// when close enough and looking at it.
struct Interactable
{
    int objectIndex = -1;         // which object in Scene::objects this refers to

    float range = 2.0f;           // max distance from the player to trigger
    float viewAngle = 30.0f;      // max angle (degrees) between where the player looks and the object

    glm::vec3 cameraPosition = glm::vec3(0.0f);  // where the camera moves to during the interaction
    glm::vec3 cameraTarget = glm::vec3(0.0f);    // what the camera looks at (the object)

    AnimationType animation = ANIM_ROTATE;
    float duration = 3.0f;        // seconds the interaction lasts
    float timer = 0.0f;           // time since the interaction started
    bool active = false;          // true while the interaction is playing

    // starting values, so the object can be reset afterwards
    glm::vec3 startPosition = glm::vec3(0.0f);
    glm::vec3 startRotation = glm::vec3(0.0f);
    glm::vec3 startScale = glm::vec3(1.0f);
    glm::vec3 startColor = glm::vec3(1.0f);
};
