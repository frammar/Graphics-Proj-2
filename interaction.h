#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include "scene.h"
#include "player.h"
#include "sound.h"
#include "message.h"
#include "lights.h"
#include "config.h"

bool keys[8] = { false };
bool collisionChanged = false;

float blackoutTime = -1.0f;   // -1 = not started
float blackoutRestore = -1.0f;

struct InteractionState
{
    int active = -1;
    float time = 0.0f;
    bool opens = false;
    bool unlocking = false;
    float swing = 0.0f;
    glm::vec3 fromEye, fromTarget;
    glm::vec3 camPos, camTarget;
    glm::vec3 playerPos;
    float playerYaw = 0.0f;

    glm::vec3 eye, target;
    float worldFade = 0.0f;
    float screenFade = 0.0f;
    int switchTo = -1;
};

InteractionState inter;

// same as smoothstep in GLSL
float ease(float t, float a, float b)
{
    float k = (t - a) / (b - a);
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    return k * k * (3.0f - 2.0f * k);
}

bool storyReady(const Scene& sc, const Interactable& it)
{
    return it.storyNeeds < 0 || sc.interactables[it.storyNeeds].storyDone;
}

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
            continue;
        if (it.needs >= 0 && !sc.interactables[it.needs].storyDone)
            continue;
        if (it.yieldsTo >= 0)
        {
            const Interactable& first = sc.interactables[it.yieldsTo];
            if ((first.needs < 0 || sc.interactables[first.needs].storyDone) && !first.used)
                continue;
        }
        if (it.automatic || ((it.stays || it.moveOnE) && it.used))
            continue;
        if (it.knockRange > 0.0f && (!it.knockedDown || it.knockTimer < KNOCK_TIME))
            continue;

        // ignore height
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
    if (it.stays)
        o.position = it.startPosition + it.amount;
    o.rotation = it.startRotation;
    if (it.moveOnE)
    {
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

    it.startPosition = o.position;
    it.startRotation = o.rotation;
    it.startScale = o.scale;
    it.startColor = o.color;
    if (it.partner >= 0)
        it.partnerStart = sc.objects[it.partner].rotation;
    it.active = true;
    it.timer = 0.0f;
    eventLightStrength = 0.0f;   // or the glow stays on in front of the camera
    if (it.revealObject >= 0 && it.revealDropFrom != glm::vec3(0.0f) && storyReady(sc, it))
        it.revealRest = sc.objects[it.revealObject].position;

    inter.active = index;
    inter.time = 0.0f;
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
        inter.unlocking = it.locked && it.keyNeeded >= 0 && keys[it.keyNeeded];
        if (inter.unlocking)
        {
            it.locked = false;
            showMessage(msgKeyUsed);
        }
        inter.opens = !it.locked;

        glm::vec3 front = it.cameraPosition - it.cameraTarget;
        front.y = 0.0f;
        front = glm::normalize(front);
        glm::vec3 toPlayer = p.position - it.cameraTarget;
        toPlayer.y = 0.0f;

        inter.swing = it.openAngle;
        if (glm::dot(toPlayer, front) < 0.0f)
        {
            // player is behind the door, so open it the other way
            inter.swing = -it.openAngle;
            float d = glm::dot(it.cameraPosition - it.cameraTarget, front);
            inter.camPos = it.cameraPosition - 2.0f * d * front;
        }
    }
}

void endInteraction(Scene& sc)
{
    if (inter.active < 0)
        return;
    Interactable& it = sc.interactables[inter.active];
    resetObject(sc, it);
    it.active = false;
    bool reveal = storyReady(sc, it);   // check before markUsed changes it
    markUsed(sc, it);
    if (it.stays || it.knockRange > 0.0f)
        collisionChanged = true;
    if (it.givesKey >= 0)
        keys[it.givesKey] = true;
    if (it.knockRange > 0.0f)
    {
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
            sc.objects[it.revealObject].position = it.revealRest;
        it.revealObject = -1;
    }
    if (it.moveOnE && it.isPickup)
        sc.objects[it.objectIndex].visible = false;
    inter.active = -1;
    inter.worldFade = 0.0f;
}

void cancelInteraction(Scene& sc)
{
    if (inter.active < 0)
        return;
    endInteraction(sc);
    inter.screenFade = 0.0f;
}

