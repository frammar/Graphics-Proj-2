#pragma once

// Pressing E on things (both scenes use this).
// When you press E near an object you're looking at: you can't move, the camera flies over to the
// object, the object plays its animation, the camera flies back and the object goes back to how it was.
// Doors are a bit longer: the room goes dark around the door, it creaks open, the camera goes through
// and the next scene fades in.

#include <cmath>
#include <glm/glm.hpp>
#include "scene.h"
#include "player.h"
#include "sound.h"
#include "message.h"
#include "lights.h"        // for the event light (flashes and glows)
#include "config.h"

bool keys[8] = { false };          // which keys the player has (givesKey / keyNeeded)
bool collisionChanged = false;     // something moved for good, main.cpp rebuilds the collision

float blackoutTime = -1.0f;        // seconds since the surgery blackout started (-1 = not yet), see blackout.h
float blackoutRestore = -1.0f;     // seconds since the panel turned the power back on (-1 = not yet)

// everything about the interaction that's playing right now
struct InteractionState
{
    int active = -1;               // which interactable is playing (-1 = none, you can walk around)
    float time = 0.0f;             // seconds since E was pressed
    bool opens = false;            // doors: does it open or is it locked
    bool unlocking = false;        // doors: we're using the key this time
    float swing = 0.0f;            // doors: how far it opens (negative = the other way)
    glm::vec3 fromEye, fromTarget; // where the camera was when E was pressed
    glm::vec3 camPos, camTarget;   // where the camera goes
    glm::vec3 playerPos;           // where the player was standing
    float playerYaw = 0.0f;

    glm::vec3 eye, target;         // the camera for this frame (main.cpp uses these)
    float worldFade = 0.0f;        // 0..1, darkens everything except the object
    float screenFade = 0.0f;       // 0..1, darkens the whole screen
    int switchTo = -1;             // scene to switch to this frame (-1 = none)
};

InteractionState inter;

// goes from 0 (before a) to 1 (after b), smoothly (like smoothstep in GLSL)
float ease(float t, float a, float b)
{
    float k = (t - a) / (b - a);
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    return k * k * (3.0f - 2.0f * k);
}

// is the story step this one waits for done yet?
bool storyReady(const Scene& sc, const Interactable& it)
{
    return it.storyNeeds < 0 || sc.interactables[it.storyNeeds].storyDone;
}

// mark it as used. it only counts for the story if its story step was ready
void markUsed(const Scene& sc, Interactable& it)
{
    it.used = true;
    if (storyReady(sc, it))
        it.storyDone = true;
}

// returns the closest interactable you're close to and looking at, or -1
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
            continue;   // already picked up
        if (it.needs >= 0 && !sc.interactables[it.needs].storyDone)
            continue;   // the step before isn't done yet
        if (it.yieldsTo >= 0)
        {
            const Interactable& first = sc.interactables[it.yieldsTo];
            if ((first.needs < 0 || sc.interactables[first.needs].storyDone) && !first.used)
                continue;   // the other interaction on this object goes first
        }
        if (it.automatic || ((it.stays || it.moveOnE) && it.used))
            continue;   // moves by itself, or it already moved for good
        if (it.knockRange > 0.0f && (!it.knockedDown || it.knockTimer < KNOCK_TIME))
            continue;   // hasn't fallen over, nothing to stand up

        // distance on the floor only (ignore height)
        float dist = glm::length(glm::vec2(it.cameraTarget.x - p.position.x, it.cameraTarget.z - p.position.z));
        if (dist > it.range)
            continue;

        // angle between where we look and the object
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

// puts the object back the way it was
void resetObject(Scene& sc, Interactable& it)
{
    SceneObject& o = sc.objects[it.objectIndex];
    o.position = it.startPosition;
    if (it.stays)
        o.position = it.startPosition + it.amount;
    o.rotation = it.startRotation;
    if (it.moveOnE)
    {
        // this one only moves once, so it stays where it ended up
        o.position = it.startPosition + it.autoMove;
        o.rotation = it.startRotation + it.autoTurn;
    }
    o.scale = it.startScale;
    o.color = it.startColor;
    if (it.partner >= 0)
        sc.objects[it.partner].rotation = it.partnerStart;
    if (it.flashObject >= 0)
    {
        sc.objects[it.flashObject].visible = false;
        eventLightStrength = 0.0f;
    }
}

