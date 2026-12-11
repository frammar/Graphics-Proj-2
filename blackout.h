#pragma once

// The blackout in the surgery room.
// After you read the wristband the power goes out: the lights flicker and die, then the flashlight
// dies too, "Oh No! I need some light." shows up, and the surgical lamp starts flickering and buzzing.
// The electrical panel on the wall glows a bit, and using it turns the power back on.
// It stays dark until then, even if you leave the room and come back.

#include <cmath>
#include "scene.h"
#include "lights.h"
#include "message.h"
#include "sound.h"
#include "interaction.h"

// A random number between 0 and 1 that only changes `rate` times a second.
// We use it to make lights flicker. (sin of a big number, keep only the part after the
// decimal point. It's the same random trick people use in shaders.)
float stepNoise(float t, float rate)
{
    float s = sin(floor(t * rate) * 12.9898f) * 43758.5453f;
    return s - floor(s);
}

// Lit signs (the SURGERY sign over the lobby's surgery door): always glowing, so the door can be found in
// the dark; every SIGN_FLICKER_EVERY seconds or so, it sputters for a moment, and its light with it.
void updateSigns(Scene& sc, float time)
{
    float cycle = floor(time / SIGN_FLICKER_EVERY);
    float inCycle = time - cycle * SIGN_FLICKER_EVERY;
    bool sputter = stepNoise(cycle, 1.0f) > 0.35f && inCycle < SIGN_FLICKER_TIME;   // not every cycle: less regular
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

// the room lights coming back on: they flicker between full and dim for a bit
float flickerOn(float t)
{
    if (stepNoise(t, BLACKOUT_FLICKER_RATE) > BLACKOUT_RESTORE_OFF)
        return 1.0f;
    return BLACKOUT_RESTORE_DIM;
}

bool panelRestoring = false;   // true while it's the panel close-up that ended the blackout

// Using the panel when there's no blackout: the lights go off, then flicker back on.
void panelSwitch(const Interactable& it, float dt)
{
    if (!it.active)
        return;
    float t = it.timer - FLY_TIME;   // seconds since the camera got there
    float before = t - dt;
    if (t >= PANEL_OFF_AT && t < PANEL_ON_AT)
        roomPower = 0.0f;
    else if (t >= PANEL_ON_AT && t < PANEL_ON_AT + BLACKOUT_RESTORE_TIME)
        roomPower = flickerOn(t);
    if (before < PANEL_ON_AT && t >= PANEL_ON_AT)
    {
        playSound(it.sound);   // the switch goes back up
        playSound(SOUND_LIGHTS_ON);
    }
}

// Call every frame, after updateAutomatic (because this changes the surgical lamp's light).
void updateBlackout(Scene& sc, float dt)
{
    // normally everything has power
    roomPower = 1.0f;
    flashPower = 1.0f;
    flashDead = false;

    // find the panel and the lamp in this scene (the lobby has neither)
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
        return;
    Interactable& it = sc.interactables[panel];

    // wristband not read yet, so no blackout. the panel just switches the lights off and on
    if (!storyReady(sc, it))
    {
        panelSwitch(it, dt);
        return;
    }

    // the panel was used during the blackout: the power comes back and the flashlight works again
    bool panelFlicked = it.active && blackoutTime >= 0.0f && it.timer >= FLY_TIME + BLACKOUT_PANEL_DELAY;
    if (it.storyDone || panelFlicked)
    {
        if (blackoutRestore < 0.0f)
        {
            // first frame with power again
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
            panelSwitch(it, dt);   // using the panel again later
        return;
    }

    // start the blackout once the wristband close-up is finished
    if (blackoutTime < 0.0f)
    {
        if (inter.active >= 0)
            return;
        blackoutTime = 0.0f;
        playSound(SOUND_POWER_DOWN);
    }
    float before = blackoutTime;
    blackoutTime += dt;
    float t = blackoutTime;

    // 1. the room lights flicker, then die
    roomPower = 0.0f;
    if (t < BLACKOUT_ROOM_DIE && stepNoise(t, BLACKOUT_FLICKER_RATE) > BLACKOUT_ROOM_OFF)
        roomPower = 1.0f;

    // 2. then the flashlight flickers and dies
    if (before < BLACKOUT_ROOM_DIE && t >= BLACKOUT_ROOM_DIE)
        playSound(SOUND_FLASH_DIE);
    if (t >= BLACKOUT_ROOM_DIE)
    {
        flashDead = true;   // F doesn't work now
        flashPower = 0.0f;
        if (t < BLACKOUT_FLASH_DIE && stepNoise(t, BLACKOUT_FLICKER_RATE * 0.5f) > BLACKOUT_FLASH_OFF)
            flashPower = 1.0f;
    }

    // 3. the message
    if (before < BLACKOUT_MESSAGE_AT && t >= BLACKOUT_MESSAGE_AT)
        showMessage(msgNeedLight);

    // 4. the surgical lamp flickers in the dark (its buzz is the attract sound in interaction.h).
    // while you're spinning it, it stays on
    if (lamp < 0)
        return;
    Interactable& lampI = sc.interactables[lamp];
    if (!lampI.active)
    {
        spotLevel = 0.0f;
        if (t >= BLACKOUT_LAMP_AT && stepNoise(t, BLACKOUT_LAMP_RATE) < BLACKOUT_LAMP_ON)
        {
            // on, with a random brightness
            float r = stepNoise(t + 0.37f, BLACKOUT_LAMP_RATE * 2.0f);
            spotLevel = BLACKOUT_LAMP_MIN + (1.0f - BLACKOUT_LAMP_MIN) * r;
        }
        sc.objects[lampI.objectIndex].color = glm::vec3(glm::max(spotLevel, SPOT_DEAD_LEVEL));
    }
}
