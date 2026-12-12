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
void loadPicture(Button& button)
{
    int channels;

    stbi_info((std::string("textures/ui/") + button.file).c_str(), &button.width, &button.height, &channels);
    button.texture = TextureFromFile(button.file, "textures/ui");
}


void initButtons()
{
    uiShader = new Shader("shaders/ui.vert", "shaders/ui.frag");

    float square[] = {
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
    glBufferData(GL_ARRAY_BUFFER, sizeof(square), square, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glBindVertexArray(0);


    loadPicture(controlsButton);
    loadPicture(controlsList);
}

// One picture: bottom-left corner at (x, y) and size w x h, in pixels. active = drawn red.
void drawPicture(const Button& pic, float x, float y, float w, float h, bool active)
{
    uiShader->setVec2("offset", x, y);
    uiShader->setVec2("size", w, h);
    uiShader->setInt("isActive", active);

    glBindTexture(GL_TEXTURE_2D, pic.texture);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}


// Call every frame after the scene is drawn, so the button and list are on top.
void drawButtons(int screenW, int screenH)
{
    if (screenW == 0 || screenH == 0)
        return;

    float buttonH = screenH * BUTTON_HEIGHT;   // button height: part of the window
    float space = buttonH * BUTTON_GAP;          // space around the button and the list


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
    float buttonW = buttonH * ((float)controlsButton.width / controlsButton.height);
    float buttonY = screenH - space - buttonH;

    drawPicture(controlsButton, screenW - space - buttonW, buttonY, buttonW, buttonH, showControls);

    if (showControls)
    {
        float listH = screenH * CONTROLS_HEIGHT;
        float listW = listH * ((float)controlsList.width / controlsList.height);

        drawPicture(controlsList, screenW - space - listW, buttonY - space - listH, listW, listH, false);
    }


    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}