// called when E is pressed on interactable `index`
void startInteraction(Scene& sc, int index, const Player& p)
{
    Interactable& it = sc.interactables[index];
    SceneObject& o = sc.objects[it.objectIndex];

    // save how it looks now so we can reset it after
    it.startPosition = o.position;
    it.startRotation = o.rotation;
    it.startScale = o.scale;
    it.startColor = o.color;
    if (it.partner >= 0)
        it.partnerStart = sc.objects[it.partner].rotation;
    it.active = true;
    it.timer = 0.0f;
    eventLightStrength = 0.0f;   // turn off any glow, otherwise it stays on right in front of the camera
    if (it.revealObject >= 0 && it.revealDropFrom != glm::vec3(0.0f) && storyReady(sc, it))
        it.revealRest = sc.objects[it.revealObject].position;

    inter.active = index;
    inter.time = 0.0f;
    // start from wherever the camera is now (first or third person)
    glm::vec3 from = eye_pos(p);
    if (p.thirdPerson)
        from = thirdPersonCam(p, sc);
    inter.fromEye = from;
    inter.fromTarget = from + LookDir(p);
    inter.camPos = it.cameraPosition;
    inter.camTarget = it.cameraTarget;
    inter.playerPos = p.position;
    inter.playerYaw = p.yaw;
    inter.worldFade = 0.0f;
    inter.screenFade = 0.0f;

    if (it.isDoor)
    {
        // if we have the key it unlocks for good
        inter.unlocking = it.locked && it.keyNeeded >= 0 && keys[it.keyNeeded];
        if (inter.unlocking)
        {
            it.locked = false;
            showMessage(msgKeyUsed);
        }
        inter.opens = !it.locked;

        // the camera spot is on the door's front side. check which side the player is on
        glm::vec3 front = it.cameraPosition - it.cameraTarget;
        front.y = 0.0f;
        front = glm::normalize(front);
        glm::vec3 toPlayer = p.position - it.cameraTarget;
        toPlayer.y = 0.0f;

        inter.swing = it.openAngle;
        if (glm::dot(toPlayer, front) < 0.0f)
        {
            // player is behind the door: open it the other way and put the camera on this side
            inter.swing = -it.openAngle;
            float d = glm::dot(it.cameraPosition - it.cameraTarget, front);
            inter.camPos = it.cameraPosition - 2.0f * d * front;
        }
    }
}

// puts the object back and gives control back to the player
void endInteraction(Scene& sc)
{
    if (inter.active < 0)
        return;
    Interactable& it = sc.interactables[inter.active];
    resetObject(sc, it);
    it.active = false;
    bool reveal = storyReady(sc, it);   // check this before markUsed
    markUsed(sc, it);
    if (it.stays || it.knockRange > 0.0f)
        collisionChanged = true;
    if (it.givesKey >= 0)
        keys[it.givesKey] = true;
    if (it.knockRange > 0.0f)
    {
        // stood back up, so it stays up
        SceneObject& o = sc.objects[it.objectIndex];
        o.position = it.uprightPosition;
        o.rotation = it.uprightRotation;
        it.knockedDown = false;
        it.knockArmed = false;
    }
    if (it.revealObject >= 0 && reveal)
    {
        sc.objects[it.revealObject].visible = true;
        if (it.revealDropFrom != glm::vec3(0.0f))
            sc.objects[it.revealObject].position = it.revealRest;   // in case it was still falling
        it.revealObject = -1;   // only once
    }
    if (it.moveOnE && it.isPickup)
        sc.objects[it.objectIndex].visible = false;   // it's in the player's pocket now
    inter.active = -1;
    inter.worldFade = 0.0f;
}

