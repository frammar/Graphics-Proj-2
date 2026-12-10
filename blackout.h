#pragma once

// The surgery blackout: after the player reads the wristband, the power dies.
// The room's lamps and glows flicker hard and go out, then the flashlight stutters and dies (F stops
// working), "Oh No! I need some light." shows, and the surgical lamp starts flickering in the dark,
// calling the player over, and the electrical panel glows faintly on the wall. Flicking the panel's
// breaker brings the lights back.
// The room stays dark until then, even if the player walks out and comes back.

#include <cmath>
#include "scene.h"
#include "lights.h"
#include "message.h"
#include "sound.h"
#include "interaction.h"

// a random-looking 0..1 value that stays the same for one step of `rate` steps a second
float stepNoise(float t, float rate)
{
    float s = sin(floor(t * rate) * 12.9898f) * 43758.5453f;
    return s - floor(s);
}

bool panelRestoring = false;     // the panel's close-up that is bringing the power back after the blackout

// The panel used any other time: its breaker switches the room's lights off, and a moment later
// back on (they flicker up again), all while the camera watches.
void panelSwitch(const Interactable& it, float dt)
{
    if (!it.active)
        return;
    float t = it.timer - FLY_TIME, before = t - dt;
    if (t >= PANEL_OFF_AT && t < PANEL_ON_AT)
        roomPower = 0.0f;
    else if (t >= PANEL_ON_AT && t < PANEL_ON_AT + BLACKOUT_RESTORE_TIME)
        roomPower = stepNoise(t, BLACKOUT_FLICKER_RATE) > 0.4f ? 1.0f : 0.1f;
    if (before < PANEL_ON_AT && t >= PANEL_ON_AT)
    {
        playSound(it.sound);           // the breaker clunks back up
        playSound(SOUND_LIGHTS_ON);
    }
}

// Call every frame, after updateAutomatic (it overrides the surgical lamp's light).
void updateBlackout(Scene& sc, float dt)
{
    // other rooms (and this one before and after) have their power
    roomPower = 1.0f;
    flashPower = 1.0f;
    flashDead = false;

    int panel = -1, lamp = -1;
    for (int i = 0; i < (int)sc.interactables.size(); i++)
    {
        if (sc.interactables[i].blackout)
            panel = i;
        if (sc.interactables[i].attractSpot)
            lamp = i;
    }
    if (panel < 0)
        return;
    Interactable& it = sc.interactables[panel];
    if (!storyReady(sc, it))
    {
        panelSwitch(it, dt);                       // the wristband hasn't been read yet: no blackout
        return;
    }

    // the breaker is flicked in the blackout (a moment into the panel's close-up): the lights flicker
    // back on, and the flashlight works again
    if (it.storyDone || (it.active && blackoutTime >= 0.0f && it.timer >= FLY_TIME + BLACKOUT_PANEL_DELAY))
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
            roomPower = stepNoise(blackoutRestore, BLACKOUT_FLICKER_RATE) > 0.4f ? 1.0f : 0.1f;
        else if (!panelRestoring)
            panelSwitch(it, dt);                   // used again later: lights off and back on
        return;
    }

    if (blackoutTime < 0.0f)
    {
        if (inter.active >= 0)
            return;                                // wait until the wristband close-up is over
        blackoutTime = 0.0f;
        playSound(SOUND_POWER_DOWN);
    }
    float before = blackoutTime;
    blackoutTime += dt;
    float t = blackoutTime;

    // 1. the room lights flicker hard, then die
    roomPower = t < BLACKOUT_ROOM_DIE && stepNoise(t, BLACKOUT_FLICKER_RATE) > 0.5f ? 1.0f : 0.0f;

    // 2. the flashlight stutters, then dies for good
    if (before < BLACKOUT_ROOM_DIE && t >= BLACKOUT_ROOM_DIE)
        playSound(SOUND_FLASH_DIE);
    if (t >= BLACKOUT_ROOM_DIE)
    {
        flashDead = true;
        flashPower = t < BLACKOUT_FLASH_DIE && stepNoise(t, BLACKOUT_FLICKER_RATE * 0.5f) > 0.55f ? 1.0f : 0.0f;
    }

    // 3. the message
    if (before < BLACKOUT_MESSAGE_AT && t >= BLACKOUT_MESSAGE_AT)
        showMessage(msgNeedLight);

    // 4. the surgical lamp: dead, then flickering hard (its buzz comes from the attract in interaction.h).
    // During its own close-up it is on, like before.
    if (lamp < 0)
        return;
    Interactable& lp = sc.interactables[lamp];
    if (!lp.active)
    {
        if (t < BLACKOUT_LAMP_AT)
            spotLevel = 0.0f;
        else if (stepNoise(t, BLACKOUT_LAMP_RATE) < BLACKOUT_LAMP_ON)
            spotLevel = 0.6f + 0.4f * stepNoise(t + 0.37f, BLACKOUT_LAMP_RATE * 2.0f);
        else
            spotLevel = 0.0f;
        sc.objects[lp.objectIndex].color = glm::vec3(glm::max(spotLevel, SPOT_DEAD_LEVEL));
        // (the room's one glow light is the panel's amber pulse, from its attract in interaction.h)
    }
}
