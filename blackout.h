#pragma once

// The surgery blackout: after the player reads the wristband, the power dies.
// The room's lamps and glows flicker hard and go out, then the flashlight stutters and dies (F stops
// working), "Oh No! I need some light." shows, and the surgical lamp starts flickering in the dark,
// calling the player over. Using the lamp brings the lights back.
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

float blackoutRestore = -1.0f;   // seconds since the lamp brought the power back (-1 = not yet)

// Call every frame, after updateAutomatic (it overrides the surgical lamp's light).
void updateBlackout(Scene& sc, float dt)
{
    // other rooms (and this one before and after) have their power
    roomPower = 1.0f;
    flashPower = 1.0f;
    flashDead = false;

    int lamp = -1;
    for (int i = 0; i < (int)sc.interactables.size(); i++)
        if (sc.interactables[i].blackout)
            lamp = i;
    if (lamp < 0)
        return;
    Interactable& it = sc.interactables[lamp];
    if (it.needs >= 0 && !sc.interactables[it.needs].used)
        return;                                    // the wristband hasn't been read yet

    if (it.used)
    {
        // the lamp is fixed: the lights flicker back on, and the flashlight works again
        if (blackoutRestore < 0.0f)
        {
            blackoutRestore = 0.0f;
            flashlightOn = true;
        }
        blackoutRestore += dt;
        if (blackoutRestore < BLACKOUT_RESTORE_TIME)
            roomPower = stepNoise(blackoutRestore, BLACKOUT_FLICKER_RATE) > 0.4f ? 1.0f : 0.1f;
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
    if (!it.active)
    {
        if (t < BLACKOUT_LAMP_AT)
            spotLevel = 0.0f;
        else if (stepNoise(t, BLACKOUT_LAMP_RATE) < BLACKOUT_LAMP_ON)
            spotLevel = 0.6f + 0.4f * stepNoise(t + 0.37f, BLACKOUT_LAMP_RATE * 2.0f);
        else
            spotLevel = 0.0f;
        sc.objects[it.objectIndex].color = glm::vec3(glm::max(spotLevel, SPOT_DEAD_LEVEL));
        if (inter.active < 0)
        {
            // the only glow in the room is the lamp's, flickering with it (no other object calls in the dark)
            eventLightPos = it.attractLight != glm::vec3(0.0f) ? it.attractLight
                : it.cameraTarget + EVENT_LIGHT_OFFSET * glm::normalize(it.cameraPosition - it.cameraTarget);
            eventLightColor = it.attractColor;
            eventLightStrength = BLACKOUT_LAMP_GLOW * spotLevel;
        }
    }
}