// stops the interaction right away (like when you switch scenes in the middle of it)
void cancelInteraction(Scene& sc)
{
    if (inter.active < 0)
        return;
    endInteraction(sc);
    inter.screenFade = 0.0f;
}

// The ending. g = seconds since the specimen's animation finished, gBefore = same thing last frame.
// The specimen jumps at your face, the screen goes black, then you see yourself as the zombie.
void updateGameOver(Scene& sc, Interactable& it, float g, float gBefore)
{
    inter.eye = inter.camPos;
    inter.target = inter.camTarget;
    if (gBefore < LEAP_TIME && g >= LEAP_TIME)
        playSound(SOUND_PLAYER_HURT);

    if (g < LEAP_TIME + BLACK_TIME)
    {
        // it speeds up toward the camera, grows, and flips over (around x) so its tentacles
        // end up on the camera. this only works because the camera is straight in front of it on z
        SceneObject& o = sc.objects[it.objectIndex];
        float f = glm::clamp(g / LEAP_TIME, 0.0f, 1.0f);
        f = f * f;   // speeds up
        o.scale = it.startScale * (1.0f + LEAP_GROW * f);

        // the angle that points its tentacles (the model's -y side) at the camera
        glm::vec3 middleStart = it.startPosition + glm::vec3(0.0f, SPECIMEN_MIDDLE * it.startScale.y, 0.0f);
        glm::vec3 toCam = glm::normalize(inter.camPos - middleStart);
        float flip = glm::degrees(atan2(-toCam.z, -toCam.y));
        o.rotation.x = glm::mix(it.startRotation.x, flip, ease(g, 0.0f, LEAP_TIME * LEAP_TURN));

        // move it so its middle ends up just in front of the camera
        float r = glm::radians(o.rotation.x);
        glm::vec3 middle = glm::vec3(0.0f, cos(r), sin(r)) * SPECIMEN_MIDDLE * o.scale.y;
        glm::vec3 face = inter.camPos + LEAP_FACE_GAP * glm::normalize(inter.camTarget - inter.camPos);
        o.position = glm::mix(it.startPosition, face - middle, f);
        inter.screenFade = ease(g, LEAP_TIME * LEAP_SCREEN_FADE, LEAP_TIME);
        return;
    }

    // now you're the zombie, standing where you were, turned around toward the camera
    SceneObject& z = sc.objects[it.revealObject];
    glm::vec3 forward = glm::vec3(cos(glm::radians(inter.playerYaw)), 0.0f, sin(glm::radians(inter.playerYaw)));
    if (!z.visible)
    {
        sc.objects[it.objectIndex].visible = false;
        z.position = glm::vec3(inter.playerPos.x, 0.0f, inter.playerPos.z);
        z.rotation = glm::vec3(0.0f, ZOMBIE_MODEL_TURN - inter.playerYaw, 0.0f);
        z.visible = true;
        it.objectIndex = it.revealObject;   // so the darkening (worldFade) skips the zombie
        playSound(SOUND_ZOMBIE_ROAR);
        gameOverTime = 0.0f;                // starts the GAME OVER text (message.h)
    }

    // the camera slowly moves in on its face, with a red light above it
    float start = LEAP_TIME + BLACK_TIME;
    float c = ease(g, start, start + ZOMBIE_ZOOM_TIME);
    inter.eye = z.position - forward * (ZOMBIE_CAM_START - ZOMBIE_CAM_CLOSER * c) + glm::vec3(0.0f, ZOMBIE_CAM_HEIGHT, 0.0f);
    inter.target = z.position + glm::vec3(0.0f, ZOMBIE_LOOK_HEIGHT, 0.0f);
    inter.screenFade = 1.0f - ease(g, start, start + ZOMBIE_FADE);
    inter.worldFade = ZOMBIE_WORLD_FADE;
    eventLightPos = z.position + ZOMBIE_LIGHT_OFFSET - forward * ZOMBIE_LIGHT_FORWARD;
    eventLightColor = ZOMBIE_LIGHT_COLOR;
    eventLightStrength = ZOMBIE_LIGHT_STRENGTH;
}

