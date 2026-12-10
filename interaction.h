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
#include "config.h"

bool keys[8] = { false };          // keys the player has picked up (see givesKey / keyNeeded)
bool collisionChanged = false;     // something moved for good: main.cpp rebuilds the scene's collision grid

struct InteractionState
{
    int active = -1;               // index into the scene's interactables, -1 = normal navigation
    float time = 0.0f;             // seconds since E was pressed
    bool opens = false;            // doors: true = it opens, false = it is locked and only rattles
    bool unlocking = false;        // doors: the key is used this time (plays the lock turning before it opens)
    float swing = 0.0f;            // doors: signed angle, picked so it swings away from the player
    glm::vec3 fromEye, fromTarget; // the player's camera when E was pressed (fly from it and back to it)
    glm::vec3 camPos, camTarget;   // the object's camera (doors: mirrored when used from the other side)
    glm::vec3 playerPos;           // where the player stood when E was pressed, and which way they faced
    float playerYaw = 0.0f;

    glm::vec3 eye, target;         // camera to use this frame (main.cpp reads these while active)
    float worldFade = 0.0f;        // 0..1, darkens everything except the active object
    float screenFade = 0.0f;       // 0..1, darkens everything
    int switchTo = -1;             // scene main.cpp must switch to this frame (-1 = none)
};

InteractionState inter;

// FLY_TIME, the door timeline and every other timing: config.h, section 12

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
// true once the story step this interactable waits for (storyNeeds) is done
bool storyReady(const Scene& sc, const Interactable& it)
{
    return it.storyNeeds < 0 || sc.interactables[it.storyNeeds].storyDone;
}

