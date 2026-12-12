#pragma once

// The on-screen controls button and list (C), drawn on top of the game as textured squares,
// like the 2D sprites in LearnOpenGL's Breakout chapter.
// The button is drawn red while the list is open.
// (The views themselves are still switched with 3, 4, 5 and 6, see views.h.)

#include <string>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "model.h"
#include "views.h"
#include "config.h"

struct Button
{
    const char* file;
    unsigned int texture = 0;
    int width = 0, height = 0;
};

// the controls list on the right (C): its button in the top-right corner, and the list under it
bool showControls = START_SHOW_CONTROLS;
Button controlsButton = { "btn_controls.png" };
Button controlsList = { "controls.png" };

unsigned int buttonVAO = 0, buttonVBO = 0;
Shader* uiShader = nullptr;

// Reads a picture's size and loads it as a texture.
void loadPicture(Button& b)
{
    int channels;
    stbi_info((std::string("textures/ui/") + b.file).c_str(), &b.width, &b.height, &channels);
    b.texture = TextureFromFile(b.file, "textures/ui");
}

void initButtons()
{
    uiShader = new Shader("shaders/ui.vert", "shaders/ui.frag");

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

    loadPicture(controlsButton);
    loadPicture(controlsList);
}

// One picture: bottom-left corner at (x, y) and size w x h, in pixels. active = drawn red.
void drawPicture(const Button& b, float x, float y, float w, float h, bool active)
{
    uiShader->setVec2("offset", x, y);
    uiShader->setVec2("size", w, h);
    uiShader->setInt("isActive", active);
    glBindTexture(GL_TEXTURE_2D, b.texture);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

// Call every frame after the scene is drawn, so the button and list are on top.
void drawButtons(int screenW, int screenH)
{
    if (screenW == 0 || screenH == 0)
        return;

    float h = screenH * BUTTON_HEIGHT;   // button height: part of the window
    float gap = h * BUTTON_GAP;          // space around the button and the list

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    uiShader->use();
    uiShader->setMat4("projection", glm::ortho(0.0f, (float)screenW, 0.0f, (float)screenH));
    uiShader->setInt("image", 0);
    uiShader->setVec3("activeColor", BUTTON_ACTIVE_COLOR);
    uiShader->setFloat("activeMix", BUTTON_ACTIVE_MIX);
    uiShader->setFloat("activeAlpha", BUTTON_ACTIVE_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(buttonVAO);

    // top-right: the controls button (red while the list is open), and the list right under it
    float cw = h * ((float)controlsButton.width / controlsButton.height);
    float buttonY = screenH - gap - h;
    drawPicture(controlsButton, screenW - gap - cw, buttonY, cw, h, showControls);
    if (showControls)
    {
        float lh = screenH * CONTROLS_HEIGHT;
        float lw = lh * ((float)controlsList.width / controlsList.height);
        drawPicture(controlsList, screenW - gap - lw, buttonY - gap - lh, lw, lh, false);
    }

    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}
