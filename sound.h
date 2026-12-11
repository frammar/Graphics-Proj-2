#pragma once

// Sounds, using miniaudio (include/miniaudio.h, a single free header file).
// LearnOpenGL's Breakout game uses irrKlang for its audio chapter, but irrKlang can't be downloaded
// anymore, so we used miniaudio instead. It works the same way: start an engine, then play files,
// and it can play many sounds at the same time.
// If a sound file is missing it just doesn't play, the game still runs.
#include <cstdlib>
// these 3 lines stop windows.h (which miniaudio includes) from clashing with GLFW and glm
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#undef APIENTRY
#define MINIAUDIO_IMPLEMENTATION   // put miniaudio's code in here (only once, main.cpp is our only .cpp)
#include "miniaudio.h"
#include "config.h"

ma_engine soundEngine;
bool soundReady = false;   // false if there's no sound device, then we just stay quiet
bool soundTried = false;

// starts the sound engine the first time we need it
bool soundStart()
{
    if (!soundTried)
    {
        soundTried = true;
        soundReady = ma_engine_init(NULL, &soundEngine) == MA_SUCCESS;
        if (soundReady)
            ma_engine_set_volume(&soundEngine, SOUND_VOLUME);
    }
    return soundReady;
}

// plays a sound once (it can overlap with other sounds)
void playSound(const char* file)
{
    if (soundStart() && file != nullptr)
        ma_engine_play_sound(&soundEngine, file, NULL);
}

// plays a random footstep, but never the same one twice in a row
int lastFootstep = 0;
void playFootstep()
{
    lastFootstep = (lastFootstep + 1 + rand() % 3) % 4;
    playSound(SOUND_FOOTSTEPS[lastFootstep]);
}

// a sound that keeps repeating in the background (ambience, the horror creaking, game over)
struct LoopSound
{
    const char* file;
    ma_sound sound;
    bool ready = false;
    bool tried = false;
};

LoopSound ambience[2] = { { SOUND_AMBIENCE[0] }, { SOUND_AMBIENCE[1] } };   // lobby, surgery
LoopSound horrorLoop = { SOUND_HORROR_LOOP };
LoopSound gameOverLoop = { SOUND_GAMEOVER_LOOP };

// turns a looping sound on or off (it loads the file the first time)
void setLoop(LoopSound& loop, bool on)
{
    if (!soundStart())
        return;
    if (!loop.tried)
    {
        loop.tried = true;
        loop.ready = ma_sound_init_from_file(&soundEngine, loop.file, MA_SOUND_FLAG_DECODE, NULL, NULL, &loop.sound) == MA_SUCCESS;
        if (loop.ready)
            ma_sound_set_looping(&loop.sound, MA_TRUE);
    }
    if (!loop.ready)
        return;

    bool playing = ma_sound_is_playing(&loop.sound);
    if (on && !playing)
        ma_sound_start(&loop.sound);
    if (!on && playing)
        ma_sound_stop(&loop.sound);
}

// call every frame: the room's ambience, plus the creaking in horror mode.
// after GAME OVER only the game over sound plays
void updateSoundLoops(int scene, bool horror, bool gameOver)
{
    setLoop(ambience[0], scene == 0 && !gameOver);
    setLoop(ambience[1], scene == 1 && !gameOver);
    setLoop(horrorLoop, horror && !gameOver);
    setLoop(gameOverLoop, gameOver);
}