// marks an interaction as used; it only counts for the story if its story step was ready
void markUsed(const Scene& sc, Interactable& it)
{
    it.used = true;
    if (storyReady(sc, it))
        it.storyDone = true;
}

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
        if (it.needs >= 0 && !sc.interactables[it.needs].storyDone)
            continue;                // an earlier step of the story has not been done yet
        if (it.yieldsTo >= 0)
        {
            const Interactable& first = sc.interactables[it.yieldsTo];
            if ((first.needs < 0 || sc.interactables[first.needs].storyDone) && !first.used)
                continue;            // the other interaction on this object is the one to do now
        }
        if (it.automatic || ((it.stays || it.moveOnE) && it.used))
            continue;                // plays by itself / already moved for good
        if (it.knockRange > 0.0f && (!it.knockedDown || it.knockTimer < KNOCK_TIME))
            continue;                // still standing (or still falling): nothing to stand back up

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
    o.position = it.stays ? it.startPosition + it.amount : it.startPosition;
    o.rotation = it.startRotation;
    if (it.moveOnE)
    {
        // a one-way move: it stays where it ended up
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

void startInteraction(Scene& sc, int index, const Player& p)
{
    Interactable& it = sc.interactables[index];
    SceneObject& o = sc.objects[it.objectIndex];

    // remember how the object looks now, to put it back afterwards
    it.startPosition = o.position;
    it.startRotation = o.rotation;
    it.startScale = o.scale;
    it.startColor = o.color;
    if (it.partner >= 0)
        it.partnerStart = sc.objects[it.partner].rotation;
    it.active = true;
    it.timer = 0.0f;
    eventLightStrength = 0.0f;   // an attract glow (e.g. the note's) would otherwise stay on, right in the camera
    if (it.revealObject >= 0 && it.revealDropFrom != glm::vec3(0.0f) && storyReady(sc, it))
        it.revealRest = sc.objects[it.revealObject].position;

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
    inter.playerPos = p.position;
    inter.playerYaw = p.yaw;
    inter.worldFade = 0.0f;
    inter.screenFade = 0.0f;

    if (it.isDoor)
    {
        // a door unlocks for good once the player has its key
        inter.unlocking = it.locked && it.keyNeeded >= 0 && keys[it.keyNeeded];
        if (inter.unlocking)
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
    bool reveal = storyReady(sc, it);   // (before markUsed: the drop belongs to this use)
    markUsed(sc, it);
    if (it.stays || it.knockRange > 0.0f)
        collisionChanged = true;
    if (it.givesKey >= 0)
        keys[it.givesKey] = true;
    if (it.knockRange > 0.0f)
    {
        // stood back up: it stays that way (this is the "reset" of the fall)
        SceneObject& o = sc.objects[it.objectIndex];
        o.position = it.uprightPosition;
        o.rotation = it.uprightRotation;
        it.knockedDown = false;
        it.knockArmed = false;
    }
    if (it.revealObject >= 0 && reveal)   // its item only drops once its story step is ready
    {
        sc.objects[it.revealObject].visible = true;
        if (it.revealDropFrom != glm::vec3(0.0f))
            sc.objects[it.revealObject].position = it.revealRest;   // landed, even if cut short mid-fall
        it.revealObject = -1;
    }
    if (it.moveOnE && it.isPickup)
        sc.objects[it.objectIndex].visible = false;   // picked up (e.g. the wristband): it's in the player's pocket now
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

// The finale (see Interactable::gameOver). g = seconds since the object's animation finished,
// gBefore = the same one frame earlier (to start sounds exactly once).
void updateGameOver(Scene& sc, Interactable& it, float g, float gBefore)
{
    inter.eye = inter.camPos;
    inter.target = inter.camTarget;
    if (gBefore < LEAP_TIME && g >= LEAP_TIME)
        playSound(SOUND_PLAYER_HURT);

    if (g < LEAP_TIME + BLACK_TIME)
    {
        // leaps at the face: speeds up toward a spot just in front of the camera, growing as it comes,
        // and turns over (around x) so its tentacles (the model's -y end) land on the camera.
        // The model's middle is SPECIMEN_MIDDLE units above its origin.
        // shortcut: the turn is only around x, so it assumes the camera is straight along z from the
        // object (true for the specimen); use a full look-at rotation if another object needs it.
        SceneObject& o = sc.objects[it.objectIndex];
        float f = glm::clamp(g / LEAP_TIME, 0.0f, 1.0f);
        f = f * f;
        o.scale = it.startScale * (1.0f + LEAP_GROW * f);
        glm::vec3 toCam = glm::normalize(inter.camPos - (it.startPosition + glm::vec3(0.0f, SPECIMEN_MIDDLE * it.startScale.y, 0.0f)));
        float flip = glm::degrees(atan2(-toCam.z, -toCam.y));      // turn that points -y at the camera
        o.rotation.x = glm::mix(it.startRotation.x, flip, ease(g, 0.0f, LEAP_TIME * LEAP_TURN));   // turned before it arrives
        float r = glm::radians(o.rotation.x);
        glm::vec3 middle = glm::vec3(0.0f, cos(r), sin(r)) * SPECIMEN_MIDDLE * o.scale.y;
        glm::vec3 face = inter.camPos + LEAP_FACE_GAP * glm::normalize(inter.camTarget - inter.camPos);
        o.position = glm::mix(it.startPosition, face - middle, f);
        inter.screenFade = ease(g, LEAP_TIME * LEAP_SCREEN_FADE, LEAP_TIME);
        return;
    }

    // the player has turned: they stand where they were as the zombie, turned around to lunge at the
    // camera, which is back in the room the way they came (open floor, so never inside a wall)
    SceneObject& z = sc.objects[it.revealObject];
    glm::vec3 fwd = glm::vec3(cos(glm::radians(inter.playerYaw)), 0.0f, sin(glm::radians(inter.playerYaw)));
    if (!z.visible)
    {
        sc.objects[it.objectIndex].visible = false;
        z.position = glm::vec3(inter.playerPos.x, 0.0f, inter.playerPos.z);
        z.rotation = glm::vec3(0.0f, 270.0f - inter.playerYaw, 0.0f);  // the model faces +z; 90 - yaw would face where the player looked
        z.visible = true;
        it.objectIndex = it.revealObject;   // so the darkened room (worldFade) leaves the zombie lit
        playSound(SOUND_ZOMBIE_ROAR);
        gameOverTime = 0.0f;                // message.h: GAME OVER fades in
    }
    // the camera slowly closes in on its face, lit red from above
    float c = ease(g, LEAP_TIME + BLACK_TIME, LEAP_TIME + BLACK_TIME + ZOMBIE_ZOOM_TIME);
    inter.eye = z.position - fwd * (ZOMBIE_CAM_START - ZOMBIE_CAM_CLOSER * c) + glm::vec3(0.0f, ZOMBIE_CAM_HEIGHT, 0.0f);
    inter.target = z.position + glm::vec3(0.0f, ZOMBIE_LOOK_HEIGHT, 0.0f);
    inter.screenFade = 1.0f - ease(g, LEAP_TIME + BLACK_TIME, LEAP_TIME + BLACK_TIME + ZOMBIE_FADE);
    inter.worldFade = ZOMBIE_WORLD_FADE;
    eventLightPos = z.position + ZOMBIE_LIGHT_OFFSET - fwd * ZOMBIE_LIGHT_FORWARD;
    eventLightColor = ZOMBIE_LIGHT_COLOR;
    eventLightStrength = ZOMBIE_LIGHT_STRENGTH;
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
    if (it.isDoor)             // a locked door flies back after its rattle; an opening door ends at DOOR_BLACK
        total = inter.opens ? DOOR_BLACK + FLY_TIME : LOCK_END;   // (below), so it never starts flying back

    // camera: fly in, stay, fly back. k goes 0 -> 1 -> 0
    float k = ease(t, 0.0f, FLY_TIME) - ease(t, total - FLY_TIME, total);
    inter.eye = glm::mix(inter.fromEye, inter.camPos, k);
    inter.target = glm::mix(inter.fromTarget, inter.camTarget, k);

    if (it.gameOver && t >= FLY_TIME + it.duration)
    {
        updateGameOver(sc, it, t - FLY_TIME - it.duration, before - FLY_TIME - it.duration);
        return;
    }

    if (it.isDoor && inter.opens)
    {
        inter.worldFade = ease(t, FLY_TIME, DOOR_DARK);
        if (inter.unlocking && before < FLY_TIME && t >= FLY_TIME)
            playSound(SOUND_DOOR_UNLOCK);
        if (before < DOOR_SOUND && t >= DOOR_SOUND && it.sound != nullptr)
            playSound(it.sound);

        // the door swings slowly away from the player on its hinge
        o.rotation.y = it.startRotation.y + inter.swing * ease(t, DOOR_SOUND, DOOR_OPENED);

        // the camera creeps toward the door the whole time, then moves through the doorway
        // (stays still during the fly-in, so the fly-in ends exactly on the camera spot)
        glm::vec3 forward = glm::normalize(inter.camTarget - inter.camPos);
        float throughDoor = glm::length(inter.camTarget - inter.camPos) + DOOR_PAST;
        float push = DOOR_CREEP * ease(t, FLY_TIME, DOOR_OPENED) + (throughDoor - DOOR_CREEP) * ease(t, DOOR_OPENED, DOOR_BLACK);
        inter.eye += forward * push;
        inter.target += forward * push;

        inter.screenFade = ease(t, DOOR_OPENED + DOOR_FADE_DELAY, DOOR_BLACK);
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
    else
    {
        // something drops out: it falls (faster and faster) from revealDropFrom to its place, and the
        // camera turns down to watch it land; the camera only turns back during the fly back
        if (it.revealObject >= 0 && it.revealDropFrom != glm::vec3(0.0f) && storyReady(sc, it))
        {
            float drop = FLY_TIME + it.duration * DROP_AT;
            float look = ease(t, drop - DROP_LOOK_TIME * 0.5f, drop + DROP_LOOK_TIME * 0.5f);
            inter.target += (it.revealLook - inter.camTarget) * look * k;
            if (before < drop + DROP_FALL_TIME && t >= drop + DROP_FALL_TIME && it.revealSound != nullptr)
                playSound(it.revealSound);
            if (t >= drop)
            {
                float f = glm::min((t - drop) / DROP_FALL_TIME, 1.0f);
                SceneObject& d = sc.objects[it.revealObject];
                d.visible = true;
                d.position = glm::mix(it.revealDropFrom, it.revealRest, f * f);
            }
        }
        // something uncovered (e.g. under the wheelchair as it is pushed away): it shows up where it lies,
        // and the camera turns down to it
        else if (it.revealObject >= 0 && it.revealLook != glm::vec3(0.0f) && storyReady(sc, it))
        {
            float uncover = FLY_TIME + it.duration * DROP_AT;
            inter.target += (it.revealLook - inter.camTarget) * ease(t, uncover, uncover + DROP_LOOK_TIME) * k;
            if (t >= uncover)
                sc.objects[it.revealObject].visible = true;
        }

        // normal object: the animation plays while the camera is on it
        float soundAt = FLY_TIME + (it.moveOnE && it.autoFall ? it.autoTime : 0.0f);
        if (before < soundAt && t >= soundAt && it.sound != nullptr)
            playSound(it.sound);

        float a = (t - FLY_TIME) / it.duration;      // 0..1 progress of the animation
        if (a < 0.0f) a = 0.0f;
        if (a > 1.0f) a = 1.0f;
        float wave = 0.5f - 0.5f * cos(2.0f * 3.14159265f * it.repeats * a);   // 0 -> 1 -> 0, `repeats` times
        if (it.stays)
            wave = ease(a, 0.0f, 1.0f);                                       // 0 -> 1, and stays

        if (it.moveOnE)
        {
            // the automatic move (autoMove, autoTurn, autoTime...), played while the camera watches
            float m = glm::clamp((t - FLY_TIME) / it.autoTime, 0.0f, 1.0f);
            float f = it.autoFall ? m * m : ease(m, 0.0f, 1.0f);
            o.position = it.startPosition + it.autoMove * f;
            o.rotation = it.startRotation + it.autoTurn * f;
            if (it.carries >= 0 && !it.used)   // only until it lands: then the carried object moves on its own
            {
                sc.objects[it.carries].position = o.position;
                sc.objects[it.carries].rotation = o.rotation;
            }
            if (it.isPickup)
            {
                // held up to the face: a soft light from the viewer so all of it shows, not just the
                // part inside the torch beam; gone into the pocket before the camera flies back
                eventLightPos = it.cameraPosition;
                eventLightColor = PICKUP_LIGHT_COLOR;
                eventLightStrength = a < 1.0f ? PICKUP_LIGHT_STRENGTH : 0.0f;
                if (a >= 1.0f)
                    o.visible = false;
            }
            if (m >= 1.0f && !it.used)
            {
                markUsed(sc, it);
                if (it.autoHide)
                    o.visible = false;
                if (it.revealObject >= 0)
                    sc.objects[it.revealObject].visible = true;
            }
        }
        else if (it.isPickup)
        {
            // rise a little while turning once, then vanish (the player has it now)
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
                r = glm::min(1.0f, SWING_HOLD * wave);   // open, stay open a moment, close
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
            if (it.scaleOnFloor)   // it grows around its origin, so the origin's height above the floor grows with it
                o.position.y = SURGERY_FLOOR_Y + (it.startPosition.y - SURGERY_FLOOR_Y) * glm::mix(1.0f, it.amount.y, wave);
        }
        if (it.animation == ANIM_COLOR)
            o.color = glm::mix(it.startColor, it.amount, wave);

        if (it.flashObject >= 0)
        {
            // on during the top half of each wave, off in between: `repeats` hard flashes
            bool on = a > 0.0f && a < 1.0f && wave > 0.5f;
            if (on && !sc.objects[it.flashObject].visible && it.flashSound != nullptr)
                playSound(it.flashSound);
            sc.objects[it.flashObject].visible = on;
            eventLightPos = it.cameraTarget + EVENT_LIGHT_OFFSET * glm::normalize(it.cameraPosition - it.cameraTarget);
            eventLightColor = it.flashColor;
            eventLightStrength = on ? EVENT_LIGHT_STRENGTH : 0.0f;
        }
    }

    if (t >= total)
        endInteraction(sc);
}

// Things that happen without E: attract glitches (e.g. the TV) and knock-over objects (e.g. the wet
// floor sign falling when the player walks past). Call every frame, after updateInteraction.
float blackoutTime = -1.0f;   // seconds into the surgery blackout (-1 = not started), blackout.h
float blackoutRestore = -1.0f;   // seconds since the panel brought the power back (-1 = not yet), blackout.h

void updateAutomatic(Scene& sc, const Player& p, float dt)
{
    spotLevel = 1.0f;   // a scene without a dead surgical lamp has its spotlight on
    float lit = -1.0f;  // there is one event light: when two things call at once, the brighter one gets it
    for (Interactable& it : sc.interactables)
    {
        bool ready = (it.needs < 0 || sc.interactables[it.needs].storyDone) && storyReady(sc, it);
        float glow = 0.0f;
        // the surgical lamp only calls in the blackout: waits for it to reach the lamp, stops once the power is back
        bool held = it.attractSpot && (blackoutTime < BLACKOUT_LAMP_AT || blackoutRestore >= 0.0f);
        if (it.blackout && blackoutTime < BLACKOUT_MESSAGE_AT)
            held = true;                // the panel starts glowing with "I need some light."
        if (it.attract && !it.storyDone && !it.active && ready && !held && inter.active < 0 && sc.objects[it.objectIndex].visible)
        {
            // every attractPeriod seconds: two quick blinks of the object and its glow (or one slow
            // swell, for attractPulse), with the sound
            float before = it.attractTimer;
            it.attractTimer = fmod(it.attractTimer + dt, it.attractPeriod);
            if (it.attractTimer < before && it.attractSound != nullptr)
                playSound(it.attractSound);
            float t = it.attractTimer;
            if (it.attractPulse)
                glow = 0.5f - 0.5f * cos(2.0f * 3.14159265f * t / it.attractPeriod);
            else
                glow = (t < BLINK1_END || (t > BLINK2_START && t < BLINK2_END)) ? 1.0f : 0.0f;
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
        else if (it.attract && it.storyDone && !it.active && it.attractTimer >= 0.0f)
        {
            // used now: switch the glow off for good
            if (it.attractObject >= 0)
                sc.objects[it.attractObject].visible = false;
            if (inter.active < 0)
                eventLightStrength = 0.0f;
            it.attractTimer = -1.0f;
        }

        if (it.attractSpot)
        {
            // the surgical lamp: dead at first (on while it spins), sputters in the blackout (blackout.h),
            // then stays on once the power is back. The tint dims its glowing lenses along with the light.
            if (it.active || blackoutRestore >= 0.0f)
                spotLevel = 1.0f;
            else if (ready && !held)
                spotLevel = SPOT_BLINK_LEVEL + (1.0f - SPOT_BLINK_LEVEL) * glow;
            else
                spotLevel = 0.0f;
            sc.objects[it.objectIndex].color = glm::vec3(glm::max(spotLevel, SPOT_DEAD_LEVEL));
        }

        if (it.automatic && !it.used && storyReady(sc, it))
        {
            SceneObject& o = sc.objects[it.objectIndex];
            if (it.autoTimer < 0.0f)
            {
                float dist = glm::length(glm::vec2(o.position.x - p.position.x, o.position.z - p.position.z));
                if (!ready || (it.autoRange > 0.0f && dist > it.autoRange))
                    continue;
                glm::vec4 box = it.autoNotIn;
                if (p.position.x > box.x && p.position.x < box.y && p.position.z > box.z && p.position.z < box.w)
                    continue;                // e.g. still inside the curtains, where it can't be seen
                if (it.autoSeeAngle > 0.0f)
                {
                    glm::vec3 toIt = glm::normalize(o.position + glm::vec3(0.0f, AUTO_SEE_HEIGHT, 0.0f) - eye_pos(p));
                    if (glm::degrees(acos(glm::clamp(glm::dot(LookDir(p), toIt), -1.0f, 1.0f))) > it.autoSeeAngle)
                        continue;            // wait until the player is looking, so they see it start
                }
                it.autoTimer = 0.0f;
                it.startPosition = o.position;
                it.startRotation = o.rotation;
                if (it.sound != nullptr)
                    playSound(it.sound);
            }
            it.autoTimer += dt;
            float a = glm::min(it.autoTimer / it.autoTime, 1.0f);
            float f = it.autoFall ? a * a : ease(a, 0.0f, 1.0f);
            o.position = it.startPosition + it.autoMove * f;
            o.rotation = it.startRotation + it.autoTurn * f;
            if (it.carries >= 0)
            {
                // e.g. the specimen inside the jar: same spot and size, so it simply copies the jar
                sc.objects[it.carries].position = o.position;
                sc.objects[it.carries].rotation = o.rotation;
            }
            if (a >= 1.0f)
            {
                markUsed(sc, it);
                if (it.endSound != nullptr)
                    playSound(it.endSound);
                // rebuilding the grid takes a moment, so only when something big moved across the floor
                // (the tray, the wheelchair), not for the jar that broke or the specimen sliding a little
                if (glm::length(glm::vec2(it.autoMove.x, it.autoMove.z)) > REBUILD_MOVE && !it.autoHide)
                    collisionChanged = true;
                if (it.autoHide)
                    o.visible = false;
                if (it.revealObject >= 0)
                    sc.objects[it.revealObject].visible = true;
            }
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
