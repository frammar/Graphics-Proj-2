#pragma once

#include <glm/glm.hpp>
#include "config.h"

enum AnimationType
{
    ANIM_ROTATE,
    ANIM_TRANSLATE,
    ANIM_SCALE,
    ANIM_COLOR
};

struct Interactable
{
    int objectIndex = -1;

    float range = INTERACT_DEFAULT_RANGE;
    float viewAngle = INTERACT_DEFAULT_ANGLE;   // degrees

    glm::vec3 cameraPosition = glm::vec3(0.0f);
    glm::vec3 cameraTarget = glm::vec3(0.0f);

    AnimationType animation = ANIM_ROTATE;
    float duration = INTERACT_DEFAULT_DURATION;
    // degrees, distance, size or color, depends on the animation
    glm::vec3 amount = glm::vec3(0.0f);
    int repeats = 1;
    const char* sound = nullptr;
    float timer = 0.0f;
    bool active = false;

    bool stays = false;
    bool scaleOnFloor = false;
    bool swing = false;
    int partner = -1;   // turns together with this one
    glm::vec3 partnerAmount = glm::vec3(0.0f);
    glm::vec3 partnerStart = glm::vec3(0.0f);

    int needs = -1;   // E does nothing until that one is done
    int storyNeeds = -1;   // E works, but the story part waits for that one
    bool used = false;
    bool storyDone = false;
    int yieldsTo = -1;   // that one goes first while it's waiting

    bool attract = false;
    float attractPeriod = INTERACT_DEFAULT_ATTRACT;
    float attractTimer = 0.0f;
    int attractObject = -1;
    glm::vec3 attractColor = glm::vec3(1.0f);
    float attractStrength = EVENT_LIGHT_STRENGTH;
    glm::vec3 attractLight = glm::vec3(0.0f);
    const char* attractSound = nullptr;
    bool attractPulse = false;
    int attractNeeds = -1;
    int attractUntil = -1;
    bool attractSpot = false;
    bool blackout = false;

    int flashObject = -1;
    glm::vec3 flashColor = glm::vec3(1.0f, 0.1f, 0.1f);
    const char* flashSound = nullptr;

    int revealObject = -1;
    glm::vec3 revealDropFrom = glm::vec3(0.0f);
    glm::vec3 revealLook = glm::vec3(0.0f);
    const char* revealSound = nullptr;
    glm::vec3 revealRest = glm::vec3(0.0f);

    bool isPickup = false;
    int givesKey = -1;

    bool automatic = false;
    bool moveOnE = false;
    glm::vec3 autoMove = glm::vec3(0.0f);
    glm::vec3 autoTurn = glm::vec3(0.0f);
    float autoTime = 1.0f;
    float autoTimer = -1.0f;   // -1 = not started
    float autoRange = 0.0f;
    float autoSeeAngle = 0.0f;
    glm::vec4 autoNotIn = glm::vec4(0.0f);   // minX, maxX, minZ, maxZ
    bool autoFall = false;
    bool autoHide = false;
    int carries = -1;
    const char* endSound = nullptr;

    bool gameOver = false;

    float knockRange = 0.0f;
    float knockLift = INTERACT_DEFAULT_KNOCK_LIFT;   // half its thickness, so it lies on the floor
    bool knockedDown = false;
    bool knockArmed = true;
    float knockTimer = 0.0f;
    glm::vec3 uprightPosition = glm::vec3(0.0f);
    glm::vec3 uprightRotation = glm::vec3(0.0f);
    glm::vec3 knockRotation = glm::vec3(0.0f);

    // door models need their origin on the hinge
    bool isDoor = false;
    float openAngle = INTERACT_DEFAULT_OPEN_ANGLE;
    bool locked = false;
    int keyNeeded = -1;
    int targetScene = -1;

    glm::vec3 startPosition = glm::vec3(0.0f);
    glm::vec3 startRotation = glm::vec3(0.0f);
    glm::vec3 startScale = glm::vec3(1.0f);
    glm::vec3 startColor = glm::vec3(1.0f);
};
