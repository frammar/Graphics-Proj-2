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

    // how much the object changes:
    //   ANIM_ROTATE    degrees to turn on each axis (use whole turns like 720 so it ends where it started)
    //   ANIM_TRANSLATE offset it moves out by, then back
    //   ANIM_SCALE     size multiplier it grows to, then back
    //   ANIM_COLOR     tint it fades to, then back
    glm::vec3 amount = glm::vec3(0.0f);
    int repeats = 1;              // how many times it goes out and back during `duration` (not used by ANIM_ROTATE)

    const char* sound = nullptr;  // .wav played when the animation starts (doors: the open creak)
    bool isPickup = false;        // a pickup (e.g. a key) rises and spins, then disappears for good instead of resetting
    int givesKey = -1;           // key number the player picks up when this finishes (-1 = none)

    // flash: an extra object (index in Scene::objects, normally hidden) shown on each peak of the animation,
    // with the event light glowing flashColor in front of it (e.g. the heart monitor's red flatline)
    int flashObject = -1;
    glm::vec3 flashColor = glm::vec3(1.0f, 0.1f, 0.1f);

    // order: this only reacts to E after another interactable (its index in Scene::interactables) has been
    // used once, so the player follows the story's steps
    int needs = -1;               // -1 = always available
    bool used = false;            // set the first time this interaction finishes

    // attract: until it has been used, the flash object glitches on by itself every few seconds,
    // to draw the player to it (e.g. the TV at the start of the game)
    bool attract = false;
    float attractTimer = 0.0f;

    // reveal: an object (index in Scene::objects, normally hidden) that appears when this finishes, once
    // (e.g. the key that drops out of the vending machine)
    int revealObject = -1;

    // knocked over: the object falls over on its own when the player walks within knockRange (no E needed),
    // away from the player. E only works while it is down: it stands back up and stays up, and it can
    // fall again once the player has walked away.
    float knockRange = 0.0f;      // 0 = never falls
    float knockLift = 0.25f;      // half the object's thickness, so it lies on the floor instead of in it
    bool knockedDown = false;
    bool knockArmed = true;       // false right after it was stood up, until the player walks away
    float knockTimer = 0.0f;      // seconds since it started falling
    glm::vec3 uprightPosition = glm::vec3(0.0f);
    glm::vec3 uprightRotation = glm::vec3(0.0f);
    glm::vec3 knockRotation = glm::vec3(0.0f);   // the rotation it falls to

    // door settings (only used when isDoor is true). The door model's origin must be on its hinge,
    // so turning it around y swings it like a real door.
    bool isDoor = false;
    float openAngle = -100.0f;    // swing in degrees when the player is on the camera's side; flipped from the other side
    bool locked = false;          // a locked door only rattles
    int keyNeeded = -1;           // key number that unlocks it (-1 = no key opens it)
    int targetScene = -1;         // scene to go to after walking through (-1 = stay in this scene)

    // starting values, so the object can be reset afterwards
    glm::vec3 startPosition = glm::vec3(0.0f);
    glm::vec3 startRotation = glm::vec3(0.0f);
    glm::vec3 startScale = glm::vec3(1.0f);
    glm::vec3 startColor = glm::vec3(1.0f);
};
