#pragma once

// On-screen messages, e.g. "It's locked. I need a key." when the player tries a locked door.
// A message is a picture drawn on top of the game for a few seconds, then it fades out.
// Same idea as the 2D sprites in LearnOpenGL's Breakout chapter: a textured square drawn
// straight in screen coordinates (-1..1), with blending so its see-through edges mix with the game.

#include <glad/glad.h>
#include <glm/glm.hpp>
#include "shader.h"
#include "model.h"        // TextureFromFile, stb_image
#include "config.h"

struct Message
{
    unsigned int texture = 0;
    int width = 0, height = 0;    // picture size in pixels (keeps its shape on screen)
};

Message msgLocked;                // "It's locked. I need a key."
Message msgKeyPicked;             // "Picked up surgery room key."
Message msgKeyUsed;               // "Surgery room key was used."
Message msgNeedLight;             // "Oh No! I need some light." when the surgery room's power goes out
Message msgGameOver;              // the bloody GAME OVER picture at the end
float gameOverTime = -1.0f;       // seconds since GAME OVER started (-1 = still playing)
Message msgTvHint;                // "What's the TV saying?" (until the player has used the lobby TV)
Message msgPrompt;                // "PRESS E TO INTERACT", shown while the player looks at something they can use

Message* shownMessage = nullptr;  // message on screen right now (nullptr = none)
float messageTimer = 0.0f;        // seconds it stays on screen
// how long a message stays and fades: MESSAGE_TIME, MESSAGE_FADE in config.h

unsigned int messageVAO = 0, messageVBO = 0;
Shader* messageShader = nullptr;

Message loadMessage(const char* file)
{
    Message m;
    int channels;
    stbi_info((std::string("textures/ui/") + file).c_str(), &m.width, &m.height, &channels);
    m.texture = TextureFromFile(file, "textures/ui");
    return m;
}

// Call once, after the OpenGL context exists.
void initMessages()
{
    messageShader = new Shader("shaders/message.vert", "shaders/message.frag");

    // a 1 x 1 square: x, y (position, bottom-left at 0,0) and u, v (texture; v = 0 is the top row of the picture)
    float quad[] = {
        0.0f, 0.0f,  0.0f, 1.0f,
        1.0f, 0.0f,  1.0f, 1.0f,
        1.0f, 1.0f,  1.0f, 0.0f,
        0.0f, 0.0f,  0.0f, 1.0f,
        1.0f, 1.0f,  1.0f, 0.0f,
        0.0f, 1.0f,  0.0f, 0.0f
    };
    glGenVertexArrays(1, &messageVAO);
    glGenBuffers(1, &messageVBO);
    glBindVertexArray(messageVAO);
    glBindBuffer(GL_ARRAY_BUFFER, messageVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glBindVertexArray(0);

    msgLocked = loadMessage("msg_locked.png");
    msgKeyPicked = loadMessage("msg_key_picked.png");
    msgKeyUsed = loadMessage("msg_key_used.png");
    msgNeedLight = loadMessage("msg_need_light.png");
    msgPrompt = loadMessage("prompt_interact.png");
    msgTvHint = loadMessage("msg_tv_hint.png");
    msgGameOver = loadMessage("game_over.png");
}

void showMessage(Message& m)
{
    shownMessage = &m;
    messageTimer = MESSAGE_TIME;
}

// Draws a picture centred across the screen: y = bottom edge and h = height, both in screen units (-1..1).
// The width keeps the picture's shape.
void drawImage(const Message& m, float alpha, float y, float h, int screenW, int screenH)
{
    float w = h * ((float)m.width / m.height) * ((float)screenH / screenW);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    messageShader->use();
    messageShader->setVec2("offset", -w / 2.0f, y);
    messageShader->setVec2("size", w, h);
    messageShader->setFloat("alpha", alpha);
    messageShader->setInt("image", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m.texture);
    glBindVertexArray(messageVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// "PRESS E TO INTERACT": fades in while the player can press E on something, fades out when they can't.
// Sits a little above where the messages appear. Call every frame.
float promptAlpha = 0.0f;
void drawPrompt(bool canInteract, float dt, int screenW, int screenH)
{
    promptAlpha += (canInteract ? dt : -dt) / PROMPT_FADE;
    promptAlpha = glm::clamp(promptAlpha, 0.0f, 1.0f);
    if (promptAlpha <= 0.0f || screenH == 0)
        return;
    drawImage(msgPrompt, promptAlpha, PROMPT_Y, PROMPT_H, screenW, screenH);
}

// Call every frame after the scene is drawn, so the message is on top.
void drawMessage(float dt, int screenW, int screenH)
{
    if (gameOverTime >= 0.0f && screenH > 0)
    {
        // GAME OVER fades in slowly after the zombie shows up. it's big and low on the screen
        // so it doesn't cover the zombie's face
        gameOverTime += dt;
        float alpha = (gameOverTime - GAME_OVER_DELAY) / GAME_OVER_FADE;
        alpha = glm::clamp(alpha, 0.0f, 1.0f);
        if (alpha > 0.0f)
            drawImage(msgGameOver, alpha, GAME_OVER_Y, GAME_OVER_H, screenW, screenH);
    }
    if (shownMessage == nullptr || screenH == 0)
        return;
    messageTimer -= dt;
    if (messageTimer <= 0.0f)
    {
        shownMessage = nullptr;
        return;
    }

    float alpha = 1.0f;
    if (messageTimer < MESSAGE_FADE)
        alpha = messageTimer / MESSAGE_FADE;

    // same height for every message, so the letters match
    drawImage(*shownMessage, alpha, MESSAGE_Y, MESSAGE_H, screenW, screenH);
}
