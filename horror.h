#pragma once

#include <cstdlib>
#include <iostream>
#include <cmath>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "scene.h"
#include "interactable.h"
#include "lights.h"
#include "sound.h"

// Horror effect, toggled with H at any time in any scene. While it is on:
//   - camera shake       (small constant shake + a stronger jolt every few seconds)
//   - light effects      (lamps flicker, everything turns red, darkness closes in, the spotlight sways)
//   - object animations  (some objects move on their own: rotate, slide, pulse)
//   - screen             (colors drain to grey except blood, more film grain, dark-red edges pulse
//                         with a heartbeat, lightning flashes through the window, nervous breathing)
// It only changes the "effect" variables in lights.h, so the light keys keep working underneath.

bool horrorOn = false;
float horrorTime = 0.0f;      // seconds since horror was turned on (drives every wave)
float horrorAmount = 0.0f;    // fades from 0 to 1 over 2 seconds, so the red color creeps in

// flicker: hold one random brightness for a short random time, then pick a new one
float flickerTimer = 0.0f;
float flickerTarget = 1.0f;

// jolt: a stronger shake every few seconds that dies away quickly
float joltTimer = 0.0f;       // seconds until the next jolt
float joltStrength = 0.0f;    // 1 right after a jolt, falls to 0

// each wall lamp flickers on its own (same idea as flickerTimer/flickerTarget, one per lamp)
float lampTimer[MAX_POINT_LIGHTS] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
float lampTarget[MAX_POINT_LIGHTS] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

// lightning through the window
float lightningTimer = 0.0f;  // seconds until the next flash
float lightningAge = 99.0f;   // seconds since the last flash started (99 = long ago)

const float HEARTBEAT = 0.857f;   // seconds per heartbeat (70 beats per minute)

// flashlight dying: every 6-14 seconds it stutters, goes out for a second, then comes back
float flashDieTimer = 0.0f;   // seconds until it dies next
float flashDeadAge = 99.0f;   // seconds since it started dying (99 = long ago)

// random number between a and b
float randomRange(float a, float b)
{
    return a + (b - a) * (rand() / (float)RAND_MAX);
}

// An object that moves on its own while horror is on.
// Only use objects that are NOT interactable, or the interaction reset and horror would fight.
struct HorrorObject
{
    int scene;                  // 0 = lobby, 1 = surgery
    int index;                  // index into that scene's objects
    AnimationType animation;    // ANIM_ROTATE, ANIM_TRANSLATE or ANIM_SCALE
    glm::vec3 amount;           // ROTATE: degrees, TRANSLATE: distance, SCALE: extra size (0.1 = 10% bigger)
    float speed;                // how fast it goes back and forth
    // its starting transform, saved by initHorror so it can be put back
    glm::vec3 startPosition = glm::vec3(0.0f);
    glm::vec3 startRotation = glm::vec3(0.0f);
    glm::vec3 startScale = glm::vec3(1.0f);
    bool valid = false;         // false if the index doesn't exist (e.g. the lobby isn't built yet)
};

std::vector<HorrorObject> horrorObjects;

void addHorrorObject(int scene, int index, AnimationType animation, glm::vec3 amount, float speed)
{
    HorrorObject h;
    h.scene = scene;
    h.index = index;
    h.animation = animation;
    h.amount = amount;
    h.speed = speed;
    horrorObjects.push_back(h);
}

// Pick the objects and save their starting transforms. Call once, after both scenes are built.
void initHorror(Scene scenes[])
{
    // Only objects that are NOT interactable (those are skipped below, with a console message).
    // Each scene uses rotation, translation and scaling.

    // surgery (scene 1)
    addHorrorObject(1, 10, ANIM_ROTATE,    glm::vec3(0.0f, 0.0f, 6.0f),   1.3f);  // IV drip tilts back and forth
    addHorrorObject(1,  3, ANIM_ROTATE,    glm::vec3(0.0f, 8.0f, 0.0f),   0.5f);  // surgical machine sways on its ceiling arm
    addHorrorObject(1,  9, ANIM_TRANSLATE, glm::vec3(0.0f, 0.0f, -0.25f), 0.6f);  // hospital bed slowly rolls
    addHorrorObject(1,  5, ANIM_SCALE,     glm::vec3(0.03f, 0.0f, 0.03f), 1.5f);  // curtain billows

    // lobby (scene 0)
    addHorrorObject(0, 11, ANIM_TRANSLATE, glm::vec3(0.0f, 0.0f, -0.3f),  0.5f);  // wheelchair creeps forward and back
    addHorrorObject(0,  9, ANIM_ROTATE,    glm::vec3(0.0f, 0.0f, 4.0f),   1.1f);  // bulletin board swings on the wall
    addHorrorObject(0, 10, ANIM_SCALE,     glm::vec3(0.08f),              1.8f);  // dead plant "breathes"

    for (int i = 0; i < (int)horrorObjects.size(); i++)
    {
        HorrorObject& h = horrorObjects[i];
        Scene& sc = scenes[h.scene];
        h.valid = h.index >= 0 && h.index < (int)sc.objects.size();
        if (!h.valid)
            std::cout << "horror.h: scene " << h.scene << " has no object " << h.index << ", skipped" << std::endl;

        // never move an interactable object (its interaction saves and resets its transform)
        for (int k = 0; k < (int)sc.interactables.size(); k++)
        {
            if (h.valid && sc.interactables[k].objectIndex == h.index)
            {
                h.valid = false;
                std::cout << "horror.h: scene " << h.scene << " object " << h.index
                          << " is interactable, skipped (pick another object)" << std::endl;
            }
        }

        if (h.valid)
        {
            h.startPosition = sc.objects[h.index].position;
            h.startRotation = sc.objects[h.index].rotation;
            h.startScale = sc.objects[h.index].scale;
        }
    }
}

