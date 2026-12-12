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
#include "config.h"

bool horrorOn = false;
float horrorTime = 0.0f;
float horrorAmount = 0.0f;   // fades 0 to 1 so the red creeps in

float flickerTimer = 0.0f;
float flickerTarget = 1.0f;

float joltTimer = 0.0f;
float joltStrength = 0.0f;

float lampTimer[MAX_POINT_LIGHTS];
float lampTarget[MAX_POINT_LIGHTS];

float lightningTimer = 0.0f;
float lightningAge = 99.0f;   // 99 = long ago

float tvGlitchTimer = 0.0f;
bool tvHorrorShown = false;
const int TV_ERROR_SCREEN = 16, TV_HORROR_SCREEN = 20;   // lobby objects, see scene_lobby.h
float flashDieTimer = 0.0f;
float flashDeadAge = 99.0f;

float randomRange(float a, float b)
{
    return a + (b - a) * (rand() / (float)RAND_MAX);
}

struct HorrorObject
{
    int scene;   // 0 = lobby, 1 = surgery
    int index;
    AnimationType animation;
    glm::vec3 amount;   // degrees, distance or extra size (0.1 = 10% bigger)
    float speed;
    const char* sound;
    glm::vec3 startPosition = glm::vec3(0.0f);
    glm::vec3 startRotation = glm::vec3(0.0f);
    glm::vec3 startScale = glm::vec3(1.0f);
    bool valid = false;
};

std::vector<HorrorObject> horrorObjects;

void addHorrorObject(int scene, int index, AnimationType animation, glm::vec3 amount, float speed, const char* sound)
{
    HorrorObject h;
    h.scene = scene;
    h.index = index;
    h.animation = animation;
    h.amount = amount;
    h.speed = speed;
    h.sound = sound;
    horrorObjects.push_back(h);
}

void initHorror(Scene scenes[])
{
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        lampFlicker[i] = 1.0f;
        lampTarget[i] = 1.0f;
        lampTimer[i] = 0.0f;
    }

    addHorrorObject(1, 10, ANIM_ROTATE,    glm::vec3(0.0f, 0.0f, 6.0f),   1.3f, nullptr);   // IV drip, silent.
    addHorrorObject(1,  3, ANIM_ROTATE,    glm::vec3(0.0f, 8.0f, 0.0f),   0.5f, "sounds/move_machine.wav");   // surgical machine
    addHorrorObject(1,  9, ANIM_TRANSLATE, glm::vec3(0.0f, 0.0f, -0.25f), 0.6f, "sounds/move_roll.wav");   // bed
    addHorrorObject(1,  5, ANIM_SCALE,     glm::vec3(0.03f, 0.0f, 0.03f), 1.5f, "sounds/move_curtain.wav");   // curtain

    addHorrorObject(0, 11, ANIM_TRANSLATE, glm::vec3(0.0f, 0.0f, -0.3f),  0.5f, "sounds/move_roll.wav");   // wheelchair
    addHorrorObject(0,  9, ANIM_ROTATE,    glm::vec3(0.0f, 0.0f, 4.0f),   1.1f, "sounds/move_board.wav");   // bulletin board
    addHorrorObject(0, 10, ANIM_SCALE,     glm::vec3(0.08f),              1.8f, "sounds/move_plant.wav");   // dead plant

    for (int i = 0; i < (int)horrorObjects.size(); i++)
    {
        HorrorObject& h = horrorObjects[i];
        Scene& sc = scenes[h.scene];
        h.valid = h.index >= 0 && h.index < (int)sc.objects.size();
        if (!h.valid)
            std::cout << "horror.h: scene " << h.scene << " has no object " << h.index << ", skipped" << std::endl;

        if (h.valid)
        {
            h.startPosition = sc.objects[h.index].position;
            h.startRotation = sc.objects[h.index].rotation;
            h.startScale = sc.objects[h.index].scale;
        }
    }
}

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