// a door that opens: it swings open and the camera goes through
void updateOpeningDoor(Scene& sc, Interactable& it, SceneObject& o, float t, float before)
{
    inter.worldFade = ease(t, FLY_TIME, DOOR_DARK);
    if (inter.unlocking && before < FLY_TIME && t >= FLY_TIME)
        playSound(SOUND_DOOR_UNLOCK);
    if (before < DOOR_SOUND && t >= DOOR_SOUND && it.sound != nullptr)
        playSound(it.sound);

    // swing the door slowly
    o.rotation.y = it.startRotation.y + inter.swing * ease(t, DOOR_SOUND, DOOR_OPENED);

    // move the camera a little toward the door while it opens, then through it
    glm::vec3 forward = glm::normalize(inter.camTarget - inter.camPos);
    float throughDoor = glm::length(inter.camTarget - inter.camPos) + DOOR_PAST;
    float push = DOOR_CREEP * ease(t, FLY_TIME, DOOR_OPENED) + (throughDoor - DOOR_CREEP) * ease(t, DOOR_OPENED, DOOR_BLACK);
    inter.eye += forward * push;
    inter.target += forward * push;

    inter.screenFade = ease(t, DOOR_OPENED + DOOR_FADE_DELAY, DOOR_BLACK);
    if (t >= DOOR_BLACK)
    {
        // all black now: reset the door and tell main.cpp to switch scenes.
        // screenFade stays at 1 and fades out in updateInteraction
        endInteraction(sc);
        inter.switchTo = it.targetScene;
    }
}

// a locked door: it gets dark around it, the door rattles, then the light comes back
void updateLockedDoor(Interactable& it, SceneObject& o, float t, float before)
{
    inter.worldFade = ease(t, FLY_TIME, DOOR_DARK) - ease(t, LOCK_RATTLE, LOCK_LIGHT);
    if (before < DOOR_DARK && t >= DOOR_DARK)
    {
        playSound(SOUND_DOOR_LOCKED);
        showMessage(msgLocked);
    }

    float rattle = 0.0f;
    if (t > DOOR_DARK && t < LOCK_RATTLE)
        rattle = RATTLE_ANGLE * fabs(sin((t - DOOR_DARK) * RATTLE_SPEED));
    if (inter.swing < 0.0f)
        rattle = -rattle;
    o.rotation.y = it.startRotation.y + rattle;
}

// the hidden object that shows up: either it falls down from somewhere (revealDropFrom)
// or it was under the object and you see it when it moves away. the camera looks down at it.
// k is how far the camera is flown in (0..1)
void updateReveal(Scene& sc, Interactable& it, float t, float before, float k)
{
    if (it.revealObject < 0 || !storyReady(sc, it))
        return;

    if (it.revealDropFrom != glm::vec3(0.0f))
    {
        float drop = FLY_TIME + it.duration * DROP_AT;
        float look = ease(t, drop - DROP_LOOK_TIME * 0.5f, drop + DROP_LOOK_TIME * 0.5f);
        inter.target += (it.revealLook - inter.camTarget) * look * k;
        if (before < drop + DROP_FALL_TIME && t >= drop + DROP_FALL_TIME && it.revealSound != nullptr)
            playSound(it.revealSound);
        if (t >= drop)
        {
            // falls faster and faster (f*f)
            float f = glm::min((t - drop) / DROP_FALL_TIME, 1.0f);
            SceneObject& d = sc.objects[it.revealObject];
            d.visible = true;
            d.position = glm::mix(it.revealDropFrom, it.revealRest, f * f);
        }
    }
    else if (it.revealLook != glm::vec3(0.0f))
    {
        // it was under the object (the wristband under the wheelchair)
        float uncover = FLY_TIME + it.duration * DROP_AT;
        inter.target += (it.revealLook - inter.camTarget) * ease(t, uncover, uncover + DROP_LOOK_TIME) * k;
        if (t >= uncover)
            sc.objects[it.revealObject].visible = true;
    }
}