// Put every horror object back where it started.
void resetHorrorObjects(Scene scenes[])
{
    for (int i = 0; i < (int)horrorObjects.size(); i++)
    {
        HorrorObject& h = horrorObjects[i];
        if (!h.valid)
            continue;
        SceneObject& o = scenes[h.scene].objects[h.index];
        o.position = h.startPosition;
        o.rotation = h.startRotation;
        o.scale = h.startScale;
    }
}

// H key: turn horror on or off.
void toggleHorror(Scene scenes[])
{
    horrorOn = !horrorOn;
    if (horrorOn)
    {
        horrorTime = 0.0f;
        horrorAmount = 0.0f;
        flickerTimer = 0.0f;
        joltTimer = randomRange(1.0f, 3.0f);
        lightningTimer = randomRange(3.0f, 6.0f);   // the first flash comes soon, so it's seen
        lightningAge = 99.0f;
        flashDieTimer = randomRange(5.0f, 9.0f);
        flashDeadAge = 99.0f;
        for (int i = 0; i < MAX_POINT_LIGHTS; i++)
            lampTimer[i] = 0.0f;
        playSound("sounds/horror_on.wav");
    }
    else
    {
        // back to normal: neutral light effects, no shake, objects where they started
        flicker = 1.0f;
        colorShift = glm::vec3(1.0f);
        extraFog = 0.0f;
        spotDirOffset = glm::vec3(0.0f);
        joltStrength = 0.0f;
        for (int i = 0; i < MAX_POINT_LIGHTS; i++)
            lampFlicker[i] = 1.0f;
        lightning = 0.0f;
        flashFlicker = 1.0f;
        vignetteStrength = BASE_VIGNETTE;
        vignetteColor = glm::vec3(0.0f);
        desaturate = 0.0f;
        grainAmount = BASE_GRAIN;
        resetHorrorObjects(scenes);
    }
}

// How bright the lightning is, t seconds after it started:
// a bright flash, a short dark gap, a second flash that fades out.
float lightningCurve(float t)
{
    if (t < 0.08f)
        return 1.0f;                                  // first flash
    if (t < 0.18f)
        return 0.0f;                                  // gap
    if (t < 0.6f)
        return 0.8f * (1.0f - (t - 0.18f) / 0.42f);   // second flash, fading out
    return 0.0f;
}

