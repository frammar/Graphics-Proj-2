#pragma once

// The four on-screen view buttons (Top, Front, Side, Perspective), drawn on top of the game
// as textured squares, like the 2D sprites in LearnOpenGL's Breakout chapter.
// They use an orthographic projection in pixels: glm::ortho(0, width, 0, height) makes
// (0, 0) the bottom-left corner of the window and (width, height) the top-right one.
// The button of the view that is on is drawn red.

#include <string>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "model.h"        // TextureFromFile, stb_image
#include "views.h"

struct Button
{
    const char* file;             // picture in textures/ui
    ViewMode mode;                // the view it turns on
    unsigned int texture = 0;
    int width = 0, height = 0;    // picture size in pixels (keeps its shape on screen)
};

Button buttons[4] = {
    { "btn_top.png",   VIEW_TOP },
    { "btn_front.png", VIEW_FRONT },
    { "btn_side.png",  VIEW_SIDE },
    { "btn_persp.png", VIEW_PERSP }
};

unsigned int buttonVAO = 0, buttonVBO = 0;
Shader* uiShader = nullptr;

// Call once, after the OpenGL context exists.
void initButtons()
{
    uiShader = new Shader("shaders/ui.vert", "shaders/ui.frag");

    // a 1 x 1 square: x, y (position, bottom-left at 0,0) and u, v (texture; v = 0 is the top row of the picture)
    float quad[] = {
        0.0f, 0.0f,  0.0f, 1.0f,
        1.0f, 0.0f,  1.0f, 1.0f,
        1.0f, 1.0f,  1.0f, 0.0f,
        0.0f, 0.0f,  0.0f, 1.0f,
        1.0f, 1.0f,  1.0f, 0.0f,
        0.0f, 1.0f,  0.0f, 0.0f
    };
    glGenVertexArrays(1, &buttonVAO);
    glGenBuffers(1, &buttonVBO);
    glBindVertexArray(buttonVAO);
    glBindBuffer(GL_ARRAY_BUFFER, buttonVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glBindVertexArray(0);

    for (int i = 0; i < 4; i++)
    {
        int channels;
        stbi_info((std::string("textures/ui/") + buttons[i].file).c_str(), &buttons[i].width, &buttons[i].height, &channels);
        buttons[i].texture = TextureFromFile(buttons[i].file, "textures/ui");
    }
}

// Call every frame after the scene is drawn, so the buttons are on top.
// The buttons sit in a row in the top-left corner.
void drawButtons(int screenW, int screenH)
{
    if (screenW == 0 || screenH == 0)
        return;

    float h = screenH * 0.07f;    // button height: 7% of the window
    float gap = h * 0.2f;         // space between buttons and around the row

    glDisable(GL_DEPTH_TEST);     // always in front of the 3D scene
    glEnable(GL_BLEND);           // the dark background is a little see-through
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    uiShader->use();
    uiShader->setMat4("projection", glm::ortho(0.0f, (float)screenW, 0.0f, (float)screenH));
    uiShader->setInt("image", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(buttonVAO);

    float x = gap;
    for (int i = 0; i < 4; i++)
    {
        float w = h * ((float)buttons[i].width / buttons[i].height);
        uiShader->setVec2("offset", x, screenH - gap - h);
        uiShader->setVec2("size", w, h);
        uiShader->setInt("isActive", buttons[i].mode == viewMode);
        glBindTexture(GL_TEXTURE_2D, buttons[i].texture);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        x += w + gap;
    }

    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}
