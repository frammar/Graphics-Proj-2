#pragma once

// Sound effects with miniaudio (include/miniaudio.h, one open-source header, public domain / MIT-0).
// Same idea as the Audio chapter of LearnOpenGL's Breakout, which used irrKlang: irrKlang can no
// longer be downloaded, and miniaudio does the same job (several sounds at once, .wav/.mp3/.flac).
// A missing file is silently skipped, so the game runs before the sound files are added.
#include <cstdlib>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#undef APIENTRY                    // glad/GLFW define it too; windows.h (inside miniaudio) defines the same thing
#define MINIAUDIO_IMPLEMENTATION   // the library's code is compiled here, once (main.cpp is the only .cpp)
#include "miniaudio.h"
#include "config.h"

ma_engine soundEngine;             // plays every sound, mixing them together
bool soundReady = false;
bool soundTried = false;

// Starts the engine the first time any sound is needed. false: no audio device, stay silent.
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

// Plays a sound file once, on top of anything already playing.
void playSound(const char* file)
{
    if (soundStart() && file != nullptr)
        ma_engine_play_sound(&soundEngine, file, NULL);
}

// One of the footstep sounds, never the same one twice in a row.
void playFootstep()
{
    static int last = 0;
    last = (last + 1 + rand() % 3) % 4;
    playSound(SOUND_FOOTSTEPS[last]);
}

// A sound that repeats in the background (ambience, horror creaks), loaded once and started/stopped.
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

void setLoop(LoopSound& l, bool on)
{
    if (!soundStart())
        return;
    if (!l.tried)
    {
        l.tried = true;
        l.ready = ma_sound_init_from_file(&soundEngine, l.file, MA_SOUND_FLAG_DECODE, NULL, NULL, &l.sound) == MA_SUCCESS;
        if (l.ready)
            ma_sound_set_looping(&l.sound, MA_TRUE);
    }
    if (!l.ready || on == (bool)ma_sound_is_playing(&l.sound))
        return;
    if (on)
        ma_sound_start(&l.sound);
    else
        ma_sound_stop(&l.sound);
}

// Every frame: the current scene's ambience and the creaking while horror is on,
// or only the game over music once the game has ended.
void updateSoundLoops(int scene, bool horror, bool gameOver)
{
    setLoop(ambience[0], scene == 0 && !gameOver);
    setLoop(ambience[1], scene == 1 && !gameOver);
    setLoop(horrorLoop, horror && !gameOver);
    setLoop(gameOverLoop, gameOver);
}