void toggleHorror(Scene scenes[])
{
    horrorOn = !horrorOn;
    if (horrorOn)
    {
        horrorTime = 0.0f;
        horrorAmount = 0.0f;
        flickerTimer = 0.0f;
        joltTimer = randomRange(JOLT_FIRST_MIN, JOLT_FIRST_MAX);
        lightningTimer = randomRange(LIGHTNING_FIRST_MIN, LIGHTNING_FIRST_MAX);   // first one comes early so it gets seen
        lightningAge = 99.0f;
        flashDieTimer = randomRange(FLASH_DIE_FIRST_MIN, FLASH_DIE_FIRST_MAX);
        flashDeadAge = 99.0f;
        tvGlitchTimer = TV_GLITCH_FIRST;
        tvHorrorShown = false;
        for (int i = 0; i < MAX_POINT_LIGHTS; i++)
            lampTimer[i] = 0.0f;
        playSound(SOUND_HORROR_ON);
    }
    else
    {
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
        scenes[0].objects[TV_ERROR_SCREEN].visible = true;
        scenes[0].objects[TV_HORROR_SCREEN].visible = false;
    }
}

// flash, short gap, then a second flash that fades out
float lightningCurve(float t)
{
    if (t < BOLT1_END)
        return 1.0f;
    if (t < BOLT_GAP_END)
        return 0.0f;
    if (t < BOLT2_END)
        return BOLT2_STRENGTH * (1.0f - (t - BOLT_GAP_END) / (BOLT2_END - BOLT_GAP_END));
    return 0.0f;
}