void updateGameOver(Scene& sc, Interactable& it, float g, float gBefore)
{
    inter.eye = inter.camPos;
    inter.target = inter.camTarget;
    if (gBefore < LEAP_TIME && g >= LEAP_TIME)
        playSound(SOUND_PLAYER_HURT);

    if (g < LEAP_TIME + BLACK_TIME)
    {
        SceneObject& o = sc.objects[it.objectIndex];
        float f = glm::clamp(g / LEAP_TIME, 0.0f, 1.0f);
        f = f * f;
        o.scale = it.startScale * (1.0f + LEAP_GROW * f);

        glm::vec3 middleStart = it.startPosition + glm::vec3(0.0f, SPECIMEN_MIDDLE * it.startScale.y, 0.0f);
        glm::vec3 toCam = glm::normalize(inter.camPos - middleStart);
        // points its tentacles (-y) at the camera, only works along z
        float flip = glm::degrees(atan2(-toCam.z, -toCam.y));
        o.rotation.x = glm::mix(it.startRotation.x, flip, ease(g, 0.0f, LEAP_TIME * LEAP_TURN));

        float r = glm::radians(o.rotation.x);
        glm::vec3 middle = glm::vec3(0.0f, cos(r), sin(r)) * SPECIMEN_MIDDLE * o.scale.y;
        glm::vec3 face = inter.camPos + LEAP_FACE_GAP * glm::normalize(inter.camTarget - inter.camPos);
        o.position = glm::mix(it.startPosition, face - middle, f);
        inter.screenFade = ease(g, LEAP_TIME * LEAP_SCREEN_FADE, LEAP_TIME);
        return;
    }

    SceneObject& z = sc.objects[it.revealObject];
    glm::vec3 forward = glm::vec3(cos(glm::radians(inter.playerYaw)), 0.0f, sin(glm::radians(inter.playerYaw)));
    if (!z.visible)
    {
        sc.objects[it.objectIndex].visible = false;
        z.position = glm::vec3(inter.playerPos.x, 0.0f, inter.playerPos.z);
        z.rotation = glm::vec3(0.0f, ZOMBIE_MODEL_TURN - inter.playerYaw, 0.0f);
        z.visible = true;
        it.objectIndex = it.revealObject;   // so worldFade skips the zombie
        playSound(SOUND_ZOMBIE_ROAR);
        gameOverTime = 0.0f;
    }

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

void updateOpeningDoor(Scene& sc, Interactable& it, SceneObject& o, float t, float before)
{
    inter.worldFade = ease(t, FLY_TIME, DOOR_DARK);
    if (inter.unlocking && before < FLY_TIME && t >= FLY_TIME)
        playSound(SOUND_DOOR_UNLOCK);
    if (before < DOOR_SOUND && t >= DOOR_SOUND && it.sound != nullptr)
        playSound(it.sound);

    o.rotation.y = it.startRotation.y + inter.swing * ease(t, DOOR_SOUND, DOOR_OPENED);

    glm::vec3 forward = glm::normalize(inter.camTarget - inter.camPos);
    float throughDoor = glm::length(inter.camTarget - inter.camPos) + DOOR_PAST;
    float push = DOOR_CREEP * ease(t, FLY_TIME, DOOR_OPENED) + (throughDoor - DOOR_CREEP) * ease(t, DOOR_OPENED, DOOR_BLACK);
    inter.eye += forward * push;
    inter.target += forward * push;

    inter.screenFade = ease(t, DOOR_OPENED + DOOR_FADE_DELAY, DOOR_BLACK);
    if (t >= DOOR_BLACK)
    {
        // screen is black, safe to reset the door
        endInteraction(sc);
        inter.switchTo = it.targetScene;
    }
}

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
            float f = glm::min((t - drop) / DROP_FALL_TIME, 1.0f);
            SceneObject& d = sc.objects[it.revealObject];
            d.visible = true;
            d.position = glm::mix(it.revealDropFrom, it.revealRest, f * f);
        }
    }
    else if (it.revealLook != glm::vec3(0.0f))
    {
        float uncover = FLY_TIME + it.duration * DROP_AT;
        inter.target += (it.revealLook - inter.camTarget) * ease(t, uncover, uncover + DROP_LOOK_TIME) * k;
        if (t >= uncover)
            sc.objects[it.revealObject].visible = true;
    }
}

