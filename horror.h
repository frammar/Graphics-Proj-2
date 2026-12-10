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
float lampTimer[MAX_POINT_LIGHTS];   // set in initHorror
float lampTarget[MAX_POINT_LIGHTS];

// lightning through the window
float lightningTimer = 0.0f;  // seconds until the next flash
float lightningAge = 99.0f;   // seconds since the last flash started (99 = long ago)

// all of horror's timings and strengths: config.h, section 11

// flashlight dying: every 6-14 seconds it stutters, goes out for a second, then comes back
float tvGlitchTimer = 0.0f;   // seconds until the lobby TVs cut to / back from the horror screen
bool tvHorrorShown = false;
const int TV_ERROR_SCREEN = 16, TV_HORROR_SCREEN = 20;   // lobby objects (scene_lobby.h)
float flashDieTimer = 0.0f;   // seconds until it dies next
float flashDeadAge = 99.0f;   // seconds since it started dying (99 = long ago)

// random number between a and b
float randomRange(float a, float b)
{
    return a + (b - a) * (rand() / (float)RAND_MAX);
}

// An object that moves on its own while horror is on.
// An interactable object can be one too (the plant): horror leaves it alone while its interaction plays.
struct HorrorObject
{
    int scene;                  // 0 = lobby, 1 = surgery
    int index;                  // index into that scene's objects
    AnimationType animation;    // ANIM_ROTATE, ANIM_TRANSLATE or ANIM_SCALE
    glm::vec3 amount;           // ROTATE: degrees, TRANSLATE: distance, SCALE: extra size (0.1 = 10% bigger)
    float speed;                // how fast it goes back and forth
    const char* sound;          // played each time it starts moving the other way (in the player's scene)
    // its starting transform, saved by initHorror so it can be put back
    glm::vec3 startPosition = glm::vec3(0.0f);
    glm::vec3 startRotation = glm::vec3(0.0f);
    glm::vec3 startScale = glm::vec3(1.0f);
    bool valid = false;         // false if the index doesn't exist (e.g. the lobby isn't built yet)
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

// Pick the objects and save their starting transforms. Call once, after both scenes are built.
void initHorror(Scene scenes[])
{
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        lampFlicker[i] = 1.0f;   // every lamp steady until horror starts
        lampTarget[i] = 1.0f;
        lampTimer[i] = 0.0f;
    }

    // (an interactable one is left alone while its own interaction plays, see updateHorror)
    // Each scene uses rotation, translation and scaling.

    // surgery (scene 1)
    addHorrorObject(1, 10, ANIM_ROTATE,    glm::vec3(0.0f, 0.0f, 6.0f),   1.3f, nullptr);   // (silent: its squeak was too shrill)  // IV drip tilts back and forth
    addHorrorObject(1,  3, ANIM_ROTATE,    glm::vec3(0.0f, 8.0f, 0.0f),   0.5f, "sounds/move_machine.wav");  // surgical machine sways on its ceiling arm
    addHorrorObject(1,  9, ANIM_TRANSLATE, glm::vec3(0.0f, 0.0f, -0.25f), 0.6f, "sounds/move_roll.wav");  // hospital bed slowly rolls
    addHorrorObject(1,  5, ANIM_SCALE,     glm::vec3(0.03f, 0.0f, 0.03f), 1.5f, "sounds/move_curtain.wav");  // curtain billows

    // lobby (scene 0)
    addHorrorObject(0, 11, ANIM_TRANSLATE, glm::vec3(0.0f, 0.0f, -0.3f),  0.5f, "sounds/move_roll.wav");  // wheelchair creeps forward and back
    addHorrorObject(0,  9, ANIM_ROTATE,    glm::vec3(0.0f, 0.0f, 4.0f),   1.1f, "sounds/move_board.wav");  // bulletin board swings on the wall
    addHorrorObject(0, 10, ANIM_SCALE,     glm::vec3(0.08f),              1.8f, "sounds/move_plant.wav");  // dead plant "breathes"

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
        joltTimer = randomRange(JOLT_FIRST_MIN, JOLT_FIRST_MAX);
        lightningTimer = randomRange(LIGHTNING_FIRST_MIN, LIGHTNING_FIRST_MAX);   // the first flash comes soon, so it's seen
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
        scenes[0].objects[TV_ERROR_SCREEN].visible = true;
        scenes[0].objects[TV_HORROR_SCREEN].visible = false;
    }
}

