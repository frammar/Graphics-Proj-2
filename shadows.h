#pragma once

#include <cmath>
#include <iostream>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "scene.h"
#include "lights.h"
#include "config.h"

// shadow mapping from LearnOpenGL (Advanced Lighting -> Shadows)
unsigned int shadowFBO = 0;
unsigned int shadowMap = 0;
bool shadowsOn = START_SHADOWS_ON;

void initShadowMap()
{
    glGenTextures(1, &shadowMap);
    glBindTexture(GL_TEXTURE_2D, shadowMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_SIZE, SHADOW_SIZE, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // outside the lamp's view counts as lit
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glGenFramebuffers(1, &shadowFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap, 0);
    // depth only, no color
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "ERROR: shadow framebuffer is not complete" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

glm::mat4 spotLightSpace(const Scene& sc)
{
    glm::vec3 pos = sc.spotLightPosition;
    glm::vec3 dir = glm::normalize(sc.spotLightDirection + spotDirOffset);   // same direction as in setLights

    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    // lookAt breaks if up is parallel to dir, and the lamp points straight down
    if (std::abs(dir.y) > 0.99f)
        up = glm::vec3(0.0f, 0.0f, 1.0f);

    glm::mat4 projection = glm::perspective(glm::radians(SHADOW_FOV_DEG), 1.0f, SHADOW_NEAR, SHADOW_FAR);
    glm::mat4 view = glm::lookAt(pos, pos + dir, up);
    return projection * view;
}

void beginShadowPass(Shader& shadowShader, const glm::mat4& lightSpace)
{
    glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    shadowShader.use();
    shadowShader.setMat4("lightSpaceMatrix", lightSpace);
}

void endShadowPass(int windowWidth, int windowHeight)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowWidth, windowHeight);
}

void useShadowMap(Shader& s, const glm::mat4& lightSpace)
{
    glActiveTexture(GL_TEXTURE0 + SHADOW_UNIT);
    glBindTexture(GL_TEXTURE_2D, shadowMap);
    glActiveTexture(GL_TEXTURE0);
    s.setInt("shadowMap", SHADOW_UNIT);
    s.setMat4("lightSpaceMatrix", lightSpace);
    s.setInt("shadowsOn", shadowsOn ? 1 : 0);
    s.setFloat("shadowBias", SHADOW_BIAS);
    s.setFloat("shadowMinBias", SHADOW_MIN_BIAS);
}