void updateMoveOnE(Scene& sc, Interactable& it, SceneObject& o, float t, float a)
{
    float m = glm::clamp((t - FLY_TIME) / it.autoTime, 0.0f, 1.0f);
    float f = ease(m, 0.0f, 1.0f);
    if (it.autoFall)
        f = m * m;
    o.position = it.startPosition + it.autoMove * f;
    o.rotation = it.startRotation + it.autoTurn * f;
    if (it.carries >= 0 && !it.used)
    {
        sc.objects[it.carries].position = o.position;
        sc.objects[it.carries].rotation = o.rotation;
    }
    if (it.isPickup)
    {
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
        // marked early so the next step can start
        markUsed(sc, it);
        if (it.autoHide)
            o.visible = false;
        if (it.revealObject >= 0)
            sc.objects[it.revealObject].visible = true;
    }
}

void updateObjectAnimation(Scene& sc, Interactable& it, SceneObject& o, float t, float before)
{
    float soundAt = FLY_TIME;
    if (it.moveOnE && it.autoFall)
        soundAt = FLY_TIME + it.autoTime;   // the jar only makes a sound when it lands
    if (before < soundAt && t >= soundAt && it.sound != nullptr)
        playSound(it.sound);

    float a = (t - FLY_TIME) / it.duration;
    if (a < 0.0f) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    // 0 -> 1 -> 0, `repeats` times
    float wave = 0.5f - 0.5f * cos(2.0f * 3.14159265f * it.repeats * a);
    if (it.stays)
        wave = ease(a, 0.0f, 1.0f);

    if (it.moveOnE)
    {
        updateMoveOnE(sc, it, o, t, a);
    }
    else if (it.isPickup)
    {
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
            r = glm::min(1.0f, SWING_HOLD * wave);   // capped so it stays open for a bit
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
            // it scales from its middle, so lift it off the floor
            float height = it.startPosition.y - SURGERY_FLOOR_Y;
            o.position.y = SURGERY_FLOOR_Y + height * glm::mix(1.0f, it.amount.y, wave);
        }
    }

    if (it.animation == ANIM_COLOR)
        o.color = glm::mix(it.startColor, it.amount, wave);

    if (it.flashObject >= 0)
    {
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

void updateInteraction(Scene& sc, float dt)
{
    inter.switchTo = -1;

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
    float before = inter.time;   // so sounds only play once
    inter.time += dt;
    float t = inter.time;
    it.timer = t;

    float total = FLY_TIME + it.duration + FLY_TIME;
    if (it.isDoor && inter.opens)
        total = DOOR_BLACK + FLY_TIME;   // never flies back, it ends in the dark
    else if (it.isDoor)
        total = LOCK_END;

    float k = ease(t, 0.0f, FLY_TIME) - ease(t, total - FLY_TIME, total);
    inter.eye = glm::mix(inter.fromEye, inter.camPos, k);
    inter.target = glm::mix(inter.fromTarget, inter.camTarget, k);

    if (it.gameOver && t >= FLY_TIME + it.duration)
    {
        float g = t - FLY_TIME - it.duration;
        updateGameOver(sc, it, g, before - FLY_TIME - it.duration);
        return;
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

float updateAttract(Scene& sc, Interactable& it, bool ready, bool held, float dt, float& lit)
{
    float glow = 0.0f;
    bool attractDone = it.storyDone || (it.attractUntil >= 0 && sc.interactables[it.attractUntil].used);

    if (it.attract && !attractDone && !it.active && ready && !held && inter.active < 0 && sc.objects[it.objectIndex].visible)
    {
        float before = it.attractTimer;
        it.attractTimer = fmod(it.attractTimer + dt, it.attractPeriod);
        if (it.attractTimer < before && it.attractSound != nullptr)
            playSound(it.attractSound);   // timer wrapped, new blink

        float t = it.attractTimer;
        if (it.attractPulse)
            glow = 0.5f - 0.5f * cos(2.0f * 3.14159265f * t / it.attractPeriod);
        else if (t < BLINK1_END || (t > BLINK2_START && t < BLINK2_END))
            glow = 1.0f;

        if (it.attractObject >= 0)
            sc.objects[it.attractObject].visible = glow > 0.5f;
        // only one event light, brightest glow gets it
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
        if (it.attractObject >= 0)
            sc.objects[it.attractObject].visible = false;
        if (inter.active < 0)
            eventLightStrength = 0.0f;
        it.attractTimer = -1.0f;
    }
    return glow;
}

void updateSurgicalLamp(Scene& sc, Interactable& it, bool ready, bool held, float glow)
{
    if (it.active || blackoutRestore >= 0.0f)
        spotLevel = 1.0f;
    else if (ready && !held)
        spotLevel = SPOT_BLINK_LEVEL + (1.0f - SPOT_BLINK_LEVEL) * glow;
    else
        spotLevel = 0.0f;
    sc.objects[it.objectIndex].color = glm::vec3(glm::max(spotLevel, SPOT_DEAD_LEVEL));
}

void updateAutoMove(Scene& sc, Interactable& it, const Player& p, bool ready, float dt)
{
    SceneObject& o = sc.objects[it.objectIndex];
    if (it.autoTimer < 0.0f)
    {
        float dist = glm::length(glm::vec2(o.position.x - p.position.x, o.position.z - p.position.z));
        if (!ready || (it.autoRange > 0.0f && dist > it.autoRange))
            return;
        glm::vec4 box = it.autoNotIn;
        if (p.position.x > box.x && p.position.x < box.y && p.position.z > box.z && p.position.z < box.w)
            return;   // still behind the curtains, wouldn't see it
        if (it.autoSeeAngle > 0.0f)
        {
            glm::vec3 toIt = glm::normalize(o.position + glm::vec3(0.0f, AUTO_SEE_HEIGHT, 0.0f) - eye_pos(p));
            float angle = glm::degrees(acos(glm::clamp(glm::dot(LookDir(p), toIt), -1.0f, 1.0f)));
            if (angle > it.autoSeeAngle)
                return;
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
        sc.objects[it.carries].position = o.position;
        sc.objects[it.carries].rotation = o.rotation;
    }
    if (a >= 1.0f)
    {
        markUsed(sc, it);
        if (it.endSound != nullptr)
            playSound(it.endSound);
        // rebuilding collision is slow, skip small moves
        if (glm::length(glm::vec2(it.autoMove.x, it.autoMove.z)) > REBUILD_MOVE && !it.autoHide)
            collisionChanged = true;
        if (it.autoHide)
            o.visible = false;
        if (it.revealObject >= 0)
            sc.objects[it.revealObject].visible = true;
    }
}

void updateAutomatic(Scene& sc, const Player& p, float dt)
{
    spotLevel = 1.0f;
    float lit = -1.0f;
    for (int i = 0; i < (int)sc.interactables.size(); i++)
    {
        Interactable& it = sc.interactables[i];
        bool ready = (it.needs < 0 || sc.interactables[it.needs].storyDone) && storyReady(sc, it)
                     && (it.attractNeeds < 0 || sc.interactables[it.attractNeeds].used);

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
                continue;   // already stood up once, leave it
            if (dist > it.knockRange || dist < 0.001f)
                continue;
            it.knockedDown = true;
            it.knockTimer = 0.0f;
            it.uprightPosition = o.position;
            it.uprightRotation = o.rotation;
            it.knockRotation = o.rotation;
            if (fabs(away.y) >= fabs(away.x))
                it.knockRotation.x += away.y > 0.0f ? 90.0f : -90.0f;
            else
                it.knockRotation.z += away.x > 0.0f ? -90.0f : 90.0f;
            it.animation = ANIM_ROTATE;
            it.amount = it.uprightRotation - it.knockRotation;
            playSound(SOUND_SIGN_FALL);
        }

        if (it.knockTimer < KNOCK_TIME)
        {
            it.knockTimer += dt;
            if (it.knockTimer >= KNOCK_TIME)
                collisionChanged = true;
            float t = it.knockTimer / KNOCK_FALL_TIME;
            float f = t * t;
            if (t >= 1.0f)
                f = 1.0f - KNOCK_BOUNCE * sin(3.14159265f * glm::clamp((it.knockTimer - KNOCK_FALL_TIME) / (KNOCK_TIME - KNOCK_FALL_TIME), 0.0f, 1.0f));
            o.rotation = glm::mix(it.uprightRotation, it.knockRotation, f);
            o.position = it.uprightPosition + glm::vec3(0.0f, it.knockLift * f, 0.0f);
        }
    }
}

float hintTimer = 0.0f;
void updateHint(Scene& sc, int sceneIndex, float dt)
{
    const int TV = 5;   // index in scene_lobby.h
    if (sceneIndex != 0 || TV >= (int)sc.interactables.size() || sc.interactables[TV].used)
        return;
    int found = sc.interactables[TV].attractUntil;
    if (found >= 0 && sc.interactables[found].used)
        return;
    if (inter.active >= 0 || shownMessage != nullptr)
        return;
    float before = hintTimer;
    hintTimer += dt;
    float next = before < HINT_FIRST ? HINT_FIRST : HINT_FIRST + HINT_REPEAT * (floor((before - HINT_FIRST) / HINT_REPEAT) + 1.0f);
    if (hintTimer >= next)
        showMessage(msgTvHint);
}
