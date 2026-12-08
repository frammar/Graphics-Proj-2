#pragma once

// The interaction system, shared by both scenes.
// Press E close to an object while looking at it: player controls lock, the camera flies to the
// object's camera spot, the object animates, the camera flies back and the object is reset.
// Doors play a longer sequence in the style of classic survival-horror door transitions: the room fades
// to black around the door, the latch clicks, the door creaks open, the camera moves through the
// doorway into the dark, and the next scene fades in.

#include <cmath>
#include <glm/glm.hpp>
#include "scene.h"
#include "player.h"
#include "sound.h"
#include "message.h"
#include "lights.h"        // the event light, for flashes

bool keys[8] = { false };          // keys the player has picked up (see givesKey / keyNeeded)

struct InteractionState
{
    int active = -1;               // index into the scene's interactables, -1 = normal navigation
    float time = 0.0f;             // seconds since E was pressed
    bool opens = false;            // doors: true = it opens, false = it is locked and only rattles
    float swing = 0.0f;            // doors: signed angle, picked so it swings away from the player
    glm::vec3 fromEye, fromTarget; // the player's camera when E was pressed (fly from it and back to it)
    glm::vec3 camPos, camTarget;   // the object's camera (doors: mirrored when used from the other side)

    glm::vec3 eye, target;         // camera to use this frame (main.cpp reads these while active)
    float worldFade = 0.0f;        // 0..1, darkens everything except the active object
    float screenFade = 0.0f;       // 0..1, darkens everything
    int switchTo = -1;             // scene main.cpp must switch to this frame (-1 = none)
};

InteractionState inter;

const float FLY_TIME = 0.8f;       // seconds for the camera to fly to the object, and back

// Door timeline, seconds after E. Follows the reference clip: a still door in the dark,
// the latch clicks, a slow creak while it swings away, then the camera moves through into darkness.
const float DOOR_DARK   = FLY_TIME + 0.6f;    // the room around the door has faded to black
const float DOOR_SOUND  = DOOR_DARK + 0.6f;   // short pause, then latch + creak, door starts moving
const float DOOR_OPENED = DOOR_SOUND + 2.0f;  // door fully open
const float DOOR_BLACK  = DOOR_OPENED + 1.2f; // camera is through the doorway, screen black
const float FADE_IN     = 0.5f;               // seconds for the screen to come back afterwards
// locked door: the same start, a rattle instead of opening, then back to normal
const float LOCK_RATTLE = DOOR_DARK + 1.0f;
const float LOCK_LIGHT  = LOCK_RATTLE + 0.6f;
const float LOCK_END    = LOCK_LIGHT + FLY_TIME;

// 0 before time a, 1 after time b, and a smooth curve in between (slow start, slow end)
float ease(float t, float a, float b)
{
    float k = (t - a) / (b - a);
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    return k * k * (3.0f - 2.0f * k);
}

// The closest interactable the player is near enough to AND looking at, or -1.
// Distance is measured on the floor from the player to the object's focus point (cameraTarget);
// the angle is between where the player looks and the direction from the eyes to that point.
int findInteractable(const Scene& sc, const Player& p)
{
    int best = -1;
    float bestDist = 0.0f;
    glm::vec3 eye = eye_pos(p);
    glm::vec3 look = LookDir(p);

    for (int i = 0; i < (int)sc.interactables.size(); i++)
    {
        const Interactable& it = sc.interactables[i];
        if (!sc.objects[it.objectIndex].visible)
            continue;                // e.g. a key that was already picked up

        float dist = glm::length(glm::vec2(it.cameraTarget.x - p.position.x, it.cameraTarget.z - p.position.z));
        if (dist > it.range)
            continue;

        glm::vec3 toObject = glm::normalize(it.cameraTarget - eye);
        float angle = glm::degrees(acos(glm::clamp(glm::dot(look, toObject), -1.0f, 1.0f)));
        if (angle > it.viewAngle)
            continue;

        if (best == -1 || dist < bestDist)
        {
            best = i;
            bestDist = dist;
        }
    }
    return best;
}