// How bright the lightning is, t seconds after it started:
// a bright flash, a short dark gap, a second flash that fades out.
float lightningCurve(float t)
{
    if (t < BOLT1_END)
        return 1.0f;                                  // first flash
    if (t < BOLT_GAP_END)
        return 0.0f;                                  // gap
    if (t < BOLT2_END)
        return BOLT2_STRENGTH * (1.0f - (t - BOLT_GAP_END) / (BOLT2_END - BOLT_GAP_END));   // second flash, fading out
    return 0.0f;
}

// Every frame. Everything uses dt, so it looks the same at any frame rate.
void updateHorror(float dt, Scene scenes[], int curScene)
{
    if (!horrorOn)
        return;

    horrorTime += dt;
    horrorAmount += dt / HORROR_FADE_IN;
    if (horrorAmount > 1.0f)
        horrorAmount = 1.0f;

    // 1. flicker: when the timer runs out, pick a new brightness for a short random time
    flickerTimer -= dt;
    if (flickerTimer <= 0.0f)
    {
        if (randomRange(0.0f, 1.0f) < FLICKER_BLACKOUT_CHANCE)
            flickerTarget = randomRange(0.0f, FLICKER_BLACKOUT_MAX);    // sometimes almost a blackout
        else
            flickerTarget = randomRange(FLICKER_MIN, FLICKER_MAX);      // usually just unsteady
        flickerTimer = randomRange(FLICKER_HOLD_MIN, FLICKER_HOLD_MAX);
    }
    flicker = flickerTarget;

    // 1b. each wall lamp flickers on its own. When horror starts they go out one after
    //     another (lamp i is dark from LAMP_OUT_FIRST + LAMP_OUT_GAP * i seconds), then sputter back.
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
        float outStart = LAMP_OUT_FIRST + LAMP_OUT_GAP * i;
        bool dyingOut = horrorTime > outStart && horrorTime < outStart + LAMP_OUT_TIME;
        lampFlicker[i] = dyingOut ? 0.0f : lampTarget[i];
    }

    // 1c. lightning: every 10-25 seconds the moonlight flashes twice.
    //     For a second after it, the room lights almost go out (it feels darker than before).
    lightningTimer -= dt;
    if (lightningTimer <= 0.0f)
    {
        lightningAge = 0.0f;
        lightningTimer = randomRange(LIGHTNING_EVERY_MIN, LIGHTNING_EVERY_MAX);
    }
    lightningAge += dt;
    lightning = lightningCurve(lightningAge);
    if (lightningAge > LIGHTNING_DARK_FROM && lightningAge < LIGHTNING_DARK_TO)
    {
        flicker *= LIGHTNING_DARK;
        for (int i = 0; i < MAX_POINT_LIGHTS; i++)
            lampFlicker[i] *= LIGHTNING_DARK;
    }

    // 1d. flashlight: an unsteady beam (two waves multiplied = an irregular wobble), and every
    //     6-14 seconds it stutters, goes out for a second, then sputters back on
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
        // stutter: off for the first half of every blink
        if (fmod(flashDeadAge, FLASH_STUTTER_BLINK) < FLASH_STUTTER_BLINK / 2.0f)
            flashFlicker = FLASH_STUTTER_LEVEL;
    }
    else if (flashDeadAge < FLASH_DEAD_END)
        flashFlicker = 0.0f;           // dead
    else if (flashDeadAge < FLASH_WEAK_END)
        flashFlicker = FLASH_WEAK_LEVEL;   // weakly back on

    // 2. colors fade to a dim blood red, and the darkness closes in
    colorShift = glm::mix(glm::vec3(1.0f), HORROR_COLOR, horrorAmount);
    extraFog = HORROR_EXTRA_FOG * horrorAmount;

    // 2b. screen: colors drain to grey (blood stays red), more grain, and the dark-red edges
    //     pulse with a heartbeat. A heartbeat is two beats close together ("lub-dub"):
    //     phase goes 0..1 each beat; each beat is a short bump (exp of minus a square).
    desaturate = HORROR_DESATURATE * horrorAmount;
    grainAmount = BASE_GRAIN + HORROR_EXTRA_GRAIN * horrorAmount;
    float phase = fmod(horrorTime, HEARTBEAT) / HEARTBEAT;
    float lub = exp(-pow(phase / BEAT_WIDTH, 2.0f));
    float dub = DUB_STRENGTH * exp(-pow((phase - DUB_DELAY) / BEAT_WIDTH, 2.0f));
    vignetteStrength = BASE_VIGNETTE + (HORROR_VIGNETTE + HEARTBEAT_VIGNETTE * (lub + dub)) * horrorAmount;
    vignetteColor = HORROR_VIGNETTE_COLOR * horrorAmount;

    // 3. the surgical lamp's light swings slowly (its shadows swing with it)
    spotDirOffset = glm::vec3(SPOT_SWAY_X * sin(SPOT_SWAY_X_SPEED * horrorTime), 0.0f, SPOT_SWAY_Z * sin(SPOT_SWAY_Z_SPEED * horrorTime));

    // 4. jolt: every few seconds the camera shakes hard, then calms down
    joltTimer -= dt;
    if (joltTimer <= 0.0f)
    {
        joltStrength = 1.0f;
        joltTimer = randomRange(JOLT_EVERY_MIN, JOLT_EVERY_MAX);
    }
    joltStrength -= dt / JOLT_CALM_TIME;
    if (joltStrength < 0.0f)
        joltStrength = 0.0f;

    // 4b. the lobby TVs keep cutting from their error screen to a red "PATIENT 7 IS AWAKE"
    tvGlitchTimer -= dt;
    if (tvGlitchTimer <= 0.0f)
    {
        tvHorrorShown = !tvHorrorShown;
        tvGlitchTimer = tvHorrorShown ? randomRange(TV_HORROR_MIN, TV_HORROR_MAX) : randomRange(TV_NORMAL_MIN, TV_NORMAL_MAX);
    }
    scenes[0].objects[TV_ERROR_SCREEN].visible = !tvHorrorShown;
    scenes[0].objects[TV_HORROR_SCREEN].visible = tvHorrorShown;

    // 5. objects move back and forth around their starting transform
    for (int i = 0; i < (int)horrorObjects.size(); i++)
    {
        HorrorObject& h = horrorObjects[i];
        if (!h.valid)
            continue;
        SceneObject& o = scenes[h.scene].objects[h.index];
        bool busy = false;   // its own interaction is playing (e.g. the plant): that animation wins
        for (const Interactable& it : scenes[h.scene].interactables)
            if (it.active && it.objectIndex == h.index)
                busy = true;
        if (busy)
            continue;
        float wave = sin(h.speed * horrorTime);   // -1..1, starts at 0 so nothing jumps

        // it turns around where the wave peaks (phase = 90, 270, ... degrees): a squeak or creak as it sets off again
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

// Camera shake: a small offset applied on top of the view matrix (identity when horror is off).
// Use it as: view = horrorShake() * view;
glm::mat4 horrorShake()
{
    if (!horrorOn)
        return glm::mat4(1.0f);

    // constant shake: two fast waves added together look less regular than one
    float x = SHAKE_X1 * sin(horrorTime * SHAKE_X1_SPEED) + SHAKE_X2 * sin(horrorTime * SHAKE_X2_SPEED);
    float y = SHAKE_Y * sin(horrorTime * SHAKE_Y_SPEED + 1.0f);
    // the jolt adds a much bigger shake while it lasts
    x += joltStrength * JOLT_X * sin(horrorTime * JOLT_X_SPEED);
    y += joltStrength * JOLT_Y * sin(horrorTime * JOLT_Y_SPEED);
    // nervous breathing: a slow rise and fall with a slight sway
    y += NERVOUS_BREATH * sin(horrorTime * TWO_PI / NERVOUS_BREATH_PERIOD);
    x += NERVOUS_SWAY * sin(horrorTime * TWO_PI / NERVOUS_SWAY_PERIOD);

    return glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
}