void updateHorror(float dt, Scene scenes[], int curScene)
{
    if (!horrorOn)
        return;

    horrorTime += dt;
    horrorAmount += dt / HORROR_FADE_IN;
    if (horrorAmount > 1.0f)
        horrorAmount = 1.0f;

    flickerTimer -= dt;
    if (flickerTimer <= 0.0f)
    {
        if (randomRange(0.0f, 1.0f) < FLICKER_BLACKOUT_CHANCE)
            flickerTarget = randomRange(0.0f, FLICKER_BLACKOUT_MAX);
        else
            flickerTarget = randomRange(FLICKER_MIN, FLICKER_MAX);
        flickerTimer = randomRange(FLICKER_HOLD_MIN, FLICKER_HOLD_MAX);
    }
    flicker = flickerTarget;

    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        lampTimer[i] -= dt;
        if (lampTimer[i] <= 0.0f)
        {
            if (randomRange(0.0f, 1.0f) < FLICKER_BLACKOUT_CHANCE)
                lampTarget[i] = randomRange(0.0f, FLICKER_BLACKOUT_MAX);
            else
                lampTarget[i] = randomRange(LAMP_FLICKER_MIN, LAMP_FLICKER_MAX);
            lampTimer[i] = randomRange(LAMP_HOLD_MIN, LAMP_HOLD_MAX);
        }
        // lamps go out one after another when horror starts
        float outStart = LAMP_OUT_FIRST + LAMP_OUT_GAP * i;
        bool dyingOut = horrorTime > outStart && horrorTime < outStart + LAMP_OUT_TIME;
        lampFlicker[i] = dyingOut ? 0.0f : lampTarget[i];
    }

    lightningTimer -= dt;
    if (lightningTimer <= 0.0f)
    {
        lightningAge = 0.0f;
        lightningTimer = randomRange(LIGHTNING_EVERY_MIN, LIGHTNING_EVERY_MAX);
    }
    lightningAge += dt;
    lightning = lightningCurve(lightningAge);
    // extra dark right after the flash
    if (lightningAge > LIGHTNING_DARK_FROM && lightningAge < LIGHTNING_DARK_TO)
    {
        flicker *= LIGHTNING_DARK;
        for (int i = 0; i < MAX_POINT_LIGHTS; i++)
            lampFlicker[i] *= LIGHTNING_DARK;
    }

    // two waves multiplied, so the wobble looks irregular
    flashFlicker = (1.0f - FLASH_WOBBLE) + FLASH_WOBBLE * sin(horrorTime * FLASH_WOBBLE_SPEED1) * sin(horrorTime * FLASH_WOBBLE_SPEED2);
    flashDieTimer -= dt;
    if (flashDieTimer <= 0.0f)
    {
        flashDeadAge = 0.0f;
        flashDieTimer = randomRange(FLASH_DIE_EVERY_MIN, FLASH_DIE_EVERY_MAX);
    }
    flashDeadAge += dt;
    if (flashDeadAge < FLASH_STUTTER_TIME)
    {
        if (fmod(flashDeadAge, FLASH_STUTTER_BLINK) < FLASH_STUTTER_BLINK / 2.0f)
            flashFlicker = FLASH_STUTTER_LEVEL;
    }
    else if (flashDeadAge < FLASH_DEAD_END)
        flashFlicker = 0.0f;
    else if (flashDeadAge < FLASH_WEAK_END)
        flashFlicker = FLASH_WEAK_LEVEL;

    colorShift = glm::mix(glm::vec3(1.0f), HORROR_COLOR, horrorAmount);
    extraFog = HORROR_EXTRA_FOG * horrorAmount;

    desaturate = HORROR_DESATURATE * horrorAmount;
    grainAmount = BASE_GRAIN + HORROR_EXTRA_GRAIN * horrorAmount;
    float phase = fmod(horrorTime, HEARTBEAT) / HEARTBEAT;
    // lub-dub: two bumps close together
    float lub = exp(-pow(phase / BEAT_WIDTH, 2.0f));
    float dub = DUB_STRENGTH * exp(-pow((phase - DUB_DELAY) / BEAT_WIDTH, 2.0f));
    vignetteStrength = BASE_VIGNETTE + (HORROR_VIGNETTE + HEARTBEAT_VIGNETTE * (lub + dub)) * horrorAmount;
    vignetteColor = HORROR_VIGNETTE_COLOR * horrorAmount;

    spotDirOffset = glm::vec3(SPOT_SWAY_X * sin(SPOT_SWAY_X_SPEED * horrorTime), 0.0f, SPOT_SWAY_Z * sin(SPOT_SWAY_Z_SPEED * horrorTime));

    joltTimer -= dt;
    if (joltTimer <= 0.0f)
    {
        joltStrength = 1.0f;
        joltTimer = randomRange(JOLT_EVERY_MIN, JOLT_EVERY_MAX);
    }
    joltStrength -= dt / JOLT_CALM_TIME;
    if (joltStrength < 0.0f)
        joltStrength = 0.0f;

    tvGlitchTimer -= dt;
    if (tvGlitchTimer <= 0.0f)
    {
        tvHorrorShown = !tvHorrorShown;
        tvGlitchTimer = tvHorrorShown ? randomRange(TV_HORROR_MIN, TV_HORROR_MAX) : randomRange(TV_NORMAL_MIN, TV_NORMAL_MAX);
    }
    scenes[0].objects[TV_ERROR_SCREEN].visible = !tvHorrorShown;
    scenes[0].objects[TV_HORROR_SCREEN].visible = tvHorrorShown;

    for (int i = 0; i < (int)horrorObjects.size(); i++)
    {
        HorrorObject& h = horrorObjects[i];
        if (!h.valid)
            continue;
        SceneObject& o = scenes[h.scene].objects[h.index];
        bool busy = false;   // its own interaction is playing, that one wins
        for (const Interactable& it : scenes[h.scene].interactables)
            if (it.active && it.objectIndex == h.index)
                busy = true;
        if (busy)
            continue;
        float wave = sin(h.speed * horrorTime);   // starts at 0 so nothing jumps

        // play the sound each time it turns around
        float half = 3.14159265f;
        float now = h.speed * horrorTime + half * 0.5f, before = h.speed * (horrorTime - dt) + half * 0.5f;
        if (h.scene == curScene && h.sound != nullptr && floor(now / half) != floor(before / half))
            playSound(h.sound);

        if (h.animation == ANIM_ROTATE)
            o.rotation = h.startRotation + h.amount * wave;
        else if (h.animation == ANIM_TRANSLATE)
            o.position = h.startPosition + h.amount * wave;
        else if (h.animation == ANIM_SCALE)
            o.scale = h.startScale * (glm::vec3(1.0f) + h.amount * wave);
    }
}

// use as: view = horrorShake() * view
glm::mat4 horrorShake()
{
    if (!horrorOn)
        return glm::mat4(1.0f);

    float x = SHAKE_X1 * sin(horrorTime * SHAKE_X1_SPEED) + SHAKE_X2 * sin(horrorTime * SHAKE_X2_SPEED);
    float y = SHAKE_Y * sin(horrorTime * SHAKE_Y_SPEED + 1.0f);
    x += joltStrength * JOLT_X * sin(horrorTime * JOLT_X_SPEED);
    y += joltStrength * JOLT_Y * sin(horrorTime * JOLT_Y_SPEED);
    y += NERVOUS_BREATH * sin(horrorTime * TWO_PI / NERVOUS_BREATH_PERIOD);
    x += NERVOUS_SWAY * sin(horrorTime * TWO_PI / NERVOUS_SWAY_PERIOD);

    return glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
}