void resetObject(Scene& sc, Interactable& it)
{
    SceneObject& o = sc.objects[it.objectIndex];
    o.position = it.startPosition;
    o.rotation = it.startRotation;
    o.scale = it.startScale;
    o.color = it.startColor;
    if (it.flashObject >= 0)
    {
        sc.objects[it.flashObject].visible = false;
        eventLightStrength = 0.0f;
    }
}

void startInteraction(Scene& sc, int index, const Player& p)
{
    Interactable& it = sc.interactables[index];
    SceneObject& o = sc.objects[it.objectIndex];

    // remember how the object looks now, to put it back afterwards
    it.startPosition = o.position;
    it.startRotation = o.rotation;
    it.startScale = o.scale;
    it.startColor = o.color;
    it.active = true;
    it.timer = 0.0f;

    inter.active = index;
    inter.time = 0.0f;
    // fly from wherever the camera is now (the eyes, or behind the shoulder in third person)
    glm::vec3 from = eye_pos(p);
    if (p.thirdPerson)
        from = thirdPersonCam(p, sc);
    inter.fromEye = from;
    inter.fromTarget = from + LookDir(p);
    inter.camPos = it.cameraPosition;
    inter.camTarget = it.cameraTarget;
    inter.worldFade = 0.0f;
    inter.screenFade = 0.0f;

    if (it.isDoor)
    {
        // a door unlocks for good once the player has its key
        if (it.locked && it.keyNeeded >= 0 && keys[it.keyNeeded])
        {
            it.locked = false;
            showMessage(msgKeyUsed);
        }
        inter.opens = !it.locked;

        // the camera spot marks the door's front side; work out which side the player is on
        glm::vec3 front = it.cameraPosition - it.cameraTarget;
        front.y = 0.0f;
        front = glm::normalize(front);
        glm::vec3 toPlayer = p.position - it.cameraTarget;
        toPlayer.y = 0.0f;

        inter.swing = it.openAngle;
        if (glm::dot(toPlayer, front) < 0.0f)
        {
            // from the back: swing the other way (still away from the player) and mirror the camera to this side
            inter.swing = -it.openAngle;
            float d = glm::dot(it.cameraPosition - it.cameraTarget, front);
            inter.camPos = it.cameraPosition - 2.0f * d * front;
        }
    }
}

// Puts the object back, gives its key and returns control to the player.
void endInteraction(Scene& sc)
{
    if (inter.active < 0)
        return;
    Interactable& it = sc.interactables[inter.active];
    resetObject(sc, it);
    it.active = false;
    if (it.givesKey >= 0)
        keys[it.givesKey] = true;
    inter.active = -1;
    inter.worldFade = 0.0f;
}

// Stops a running interaction straight away (e.g. the player switches scene in the middle of it).
void cancelInteraction(Scene& sc)
{
    if (inter.active < 0)
        return;
    endInteraction(sc);
    inter.screenFade = 0.0f;
}