// a one-time move played with the camera watching (the jar falling, picking up the wristband).
// a = how far the animation is (0..1)
void updateMoveOnE(Scene& sc, Interactable& it, SceneObject& o, float t, float a)
{
    float m = glm::clamp((t - FLY_TIME) / it.autoTime, 0.0f, 1.0f);
    float f = ease(m, 0.0f, 1.0f);
    if (it.autoFall)
        f = m * m;   // falling speeds up
    o.position = it.startPosition + it.autoMove * f;
    o.rotation = it.startRotation + it.autoTurn * f;
    if (it.carries >= 0 && !it.used)
    {
        // the thing inside moves with it until it lands
        sc.objects[it.carries].position = o.position;
        sc.objects[it.carries].rotation = o.rotation;
    }
    if (it.isPickup)
    {
        // held up to your face: light it from the camera so you can read it
        eventLightPos = it.cameraPosition;
        eventLightColor = PICKUP_LIGHT_COLOR;
        eventLightStrength = 0.0f;
        if (a < 1.0f)
            eventLightStrength = PICKUP_LIGHT_STRENGTH;
        else
            o.visible = false;   // put it away before the camera flies back
    }
    if (m >= 1.0f && !it.used)
    {
        // marked as used now (not at the end) so the next step can start while we still watch
        markUsed(sc, it);
        if (it.autoHide)
            o.visible = false;
        if (it.revealObject >= 0)
            sc.objects[it.revealObject].visible = true;
    }
}

// the normal animations (rotate, move, scale, color) and the flash object
void updateObjectAnimation(Scene& sc, Interactable& it, SceneObject& o, float t, float before)
{
    float soundAt = FLY_TIME;
    if (it.moveOnE && it.autoFall)
        soundAt = FLY_TIME + it.autoTime;   // the jar makes its sound when it hits the floor
    if (before < soundAt && t >= soundAt && it.sound != nullptr)
        playSound(it.sound);

    float a = (t - FLY_TIME) / it.duration;   // 0..1 how far the animation is
    if (a < 0.0f) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    // goes 0 -> 1 -> 0, `repeats` times
    float wave = 0.5f - 0.5f * cos(2.0f * 3.14159265f * it.repeats * a);
    if (it.stays)
        wave = ease(a, 0.0f, 1.0f);   // goes 0 -> 1 and stays

    if (it.moveOnE)
    {
        updateMoveOnE(sc, it, o, t, a);
    }
    else if (it.isPickup)
    {
        // (the lobby key) goes up a bit and spins once, then it's gone
        o.position = it.startPosition + glm::vec3(0.0f, PICKUP_RISE, 0.0f) * ease(a, 0.0f, 1.0f);
        o.rotation.y = it.startRotation.y + 360.0f * ease(a, 0.0f, 1.0f);
        if (a >= 1.0f && o.visible)
        {
            o.visible = false;
            showMessage(msgKeyPicked);
        }
    }
    else if (it.animation == ANIM_ROTATE)
    {
        float r = ease(a, 0.0f, 1.0f);
        if (it.swing)
            r = glm::min(1.0f, SWING_HOLD * wave);   // open, wait, close
        o.rotation = it.startRotation + it.amount * r;
        if (it.partner >= 0)
            sc.objects[it.partner].rotation = it.partnerStart + it.partnerAmount * r;
        if (it.knockRange > 0.0f)
            o.position = glm::mix(it.startPosition, it.uprightPosition, ease(a, 0.0f, 1.0f));
    }

    if (it.animation == ANIM_TRANSLATE)
        o.position = it.startPosition + it.amount * wave;

    if (it.animation == ANIM_SCALE)
    {
        o.scale = it.startScale * glm::mix(glm::vec3(1.0f), it.amount, wave);
        if (it.scaleOnFloor)
        {
            // it grows around its middle, so lift it by the same amount to keep it on the floor
            float height = it.startPosition.y - SURGERY_FLOOR_Y;
            o.position.y = SURGERY_FLOOR_Y + height * glm::mix(1.0f, it.amount.y, wave);
        }
    }

    if (it.animation == ANIM_COLOR)
        o.color = glm::mix(it.startColor, it.amount, wave);

    if (it.flashObject >= 0)
    {
        // shown on the top half of every wave, so it flashes `repeats` times
        bool on = a > 0.0f && a < 1.0f && wave > 0.5f;
        if (on && !sc.objects[it.flashObject].visible && it.flashSound != nullptr)
            playSound(it.flashSound);
        sc.objects[it.flashObject].visible = on;
        eventLightPos = it.cameraTarget + EVENT_LIGHT_OFFSET * glm::normalize(it.cameraPosition - it.cameraTarget);
        eventLightColor = it.flashColor;
        eventLightStrength = 0.0f;
        if (on)
            eventLightStrength = EVENT_LIGHT_STRENGTH;
    }
}

