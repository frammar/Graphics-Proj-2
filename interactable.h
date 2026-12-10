#pragma once

#include <glm/glm.hpp>
#include "config.h"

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

    float range = INTERACT_DEFAULT_RANGE;      // max distance from the player to trigger
    float viewAngle = INTERACT_DEFAULT_ANGLE;  // max angle (degrees) between where the player looks and the object

    glm::vec3 cameraPosition = glm::vec3(0.0f);  // where the camera moves to during the interaction
    glm::vec3 cameraTarget = glm::vec3(0.0f);    // what the camera looks at (the object)

    AnimationType animation = ANIM_ROTATE;
    float duration = INTERACT_DEFAULT_DURATION;   // seconds the interaction lasts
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
    const char* flashSound = nullptr;  // played each time the flash object appears

    // order: this only reacts to E after another interactable (its index in Scene::interactables) has been
    // used once, so the player follows the story's steps
    int needs = -1;               // -1 = always available
    bool used = false;            // set the first time this interaction finishes

    // story step: E always works (the object moves and resets), but what it does for the story (dropping
    // its item, glowing to call the player, counting as done) waits until interactable storyNeeds is done
    int storyNeeds = -1;          // -1 = no story step to wait for
    bool storyDone = false;       // used once with its story step ready; `needs` and `storyNeeds` wait for this
    const char* endSound = nullptr;   // an automatic move: played when it stops (e.g. the tray hitting the door)
    int yieldsTo = -1;            // another interaction on the same object that goes first while it is waiting
                                  // (its `needs` done, not used yet): e.g. pushing the rolled-out wheelchair back

    // attract: once `needs` is done and until it has been used, it flickers by itself every attractPeriod
    // seconds (two quick blinks of attractObject and a glow of attractColor, with attractSound),
    // to draw the player to it (e.g. the TV at the start of the game, the heartbeat on the monitor)
    bool attract = false;
    float attractTimer = 0.0f;
    float attractPeriod = INTERACT_DEFAULT_ATTRACT;
    int attractObject = -1;       // object shown during the blinks (-1 = only the glow)
    glm::vec3 attractColor = glm::vec3(1.0f);
    const char* attractSound = nullptr;
    bool attractPulse = false;    // true: a slow, smooth glow that swells and fades, instead of two quick blinks
    float attractStrength = EVENT_LIGHT_STRENGTH;
    glm::vec3 attractLight = glm::vec3(0.0f);   // where the glow sits (0 = just in front of cameraTarget)
    // drop: the first time, revealObject falls from revealDropFrom to its place in the middle of the
    // animation (instead of just appearing at the end), and the camera turns down to revealLook to watch it
    glm::vec3 revealDropFrom = glm::vec3(0.0f);   // 0 = no drop
    const char* revealSound = nullptr;            // played when it hits the floor
    bool scaleOnFloor = false;    // ANIM_SCALE: rises as it grows, so its bottom stays on the floor (y = 0)
    glm::vec3 revealLook = glm::vec3(0.0f);
    glm::vec3 revealRest = glm::vec3(0.0f);       // (set by the code) where the revealed object lands
    bool attractSpot = false;     // the scene's spotlight is this object's light: dead until `needs` is done,
                                  // flickers with the blinks while it calls the player, steady once used
    bool blackout = false;        // once `needs` is done the room's power dies (blackout.h); using this brings it back

    // stays: ANIM_TRANSLATE moves once by `amount` and keeps the new position, instead of going out and
    // back; it can only be used once (e.g. pushing the wheelchair back where it belongs)
    bool stays = false;

    // automatic: never reacts to E. It plays by itself once `needs` is done and the player is within
    // autoRange of the object: moves by autoMove and turns by autoTurn over autoTime seconds, plays `sound`,
    // and stays there (e.g. the wheelchair rolling out on its own, the jar falling off the cabinet)
    bool automatic = false;
    float autoRange = 0.0f;       // 0 = starts as soon as `needs` is done
    glm::vec3 autoMove = glm::vec3(0.0f);
    glm::vec3 autoTurn = glm::vec3(0.0f);
    float autoTime = 1.0f;
    bool autoFall = false;        // speeds up like something falling, instead of a smooth start and stop
    bool autoHide = false;        // disappears at the end (e.g. the jar shatters)
    int carries = -1;             // another object at the same spot and size that moves along with it

    // swing: ANIM_ROTATE turns out, holds a moment and turns back (a door opening and closing),
    // instead of turning once. partner: a second object that turns along with it by partnerAmount
    // (e.g. the other door of a double cabinet, which opens the other way)
    bool swing = false;
    int partner = -1;
    glm::vec3 partnerAmount = glm::vec3(0.0f);
    glm::vec3 partnerStart = glm::vec3(0.0f);   // (set by the code) the partner's rotation before
    bool moveOnE = false;         // play this move as an E interaction instead (camera on it); `used` is set the
                                  // moment the move ends, so steps that need it start while the camera is still there
    float autoTimer = -1.0f;      // -1 = not started
    float autoSeeAngle = 0.0f;    // > 0: only starts while the player looks within this many degrees of it
    glm::vec4 autoNotIn = glm::vec4(0.0f);   // minX, maxX, minZ, maxZ: doesn't start while the player is inside

    // game over: after its animation the object leaps at the camera, the screen goes black, and the
    // player is shown from behind as revealObject (the zombie) with GAME OVER. Control never comes back.
    bool gameOver = false;

    // reveal: an object (index in Scene::objects, normally hidden) that appears when this finishes, once
    // (e.g. the key that drops out of the vending machine)
    int revealObject = -1;

    // knocked over: the object falls over on its own when the player walks within knockRange (no E needed),
    // away from the player. E only works while it is down: it stands back up and stays up, and it can
    // fall again once the player has walked away.
    float knockRange = 0.0f;      // 0 = never falls
    float knockLift = INTERACT_DEFAULT_KNOCK_LIFT;   // half the object's thickness, so it lies on the floor instead of in it
    bool knockedDown = false;
    bool knockArmed = true;       // false right after it was stood up, until the player walks away
    float knockTimer = 0.0f;      // seconds since it started falling
    glm::vec3 uprightPosition = glm::vec3(0.0f);
    glm::vec3 uprightRotation = glm::vec3(0.0f);
    glm::vec3 knockRotation = glm::vec3(0.0f);   // the rotation it falls to

    // door settings (only used when isDoor is true). The door model's origin must be on its hinge,
    // so turning it around y swings it like a real door.
    bool isDoor = false;
    float openAngle = INTERACT_DEFAULT_OPEN_ANGLE;   // swing in degrees when the player is on the camera's side; flipped from the other side
    bool locked = false;          // a locked door only rattles
    int keyNeeded = -1;           // key number that unlocks it (-1 = no key opens it)
    int targetScene = -1;         // scene to go to after walking through (-1 = stay in this scene)

    // starting values, so the object can be reset afterwards
    glm::vec3 startPosition = glm::vec3(0.0f);
    glm::vec3 startRotation = glm::vec3(0.0f);
    glm::vec3 startScale = glm::vec3(1.0f);
    glm::vec3 startColor = glm::vec3(1.0f);
};
