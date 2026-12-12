#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include "shader.h"
#include "model.h"
#include "config.h"

struct Message
{
    unsigned int texture = 0;
    int width = 0, height = 0;
};

Message msgLocked;
Message msgKeyPicked;
Message msgKeyUsed;
Message msgNeedLight;
Message msgGameOver;
float gameOverTime = -1.0f;   // -1 = still playing
Message msgTvHint;
Message msgPrompt;

Message* shownMessage = nullptr;
float messageTimer = 0.0f;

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

void initMessages()
{
    messageShader = new Shader("shaders/message.vert", "shaders/message.frag");

    // x, y, u, v (v = 0 is the top of the picture)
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

float promptAlpha = 0.0f;
void drawPrompt(bool canInteract, float dt, int screenW, int screenH)
{
    promptAlpha += (canInteract ? dt : -dt) / PROMPT_FADE;
    promptAlpha = glm::clamp(promptAlpha, 0.0f, 1.0f);
    if (promptAlpha <= 0.0f || screenH == 0)
        return;
    drawImage(msgPrompt, promptAlpha, PROMPT_Y, PROMPT_H, screenW, screenH);
}

// call after the scene so it's on top
void drawMessage(float dt, int screenW, int screenH)
{
    if (gameOverTime >= 0.0f && screenH > 0)
    {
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

    // same height for all of them so the letters match
    drawImage(*shownMessage, alpha, MESSAGE_Y, MESSAGE_H, screenW, screenH);
}