// call every frame
void updateInteraction(Scene& sc, float dt)
{
    inter.switchTo = -1;

    // nothing playing: if we just came through a door, fade the screen back in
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
    float before = inter.time;   // last frame's time, so sounds only play once
    inter.time += dt;
    float t = inter.time;
    it.timer = t;

    // how long the whole thing takes: fly in, animation, fly back
    float total = FLY_TIME + it.duration + FLY_TIME;
    if (it.isDoor && inter.opens)
        total = DOOR_BLACK + FLY_TIME;   // ends at DOOR_BLACK, never flies back
    else if (it.isDoor)
        total = LOCK_END;

    // the camera: k goes 0 -> 1 (fly in), stays 1, then 1 -> 0 (fly back)
    float k = ease(t, 0.0f, FLY_TIME) - ease(t, total - FLY_TIME, total);
    inter.eye = glm::mix(inter.fromEye, inter.camPos, k);
    inter.target = glm::mix(inter.fromTarget, inter.camTarget, k);

    if (it.gameOver && t >= FLY_TIME + it.duration)
    {
        float g = t - FLY_TIME - it.duration;
        updateGameOver(sc, it, g, before - FLY_TIME - it.duration);
        return;   // the game is over, it never ends
    }

    if (it.isDoor && inter.opens)
    {
        updateOpeningDoor(sc, it, o, t, before);
        return;
    }

    if (it.isDoor)
    {
        updateLockedDoor(it, o, t, before);
    }
    else
    {
        updateReveal(sc, it, t, before, k);
        updateObjectAnimation(sc, it, o, t, before);
    }

    if (t >= total)
        endInteraction(sc);
}

// the blinking/glowing that calls the player over. returns how bright it is right now (0..1).
// lit = the brightest glow so far this frame, there's only one event light so the brightest one gets it
float updateAttract(Scene& sc, Interactable& it, bool ready, bool held, float dt, float& lit)
{
    float glow = 0.0f;
    bool attractDone = it.storyDone || (it.attractUntil >= 0 && sc.interactables[it.attractUntil].used);

    if (it.attract && !attractDone && !it.active && ready && !held && inter.active < 0 && sc.objects[it.objectIndex].visible)
    {
        float before = it.attractTimer;
        it.attractTimer = fmod(it.attractTimer + dt, it.attractPeriod);
        if (it.attractTimer < before && it.attractSound != nullptr)
            playSound(it.attractSound);   // the timer just wrapped around: a new blink

        float t = it.attractTimer;
        if (it.attractPulse)
            glow = 0.5f - 0.5f * cos(2.0f * 3.14159265f * t / it.attractPeriod);   // slow fade in and out
        else if (t < BLINK1_END || (t > BLINK2_START && t < BLINK2_END))
            glow = 1.0f;                                                         // two quick blinks

        if (it.attractObject >= 0)
            sc.objects[it.attractObject].visible = glow > 0.5f;
        if (it.attractStrength * glow >= lit)
        {
            lit = it.attractStrength * glow;
            if (it.attractLight != glm::vec3(0.0f))
                eventLightPos = it.attractLight;
            else
                eventLightPos = it.cameraTarget + EVENT_LIGHT_OFFSET * glm::normalize(it.cameraPosition - it.cameraTarget);
            eventLightColor = it.attractColor;
            eventLightStrength = lit;
        }
    }
    else if (it.attract && attractDone && !it.active && it.attractTimer >= 0.0f)
    {
        // it's been used, turn the glow off for good
        if (it.attractObject >= 0)
            sc.objects[it.attractObject].visible = false;
        if (inter.active < 0)
            eventLightStrength = 0.0f;
        it.attractTimer = -1.0f;
    }
    return glow;
}

