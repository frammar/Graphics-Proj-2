#pragma once

// miniaudio because irrKlang can't be downloaded anymore
#include <cstdlib>
// stops windows.h from clashing with GLFW and glm
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#undef APIENTRY
#define MINIAUDIO_IMPLEMENTATION   // only once, main.cpp is our only .cpp
#include "miniaudio.h"
#include "config.h"

ma_engine soundEngine;
bool soundReady = false;
bool soundTried = false;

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

void playSound(const char* file)
{
    if (soundStart() && file != nullptr)
        ma_engine_play_sound(&soundEngine, file, NULL);
}

int lastFootstep = 0;
void playFootstep()
{
    // never the same step twice in a row
    lastFootstep = (lastFootstep + 1 + rand() % 3) % 4;
    playSound(SOUND_FOOTSTEPS[lastFootstep]);
}

struct LoopSound
{
    const char* file;
    ma_sound sound;
    bool ready = false;
    bool tried = false;
};

LoopSound ambience[2] = { { SOUND_AMBIENCE[0] }, { SOUND_AMBIENCE[1] } };
LoopSound horrorLoop = { SOUND_HORROR_LOOP };
LoopSound gameOverLoop = { SOUND_GAMEOVER_LOOP };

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

void updateSoundLoops(int scene, bool horror, bool gameOver)
{
    setLoop(ambience[0], scene == 0 && !gameOver);
    setLoop(ambience[1], scene == 1 && !gameOver);
    setLoop(horrorLoop, horror && !gameOver);
    setLoop(gameOverLoop, gameOver);
}
