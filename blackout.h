#pragma once

#include <cmath>
#include "scene.h"
#include "lights.h"
#include "message.h"
#include "sound.h"
#include "interaction.h"

// the sin trick from shaders, random 0..1 that changes `rate` times a second
float stepNoise(float t, float rate)
{
    float s = sin(floor(t * rate) * 12.9898f) * 43758.5453f;
    return s - floor(s);
}

void updateSigns(Scene& sc, float time)
{
    float cycle = floor(time / SIGN_FLICKER_EVERY);
    float inCycle = time - cycle * SIGN_FLICKER_EVERY;
    bool sputter = stepNoise(cycle, 1.0f) > 0.35f && inCycle < SIGN_FLICKER_TIME;   // skips some cycles so it's less regular
    float level = sputter ? (stepNoise(time, SIGN_FLICKER_RATE) > 0.5f ? 1.0f : SIGN_DIM_LEVEL) : 1.0f;
    for (SceneObject& o : sc.objects)
    {
        if (!o.flickerSign)
            continue;
        o.glow = level;
        if (o.signLight >= 0 && o.signLight < (int)sc.pointLightLevels.size())
            sc.pointLightLevels[o.signLight] = SIGN_LIGHT_LEVEL * level;
    }
}

float flickerOn(float t)
{
    if (stepNoise(t, BLACKOUT_FLICKER_RATE) > BLACKOUT_RESTORE_OFF)
        return 1.0f;
    return BLACKOUT_RESTORE_DIM;
}

bool panelRestoring = false;

void panelSwitch(const Interactable& it, float dt)
{
    if (!it.active)
        return;
    float t = it.timer - FLY_TIME;
    float before = t - dt;
    if (t >= PANEL_OFF_AT && t < PANEL_ON_AT)
        roomPower = 0.0f;
    else if (t >= PANEL_ON_AT && t < PANEL_ON_AT + BLACKOUT_RESTORE_TIME)
        roomPower = flickerOn(t);
    if (before < PANEL_ON_AT && t >= PANEL_ON_AT)
    {
        playSound(it.sound);
        playSound(SOUND_LIGHTS_ON);
    }
}

// has to run after updateAutomatic, it overrides the lamp
void updateBlackout(Scene& sc, float dt)
{
    roomPower = 1.0f;
    flashPower = 1.0f;
    flashDead = false;

    int panel = -1;
    int lamp = -1;
    for (int i = 0; i < (int)sc.interactables.size(); i++)
    {
        if (sc.interactables[i].blackout)
            panel = i;
        if (sc.interactables[i].attractSpot)
            lamp = i;
    }
    if (panel < 0)
        return;   // lobby
    Interactable& it = sc.interactables[panel];

    if (!storyReady(sc, it))
    {
        panelSwitch(it, dt);
        return;
    }

    bool panelFlicked = it.active && blackoutTime >= 0.0f && it.timer >= FLY_TIME + BLACKOUT_PANEL_DELAY;
    if (it.storyDone || panelFlicked)
    {
        if (blackoutRestore < 0.0f)
        {
            blackoutRestore = 0.0f;
            panelRestoring = it.active;
            flashlightOn = true;
            playSound(SOUND_POWER_UP);
            playSound(SOUND_LIGHTS_ON);
            playSound(SOUND_FLASH_CLICK);
        }
        if (!it.active)
            panelRestoring = false;
        blackoutRestore += dt;
        if (blackoutRestore < BLACKOUT_RESTORE_TIME)
            roomPower = flickerOn(blackoutRestore);
        else if (!panelRestoring)
            panelSwitch(it, dt);
        return;
    }

    if (blackoutTime < 0.0f)
    {
        // wait for the wristband close-up to finish
        if (inter.active >= 0)
            return;
        blackoutTime = 0.0f;
        playSound(SOUND_POWER_DOWN);
    }
    float before = blackoutTime;
    blackoutTime += dt;
    float t = blackoutTime;

    roomPower = 0.0f;
    if (t < BLACKOUT_ROOM_DIE && stepNoise(t, BLACKOUT_FLICKER_RATE) > BLACKOUT_ROOM_OFF)
        roomPower = 1.0f;

    if (before < BLACKOUT_ROOM_DIE && t >= BLACKOUT_ROOM_DIE)
        playSound(SOUND_FLASH_DIE);
    if (t >= BLACKOUT_ROOM_DIE)
    {
        flashDead = true;   // F doesn't work now
        flashPower = 0.0f;
        if (t < BLACKOUT_FLASH_DIE && stepNoise(t, BLACKOUT_FLICKER_RATE * 0.5f) > BLACKOUT_FLASH_OFF)
            flashPower = 1.0f;
    }

    if (before < BLACKOUT_MESSAGE_AT && t >= BLACKOUT_MESSAGE_AT)
        showMessage(msgNeedLight);

    if (lamp < 0)
        return;
    Interactable& lampI = sc.interactables[lamp];
    if (!lampI.active)
    {
        spotLevel = 0.0f;
        if (t >= BLACKOUT_LAMP_AT && stepNoise(t, BLACKOUT_LAMP_RATE) < BLACKOUT_LAMP_ON)
        {
            float r = stepNoise(t + 0.37f, BLACKOUT_LAMP_RATE * 2.0f);
            spotLevel = BLACKOUT_LAMP_MIN + (1.0f - BLACKOUT_LAMP_MIN) * r;
        }
        sc.objects[lampI.objectIndex].color = glm::vec3(glm::max(spotLevel, SPOT_DEAD_LEVEL));
    }
}