// the surgical lamp's spotlight: off at first, on while it spins, flickers in the blackout
// (blackout.h does that part), and stays on once the power is back
void updateSurgicalLamp(Scene& sc, Interactable& it, bool ready, bool held, float glow)
{
    if (it.active || blackoutRestore >= 0.0f)
        spotLevel = 1.0f;
    else if (ready && !held)
        spotLevel = SPOT_BLINK_LEVEL + (1.0f - SPOT_BLINK_LEVEL) * glow;
    else
        spotLevel = 0.0f;
    // the lamp's glowing lenses get darker with it
    sc.objects[it.objectIndex].color = glm::vec3(glm::max(spotLevel, SPOT_DEAD_LEVEL));
}

// a one-time move that plays by itself (the wheelchair rolling at you, the tray, the specimen spilling)
void updateAutoMove(Scene& sc, Interactable& it, const Player& p, bool ready, float dt)
{
    SceneObject& o = sc.objects[it.objectIndex];
    if (it.autoTimer < 0.0f)
    {
        // not started yet, check if it should start now
        float dist = glm::length(glm::vec2(o.position.x - p.position.x, o.position.z - p.position.z));
        if (!ready || (it.autoRange > 0.0f && dist > it.autoRange))
            return;
        glm::vec4 box = it.autoNotIn;
        if (p.position.x > box.x && p.position.x < box.y && p.position.z > box.z && p.position.z < box.w)
            return;   // you're still inside the curtains, you wouldn't see it
        if (it.autoSeeAngle > 0.0f)
        {
            glm::vec3 toIt = glm::normalize(o.position + glm::vec3(0.0f, AUTO_SEE_HEIGHT, 0.0f) - eye_pos(p));
            float angle = glm::degrees(acos(glm::clamp(glm::dot(LookDir(p), toIt), -1.0f, 1.0f)));
            if (angle > it.autoSeeAngle)
                return;   // wait until you look at it
        }
        it.autoTimer = 0.0f;
        it.startPosition = o.position;
        it.startRotation = o.rotation;
        if (it.sound != nullptr)
            playSound(it.sound);
    }

    it.autoTimer += dt;
    float a = glm::min(it.autoTimer / it.autoTime, 1.0f);
    float f = ease(a, 0.0f, 1.0f);
    if (it.autoFall)
        f = a * a;
    o.position = it.startPosition + it.autoMove * f;
    o.rotation = it.startRotation + it.autoTurn * f;
    if (it.carries >= 0)
    {
        // the specimen is inside the jar, same spot and size, so just copy it
        sc.objects[it.carries].position = o.position;
        sc.objects[it.carries].rotation = o.rotation;
    }
    if (a >= 1.0f)
    {
        markUsed(sc, it);
        if (it.endSound != nullptr)
            playSound(it.endSound);
        // rebuilding the collision is slow, so only do it when something big moved far
        if (glm::length(glm::vec2(it.autoMove.x, it.autoMove.z)) > REBUILD_MOVE && !it.autoHide)
            collisionChanged = true;
        if (it.autoHide)
            o.visible = false;
        if (it.revealObject >= 0)
            sc.objects[it.revealObject].visible = true;
    }
}