void updateInteraction(Scene& sc, float dt)
{
    inter.switchTo = -1;

    // after a door: fade the new view in (the player can already move)
    if (inter.active < 0)
    {
        if (inter.screenFade > 0.0f)
        {
            inter.screenFade -= dt / FADE_IN;
            if (inter.screenFade < 0.0f)
                inter.screenFade = 0.0f;
        }
        return;
    }

    Interactable& it = sc.interactables[inter.active];
    SceneObject& o = sc.objects[it.objectIndex];
    float before = inter.time;
    inter.time += dt;
    float t = inter.time;
    it.timer = t;

    // how long the whole interaction takes
    float total = FLY_TIME + it.duration + FLY_TIME;
    if (it.isDoor)
        total = LOCK_END;          // an opening door finishes at DOOR_BLACK instead (below)

    // camera: fly in, stay, fly back. k goes 0 -> 1 -> 0
    float k = ease(t, 0.0f, FLY_TIME) - ease(t, total - FLY_TIME, total);
    inter.eye = glm::mix(inter.fromEye, inter.camPos, k);
    inter.target = glm::mix(inter.fromTarget, inter.camTarget, k);

    if (it.isDoor && inter.opens)
    {
        inter.worldFade = ease(t, FLY_TIME, DOOR_DARK);
        if (before < DOOR_SOUND && t >= DOOR_SOUND && it.sound != nullptr)
            playSound(it.sound);

        // the door swings slowly away from the player on its hinge
        o.rotation.y = it.startRotation.y + inter.swing * ease(t, DOOR_SOUND, DOOR_OPENED);

        // the camera creeps toward the door the whole time, then moves through the doorway
        // (stays still during the fly-in, so the fly-in ends exactly on the camera spot)
        glm::vec3 forward = glm::normalize(inter.camTarget - inter.camPos);
        float throughDoor = glm::length(inter.camTarget - inter.camPos) + 1.0f;
        float push = 0.4f * ease(t, FLY_TIME, DOOR_OPENED) + (throughDoor - 0.4f) * ease(t, DOOR_OPENED, DOOR_BLACK);
        inter.eye += forward * push;
        inter.target += forward * push;

        inter.screenFade = ease(t, DOOR_OPENED + 0.4f, DOOR_BLACK);
        if (t >= DOOR_BLACK)
        {
            // fully black: close the door again, give control back, and tell main.cpp where to go.
            // screenFade stays at 1 and fades out above, once the player sees through their own eyes again.
            endInteraction(sc);
            inter.switchTo = it.targetScene;
        }
        return;
    }

    if (it.isDoor)
    {
        // locked: darken around the door, rattle it against the frame, then light the room again
        inter.worldFade = ease(t, FLY_TIME, DOOR_DARK) - ease(t, LOCK_RATTLE, LOCK_LIGHT);
        if (before < DOOR_DARK && t >= DOOR_DARK)
        {
            playSound("sounds/door_locked.wav");
            showMessage(msgLocked);
        }

        float rattle = 0.0f;
        if (t > DOOR_DARK && t < LOCK_RATTLE)
            rattle = 2.0f * fabs(sin((t - DOOR_DARK) * 30.0f));
        if (inter.swing < 0.0f)
            rattle = -rattle;
        o.rotation.y = it.startRotation.y + rattle;
    }
    else
    {
        // normal object: the animation plays while the camera is on it
        if (before < FLY_TIME && t >= FLY_TIME && it.sound != nullptr)
            playSound(it.sound);

        float a = (t - FLY_TIME) / it.duration;      // 0..1 progress of the animation
        if (a < 0.0f) a = 0.0f;
        if (a > 1.0f) a = 1.0f;
        float wave = 0.5f - 0.5f * cos(2.0f * 3.14159265f * it.repeats * a);   // 0 -> 1 -> 0, `repeats` times

        if (it.isPickup)
        {
            // rise a little while turning once, then vanish (the player has it now)
            o.position = it.startPosition + glm::vec3(0.0f, 0.25f, 0.0f) * ease(a, 0.0f, 1.0f);
            o.rotation.y = it.startRotation.y + 360.0f * ease(a, 0.0f, 1.0f);
            if (a >= 1.0f && o.visible)
            {
                o.visible = false;
                showMessage(msgKeyPicked);
            }
        }
        else if (it.animation == ANIM_ROTATE)
            o.rotation = it.startRotation + it.amount * ease(a, 0.0f, 1.0f);
        if (it.animation == ANIM_TRANSLATE)
            o.position = it.startPosition + it.amount * wave;
        if (it.animation == ANIM_SCALE)
            o.scale = it.startScale * glm::mix(glm::vec3(1.0f), it.amount, wave);
        if (it.animation == ANIM_COLOR)
            o.color = glm::mix(it.startColor, it.amount, wave);

        if (it.flashObject >= 0)
        {
            // on during the top half of each wave, off in between: `repeats` hard flashes
            bool on = a > 0.0f && a < 1.0f && wave > 0.5f;
            sc.objects[it.flashObject].visible = on;
            eventLightPos = it.cameraTarget + 0.7f * glm::normalize(it.cameraPosition - it.cameraTarget);
            eventLightColor = it.flashColor;
            eventLightStrength = on ? 0.6f : 0.0f;
        }
    }

    if (t >= total)
        endInteraction(sc);
}
