#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "model.h"
#include "shader.h"
#include "scene.h"

// The character the user walks around with. The camera follows it in
// first-person (camera at the eyes) or third-person (behind the shoulder).
struct Player
{
    glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f);
    float yaw = -90.0f;           // facing direction in degrees (same convention as camera.h)
    float pitch = 0.0f;           // looking up / down
    float speed = 2.5f;           // units per second, multiplied by deltaTime

    Model* model = nullptr;       // the player's 3D model (set once it is loaded)
    bool thirdPerson = false;     // false = first-person, true = third-person
};

const float TurnSpeed = 90.0f;
const float eye_height = 1.6f;
const float PLAYER_SCALE = 1.25f;

glm::vec3 flatForward(const Player& p)
{
    float r = glm::radians(p.yaw);
    return glm::normalize(glm::vec3(cos(r), 0.0f, sin(r)));
}

glm::vec3 LookDir(const Player& pl)
{
    glm::vec3 d;
    d.x = cos(glm::radians(pl.yaw)) * cos(glm::radians(pl.pitch));
    d.y = sin(glm::radians(pl.pitch));
    d.z = sin(glm::radians(pl.yaw)) * cos(glm::radians(pl.pitch));
    return glm::normalize(d);
}

glm::vec3 eye_pos(const Player& p)
{
    return p.position + glm::vec3(0.0f, eye_height, 0.0f);
}

void move_player(Player& p, int fwd, int side, float dt)
{
    glm::vec3 f = flatForward(p);
    glm::vec3 Right = glm::normalize(glm::cross(f, glm::vec3(0.0f, 1.0f, 0.0f)));

    glm::vec3 dir = f * (float)fwd + Right * (float)side;
    if (glm::length(dir) > 0.0f)
        p.position += glm::normalize(dir) * p.speed * dt;
}

void TurnPlayer(Player& p, int yawDir, int pitch_dir, float dt)
{
    p.yaw += yawDir * TurnSpeed * dt;
    p.pitch += pitch_dir * TurnSpeed * dt;

    if (p.pitch > 89.0f) p.pitch = 89.0f;
    if (p.pitch < -89.0f) p.pitch = -89.0f;
}

void keepInside(Player& p, const Scene& sc)
{
    if (p.position.x < sc.minX) p.position.x = sc.minX;
    if (p.position.x > sc.maxX) p.position.x = sc.maxX;
    if (p.position.z < sc.minZ) p.position.z = sc.minZ;
    if (p.position.z > sc.maxZ) p.position.z = sc.maxZ;
}

void drawPlayer(Player& p, Shader& sh)
{
    if (p.model == nullptr) return;

    glm::mat4 M = glm::mat4(1.0f);
    M = glm::translate(M, p.position);
    M = glm::rotate(M, glm::radians(90.0f - p.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
    M = glm::scale(M, glm::vec3(PLAYER_SCALE));
    sh.setMat4("model", M);
    p.model->Draw(sh);
}