// everything that happens without pressing E. call every frame after updateInteraction
void updateAutomatic(Scene& sc, const Player& p, float dt)
{
    spotLevel = 1.0f;   // the spotlight is on unless the surgical lamp says otherwise
    float lit = -1.0f;
    for (int i = 0; i < (int)sc.interactables.size(); i++)
    {
        Interactable& it = sc.interactables[i];
        bool ready = (it.needs < 0 || sc.interactables[it.needs].storyDone) && storyReady(sc, it)
                     && (it.attractNeeds < 0 || sc.interactables[it.attractNeeds].used);

        // the surgical lamp only blinks in the blackout (after BLACKOUT_LAMP_AT, until the power is back)
        // and the panel only starts glowing when "I need some light." shows up
        bool held = it.attractSpot && (blackoutTime < BLACKOUT_LAMP_AT || blackoutRestore >= 0.0f);
        if (it.blackout && blackoutTime < BLACKOUT_MESSAGE_AT)
            held = true;

        float glow = updateAttract(sc, it, ready, held, dt, lit);

        if (it.attractSpot)
            updateSurgicalLamp(sc, it, ready, held, glow);

        if (it.automatic && !it.used && storyReady(sc, it))
        {
            updateAutoMove(sc, it, p, ready, dt);
            continue;
        }

        if (it.knockRange <= 0.0f || it.active)
            continue;
        SceneObject& o = sc.objects[it.objectIndex];
        glm::vec2 away = glm::vec2(o.position.x - p.position.x, o.position.z - p.position.z);
        float dist = glm::length(away);

        if (!it.knockedDown)
        {
            if (!it.knockArmed)
                continue;   // stood back up once: it stays up until the player comes back into the room
            if (dist > it.knockRange || dist < 0.001f)
                continue;
            // falls away from the player, around x or z, whichever is closer to that direction
            it.knockedDown = true;
            it.knockTimer = 0.0f;
            it.uprightPosition = o.position;
            it.uprightRotation = o.rotation;
            it.knockRotation = o.rotation;
            if (fabs(away.y) >= fabs(away.x))
                it.knockRotation.x += away.y > 0.0f ? 90.0f : -90.0f;   // top tips toward +z or -z
            else
                it.knockRotation.z += away.x > 0.0f ? -90.0f : 90.0f;   // top tips toward +x or -x
            // E stands it back up: turn from lying to upright
            it.animation = ANIM_ROTATE;
            it.amount = it.uprightRotation - it.knockRotation;
            playSound(SOUND_SIGN_FALL);
        }

        if (it.knockTimer < KNOCK_TIME)
        {
            // falls faster and faster (like gravity), then bounces once on the floor
            it.knockTimer += dt;
            if (it.knockTimer >= KNOCK_TIME)
                collisionChanged = true;   // lying down now
            float t = it.knockTimer / KNOCK_FALL_TIME;
            float f = t * t;
            if (t >= 1.0f)
                f = 1.0f - KNOCK_BOUNCE * sin(3.14159265f * glm::clamp((it.knockTimer - KNOCK_FALL_TIME) / (KNOCK_TIME - KNOCK_FALL_TIME), 0.0f, 1.0f));
            o.rotation = glm::mix(it.uprightRotation, it.knockRotation, f);
            o.position = it.uprightPosition + glm::vec3(0.0f, it.knockLift * f, 0.0f);
        }
    }
}

// The first thing to do in the lobby is look at the TV: until the player has used it, a hint comes up
// a few seconds in, and again every so often (the lobby only: scene 0, its TV is interactable 5).
float hintTimer = 0.0f;
void updateHint(Scene& sc, int sceneIndex, float dt)
{
    const int TV = 5;
    if (sceneIndex != 0 || TV >= (int)sc.interactables.size() || sc.interactables[TV].used)
        return;
    int found = sc.interactables[TV].attractUntil;   // the player went straight to the surgery door: no need
    if (found >= 0 && sc.interactables[found].used)
        return;
    if (inter.active >= 0 || shownMessage != nullptr)
        return;                          // not over an interaction or another message
    float before = hintTimer;
    hintTimer += dt;
    float next = before < HINT_FIRST ? HINT_FIRST : HINT_FIRST + HINT_REPEAT * (floor((before - HINT_FIRST) / HINT_REPEAT) + 1.0f);
    if (hintTimer >= next)
        showMessage(msgTvHint);
}
