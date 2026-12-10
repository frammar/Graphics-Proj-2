#pragma once

// Sound effects with miniaudio (include/miniaudio.h, one open-source header, public domain / MIT-0).
// Same idea as the Audio chapter of LearnOpenGL's Breakout, which used irrKlang: irrKlang can no
// longer be downloaded, and miniaudio does the same job (several sounds at once, .wav/.mp3/.flac).
// A missing file is silently skipped, so the game runs before the sound files are added.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#undef APIENTRY                    // glad/GLFW define it too; windows.h (inside miniaudio) defines the same thing
#define MINIAUDIO_IMPLEMENTATION   // the library's code is compiled here, once (main.cpp is the only .cpp)
#include "miniaudio.h"

ma_engine soundEngine;             // plays every sound, mixing them together
bool soundReady = false;
bool soundTried = false;

// Plays a sound file once, on top of anything already playing.
void playSound(const char* file)
{
    if (!soundTried)
    {
        soundTried = true;                                         // starts the first time a sound plays
        soundReady = ma_engine_init(NULL, &soundEngine) == MA_SUCCESS;   // false: no audio device, stay silent
    }
    if (soundReady && file != nullptr)
        ma_engine_play_sound(&soundEngine, file, NULL);
}