// Every frame. Everything uses dt, so it looks the same at any frame rate.
void updateHorror(float dt, Scene scenes[])
{
    if (!horrorOn)
        return;

    horrorTime += dt;
    horrorAmount += dt / 2.0f;
    if (horrorAmount > 1.0f)
        horrorAmount = 1.0f;

    // 1. flicker: when the timer runs out, pick a new brightness for a short random time
    flickerTimer -= dt;
    if (flickerTimer <= 0.0f)
    {
        if (randomRange(0.0f, 1.0f) < 0.15f)
            flickerTarget = randomRange(0.0f, 0.1f);    // sometimes almost a blackout
        else
            flickerTarget = randomRange(0.6f, 1.0f);    // usually just unsteady
        flickerTimer = randomRange(0.03f, 0.3f);
    }
    flicker = flickerTarget;

    // 1b. each wall lamp flickers on its own. When horror starts they go out one after
    //     another (lamp i is dark from 0.5 + 0.6*i seconds, for 0.8 seconds), then sputter back.
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        lampTimer[i] -= dt;
        if (lampTimer[i] <= 0.0f)
        {
            if (randomRange(0.0f, 1.0f) < 0.15f)
                lampTarget[i] = randomRange(0.0f, 0.1f);
            else
                lampTarget[i] = randomRange(0.5f, 1.0f);
            lampTimer[i] = randomRange(0.03f, 0.4f);
        }
        float outStart = 0.5f + 0.6f * i;
        bool dyingOut = horrorTime > outStart && horrorTime < outStart + 0.8f;
        lampFlicker[i] = dyingOut ? 0.0f : lampTarget[i];
    }

    // 1c. lightning: every 10-25 seconds the moonlight flashes twice.
    //     For a second after it, the room lights almost go out (it feels darker than before).
    lightningTimer -= dt;
    if (lightningTimer <= 0.0f)
    {
        lightningAge = 0.0f;
        lightningTimer = randomRange(10.0f, 25.0f);
    }
    lightningAge += dt;
    lightning = lightningCurve(lightningAge);
    if (lightningAge > 0.6f && lightningAge < 1.6f)
    {
        flicker *= 0.15f;
        for (int i = 0; i < MAX_POINT_LIGHTS; i++)
            lampFlicker[i] *= 0.15f;
    }

    // 1d. flashlight: an unsteady beam (two waves multiplied = an irregular wobble), and every
    //     6-14 seconds it stutters, goes out for a second, then sputters back on
    flashFlicker = 0.9f + 0.1f * sin(horrorTime * 37.0f) * sin(horrorTime * 13.0f);
    flashDieTimer -= dt;
    if (flashDieTimer <= 0.0f)
    {
        flashDeadAge = 0.0f;
        flashDieTimer = randomRange(6.0f, 14.0f);
    }
    flashDeadAge += dt;
    if (flashDeadAge < 0.4f)
    {
        // stutter: on and off every 0.05 seconds
        if (fmod(flashDeadAge, 0.1f) < 0.05f)
            flashFlicker = 0.2f;
    }
    else if (flashDeadAge < 1.4f)
        flashFlicker = 0.0f;           // dead
    else if (flashDeadAge < 1.6f)
        flashFlicker = 0.5f;           // weakly back on

    // 2. colors fade to a dim blood red, and the darkness closes in
    colorShift = glm::mix(glm::vec3(1.0f), glm::vec3(1.0f, 0.35f, 0.3f), horrorAmount);
    extraFog = 0.08f * horrorAmount;

    // 2b. screen: colors drain to grey (blood stays red), more grain, and the dark-red edges
    //     pulse with a heartbeat. A heartbeat is two beats close together ("lub-dub"):
    //     phase goes 0..1 each beat; each beat is a short bump (exp of minus a square).
    desaturate = 0.75f * horrorAmount;
    grainAmount = BASE_GRAIN + 0.035f * horrorAmount;
    float phase = fmod(horrorTime, HEARTBEAT) / HEARTBEAT;
    float lub = exp(-pow(phase / 0.06f, 2.0f));
    float dub = 0.6f * exp(-pow((phase - 0.25f) / 0.06f, 2.0f));
    vignetteStrength = BASE_VIGNETTE + (0.35f + 0.2f * (lub + dub)) * horrorAmount;
    vignetteColor = glm::vec3(0.12f, 0.0f, 0.0f) * horrorAmount;

    // 3. the surgical lamp's light swings slowly (its shadows swing with it)
    spotDirOffset = glm::vec3(0.25f * sin(0.8f * horrorTime), 0.0f, 0.15f * sin(0.6f * horrorTime));

    // 4. jolt: every 3-6 seconds the camera shakes hard, then calms down over 0.3 seconds
    joltTimer -= dt;
    if (joltTimer <= 0.0f)
    {
        joltStrength = 1.0f;
        joltTimer = randomRange(3.0f, 6.0f);
    }
    joltStrength -= dt / 0.3f;
    if (joltStrength < 0.0f)
        joltStrength = 0.0f;

    // 5. objects move back and forth around their starting transform
    for (int i = 0; i < (int)horrorObjects.size(); i++)
    {
        HorrorObject& h = horrorObjects[i];
        if (!h.valid)
            continue;
        SceneObject& o = scenes[h.scene].objects[h.index];
        float wave = sin(h.speed * horrorTime);   // -1..1, starts at 0 so nothing jumps

        if (h.animation == ANIM_ROTATE)
            o.rotation = h.startRotation + h.amount * wave;
        else if (h.animation == ANIM_TRANSLATE)
            o.position = h.startPosition + h.amount * wave;
        else if (h.animation == ANIM_SCALE)
            o.scale = h.startScale * (glm::vec3(1.0f) + h.amount * wave);
    }
}

// Camera shake: a small offset applied on top of the view matrix (identity when horror is off).
// Use it as: view = horrorShake() * view;
glm::mat4 horrorShake()
{
    if (!horrorOn)
        return glm::mat4(1.0f);

    // constant shake: two fast waves added together look less regular than one
    float x = 0.012f * sin(horrorTime * 23.0f) + 0.006f * sin(horrorTime * 41.0f);
    float y = 0.010f * sin(horrorTime * 29.0f + 1.0f);
    // the jolt adds a much bigger shake while it lasts
    x += joltStrength * 0.05f * sin(horrorTime * 60.0f);
    y += joltStrength * 0.04f * sin(horrorTime * 53.0f);
    // nervous breathing: a slow rise and fall (one breath every 4 seconds) with a slight sway
    y += 0.015f * sin(horrorTime * 6.2832f / 4.0f);
    x += 0.006f * sin(horrorTime * 6.2832f / 8.0f);

    return glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
}
