#pragma once

#include <cmath>
#include <iostream>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "scene.h"
#include "lights.h"

// Shadows for the spotlight (shadow mapping, LearnOpenGL "Advanced Lighting -> Shadows").
// Pass 1: draw the scene from the lamp into a depth texture (the "shadow map"):
//         for every direction it stores how far the closest surface is.
// Pass 2: the normal drawing. lighting.frag checks if something closer to the lamp
//         blocks each pixel; if so, that pixel gets no spotlight.

const int SHADOW_SIZE = 2048;   // shadow map width and height in pixels (bigger = sharper shadows)
const int SHADOW_UNIT = 10;     // texture unit for the shadow map. mesh.h uses units 0, 1, 2... for
                                // each model's own textures, so a high unit is never overwritten

unsigned int shadowFBO = 0;     // framebuffer we draw into during pass 1
unsigned int shadowMap = 0;     // its depth texture
bool shadowsOn = true;          // toggled with the O key

// Create the depth texture and the framebuffer. Call once, before the main loop.
void initShadowMap()
{
    glGenTextures(1, &shadowMap);
    glBindTexture(GL_TEXTURE_2D, shadowMap);
    // only depth values, no color
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_SIZE, SHADOW_SIZE, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // outside the lamp's view, read depth 1.0 (as far as possible), so nothing there is in shadow
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glGenFramebuffers(1, &shadowFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap, 0);
    // this framebuffer has no color image, so tell OpenGL not to draw or read colors
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "ERROR: shadow framebuffer is not complete" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// The lamp's "camera": projection * view, as if the spotlight were a camera looking along its beam.
glm::mat4 spotLightSpace(const Scene& sc)
{
    glm::vec3 pos = sc.spotLightPosition;
    glm::vec3 dir = glm::normalize(sc.spotLightDirection + spotDirOffset);  // same direction setLights uses

    // lookAt breaks if "up" points the same way as the view direction. Our lamp points straight down,
    // so then use the z axis as "up" instead.
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    if (std::abs(dir.y) > 0.99f)
        up = glm::vec3(0.0f, 0.0f, 1.0f);

    // 60 degrees: a bit wider than the spotlight's outer cone (2 x 28 = 56 degrees)
    glm::mat4 projection = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 8.0f);
    glm::mat4 view = glm::lookAt(pos, pos + dir, up);
    return projection * view;
}

// Start pass 1: draw into the shadow map instead of the window.
void beginShadowPass(Shader& shadowShader, const glm::mat4& lightSpace)
{
    glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    shadowShader.use();
    shadowShader.setMat4("lightSpaceMatrix", lightSpace);
}

// End pass 1: draw to the window again, at the window's size.
void endShadowPass(int windowWidth, int windowHeight)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowWidth, windowHeight);
}

// Give the lighting shader the shadow map and the lamp's matrix (call after setLights).
void useShadowMap(Shader& s, const glm::mat4& lightSpace)
{
    glActiveTexture(GL_TEXTURE0 + SHADOW_UNIT);
    glBindTexture(GL_TEXTURE_2D, shadowMap);
    glActiveTexture(GL_TEXTURE0);
    s.setInt("shadowMap", SHADOW_UNIT);
    s.setMat4("lightSpaceMatrix", lightSpace);
    s.setInt("shadowsOn", shadowsOn ? 1 : 0);
}
