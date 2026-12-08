#pragma once

// Sound effects using the Windows PlaySound function (winmm library, comes with Windows).
// A missing file is silently skipped, so the game runs before the .wav files are added.
// shortcut: PlaySound plays one sound at a time; switch to irrKlang when the sound bonus needs music and effects together.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#undef APIENTRY                    // glad/GLFW define it too; windows.h defines the same thing
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

void playSound(const char* file)
{
    PlaySoundA(file, NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}
