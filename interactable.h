#pragma once

#include <glm/glm.hpp>
#include "config.h"

// the animations an object can play when you press E on it
enum AnimationType
{
    ANIM_ROTATE,
    ANIM_TRANSLATE,
    ANIM_SCALE,
    ANIM_COLOR
};

// Something in the scene you can press E on (when you're close and looking at it).
// Most of these are off by default, each scene file only sets the ones it needs.
// The numbers in needs / storyNeeds / partner etc. are indexes into the scene's
// objects or interactables lists.
struct Interactable
{
    int objectIndex = -1;         // which object in Scene::objects this is

    // how close you have to be and how straight you have to look at it
    float range = INTERACT_DEFAULT_RANGE;
    float viewAngle = INTERACT_DEFAULT_ANGLE;   // degrees

    // the camera flies to cameraPosition and looks at cameraTarget while it plays
    glm::vec3 cameraPosition = glm::vec3(0.0f);
    glm::vec3 cameraTarget = glm::vec3(0.0f);

    // --- the animation ---
    AnimationType animation = ANIM_ROTATE;
    float duration = INTERACT_DEFAULT_DURATION;   // seconds
    // what amount means for each animation:
    //   ANIM_ROTATE    degrees on each axis (use full turns like 720 so it ends where it started)
    //   ANIM_TRANSLATE how far it moves out (then it comes back)
    //   ANIM_SCALE     how big it gets (then it shrinks back)
    //   ANIM_COLOR     the color it fades to (then back)
    glm::vec3 amount = glm::vec3(0.0f);
    int repeats = 1;              // how many times it goes out and back (not for ANIM_ROTATE)
    const char* sound = nullptr;  // played when the animation starts
    float timer = 0.0f;           // seconds since it started
    bool active = false;          // true while it's playing

    bool stays = false;           // ANIM_TRANSLATE only moves once and stays there (pushing the wheelchair back)
    bool scaleOnFloor = false;    // ANIM_SCALE: move it up while it grows so it doesn't sink into the floor
    bool swing = false;           // ANIM_ROTATE: turn, wait a bit, turn back (like opening and closing a door)
    int partner = -1;             // another object that turns with it (the second glass cabinet door)
    glm::vec3 partnerAmount = glm::vec3(0.0f);   // how far the partner turns (it can go the other way)
    glm::vec3 partnerStart = glm::vec3(0.0f);    // filled in by the code

    // --- story order ---
    // needs: E does nothing until that interactable is done
    // storyNeeds: E always works, but its story part (dropping its item, glowing, counting as done)
    //             waits for that interactable
    int needs = -1;
    int storyNeeds = -1;
    bool used = false;            // set when it finishes the first time
    bool storyDone = false;       // set when it finishes with its story part ready
    int yieldsTo = -1;            // while that other interaction on the same object is waiting, use that one instead

    // --- calling the player over (blinking / glowing by itself) ---
    // after `needs` is done and until it's used, it blinks every attractPeriod seconds
    bool attract = false;
    float attractPeriod = INTERACT_DEFAULT_ATTRACT;
    float attractTimer = 0.0f;
    int attractObject = -1;       // an object shown during the blinks (-1 = just the light)
    glm::vec3 attractColor = glm::vec3(1.0f);
    float attractStrength = EVENT_LIGHT_STRENGTH;
    glm::vec3 attractLight = glm::vec3(0.0f);   // where the glow light goes (0 = in front of cameraTarget)
    const char* attractSound = nullptr;
    bool attractPulse = false;    // a slow glow that fades in and out instead of two quick blinks
    int attractNeeds = -1;        // (lobby) the glow waits for this one too, E doesn't
    int attractUntil = -1;        // (lobby) the glow stops for good once this one is used
    bool attractSpot = false;     // the scene's spotlight belongs to this object (the surgical lamp)
    bool blackout = false;        // the electrical panel: the blackout starts after storyNeeds, this ends it

    // --- an extra object that flashes on each peak (the red flatline on the monitor) ---
    int flashObject = -1;
    glm::vec3 flashColor = glm::vec3(1.0f, 0.1f, 0.1f);
    const char* flashSound = nullptr;

    // --- an object that shows up after this one (hidden until then) ---
    int revealObject = -1;
    glm::vec3 revealDropFrom = glm::vec3(0.0f);   // if set, it falls from here to its place
    glm::vec3 revealLook = glm::vec3(0.0f);       // the camera looks down here to watch it
    const char* revealSound = nullptr;            // played when it lands
    glm::vec3 revealRest = glm::vec3(0.0f);       // filled in by the code (where it lands)

    // --- pickups ---
    bool isPickup = false;        // it disappears at the end instead of going back
    int givesKey = -1;            // key number you get (-1 = none)

    // --- moves that only happen once (the wheelchair rolling, the jar falling) ---
    // automatic: plays by itself when `needs` is done (and you're close enough / looking)
    // moveOnE: the same move but you press E for it and the camera watches
    bool automatic = false;
    bool moveOnE = false;
    glm::vec3 autoMove = glm::vec3(0.0f);   // how far it moves
    glm::vec3 autoTurn = glm::vec3(0.0f);   // how far it turns (degrees)
    float autoTime = 1.0f;                  // seconds
    float autoTimer = -1.0f;                // -1 = hasn't started
    float autoRange = 0.0f;                 // 0 = you don't have to be close
    float autoSeeAngle = 0.0f;              // > 0: waits until you look at it, so you see it move
    glm::vec4 autoNotIn = glm::vec4(0.0f);  // minX, maxX, minZ, maxZ: waits while you're inside this box
    bool autoFall = false;                  // speeds up like it's falling
    bool autoHide = false;                  // disappears at the end (the jar breaks)
    int carries = -1;                       // an object inside it that moves with it (the specimen in the jar)
    const char* endSound = nullptr;         // played when the move ends (the tray hitting the door)

    // --- the ending ---
    // after the animation it jumps at the camera, the screen goes black, and you see yourself
    // as revealObject (the zombie) with GAME OVER
    bool gameOver = false;

    // --- (lobby) things that fall over when you walk past, like the wet floor sign ---
    float knockRange = 0.0f;      // 0 = never falls
    float knockLift = INTERACT_DEFAULT_KNOCK_LIFT;   // half its thickness, so it lies on the floor
    bool knockedDown = false;
    bool knockArmed = true;
    float knockTimer = 0.0f;
    glm::vec3 uprightPosition = glm::vec3(0.0f);
    glm::vec3 uprightRotation = glm::vec3(0.0f);
    glm::vec3 knockRotation = glm::vec3(0.0f);

    // --- doors (the model's origin has to be on the hinge) ---
    bool isDoor = false;
    float openAngle = INTERACT_DEFAULT_OPEN_ANGLE;
    bool locked = false;
    int keyNeeded = -1;
    int targetScene = -1;         // the scene you go to after walking through (-1 = stay here)

    // saved when it starts so we can put it back after
    glm::vec3 startPosition = glm::vec3(0.0f);
    glm::vec3 startRotation = glm::vec3(0.0f);
    glm::vec3 startScale = glm::vec3(1.0f);
    glm::vec3 startColor = glm::vec3(1.0f);
};
