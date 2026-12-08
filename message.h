#pragma once

// On-screen messages, e.g. "It's locked. I need a key." when the player tries a locked door.
// A message is a picture drawn on top of the game for a few seconds, then it fades out.
// Same idea as the 2D sprites in LearnOpenGL's Breakout chapter: a textured square drawn
// straight in screen coordinates (-1..1), with blending so its see-through edges mix with the game.

#include <glad/glad.h>
#include <glm/glm.hpp>
#include "shader.h"
#include "model.h"        // TextureFromFile, stb_image

struct Message
{
    unsigned int texture = 0;
    int width = 0, height = 0;    // picture size in pixels (keeps its shape on screen)
};

Message msgLocked;                // "It's locked. I need a key."
Message msgKeyPicked;             // "Picked up surgery room key."
Message msgKeyUsed;               // "Surgery room key was used."

Message* shownMessage = nullptr;  // message on screen right now (nullptr = none)
float messageTimer = 0.0f;        // seconds it stays on screen
const float MESSAGE_TIME = 2.5f;  // how long a message stays (fades out during the last 0.5 s)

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
}

void showMessage(Message& m)
{
    shownMessage = &m;
    messageTimer = MESSAGE_TIME;
}

// Call every frame after the scene is drawn, so the message is on top.
void drawMessage(float dt, int screenW, int screenH)
{
    if (shownMessage == nullptr || screenH == 0)
        return;
    messageTimer -= dt;
    if (messageTimer <= 0.0f)
    {
        shownMessage = nullptr;
        return;
    }

    float alpha = 1.0f;
    if (messageTimer < 0.5f)
        alpha = messageTimer / 0.5f;

    // same height for every message (8% of the screen), so the letters match; the width keeps the picture's shape
    float h = 0.16f;
    float w = h * ((float)shownMessage->width / shownMessage->height) * ((float)screenH / screenW);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    messageShader->use();
    messageShader->setVec2("offset", -w / 2.0f, -0.85f);
    messageShader->setVec2("size", w, h);
    messageShader->setFloat("alpha", alpha);
    messageShader->setInt("image", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, shownMessage->texture);
    glBindVertexArray(messageVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}
