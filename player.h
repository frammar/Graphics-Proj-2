#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "model.h"
#include "shader.h"
#include "scene.h"
#include "collision.h"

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

const float TurnSpeed = 150.0f;
const float eye_height = 1.6f;
const float PLAYER_SCALE = 1.25f;

const float FOV_deg = 45.0f;
const float tpDist = 0.7f;     // how far behind the player the third-person camera sits (close, over the shoulder)
const float TP_SIDE = 0.2f;    // how far to the side of the player it sits
const float waistY = 1.1f;
const float headY = 1.75f;
const float min_behind = 0.25f;
const float tp_min_pitch = -35.0f, TP_MAX_PITCH = 25.0f;   // low enough to see the floor; lower pushes the camera into the ceiling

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

void move_player(Player& p, int fwd, int side, float dt, const CollisionGrid& grid)
{
    glm::vec3 f = flatForward(p);
    glm::vec3 Right = glm::normalize(glm::cross(f, glm::vec3(0.0f, 1.0f, 0.0f)));

    glm::vec3 dir = f * (float)fwd + Right * (float)side;
    if (glm::length(dir) == 0.0f)
        return;
    glm::vec3 step = glm::normalize(dir) * p.speed * dt;

    // if the player is already inside something (e.g. it started there), let them walk out of it
    bool stuck = playerCollides(grid, p.position.x, p.position.z);

    // move along x and along z separately: when one of them is blocked the other still works,
    // so the player slides along a wall or a table instead of stopping dead
    if (stuck || !playerCollides(grid, p.position.x + step.x, p.position.z))
        p.position.x += step.x;
    if (stuck || !playerCollides(grid, p.position.x, p.position.z + step.z))
        p.position.z += step.z;
}

void TurnPlayer(Player& p, int yawDir, int pitch_dir, float dt)
{
    p.yaw += yawDir * TurnSpeed * dt;
    p.pitch += pitch_dir * TurnSpeed * dt;

    float lo = -89.0f, hi = 89.0f;
    if (p.thirdPerson) {
        lo = tp_min_pitch;
        hi = TP_MAX_PITCH;
    }
    if (p.pitch > hi) p.pitch = hi;
    if (p.pitch < lo) p.pitch = lo;
}

void keepInside(Player& p, const Scene& sc)
{
    if (p.position.x < sc.minX) p.position.x = sc.minX;
    if (p.position.x > sc.maxX) p.position.x = sc.maxX;
    if (p.position.z < sc.minZ) p.position.z = sc.minZ;
    if (p.position.z > sc.maxZ) p.position.z = sc.maxZ;
}

bool insideScene(glm::vec3 pt, const Scene& sc)
{
    return pt.x >= sc.minX && pt.x <= sc.maxX && pt.z >= sc.minZ && pt.z <= sc.maxZ;
}

glm::vec3 thirdPersonCam(const Player& p, const Scene& sc)
{
    glm::vec3 fwd = flatForward(p);
    glm::vec3 rgt = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f)));

    float side = TP_SIDE;
    if (!insideScene(p.position + rgt * side, sc))
        side = -TP_SIDE;

    float b = tpDist;
    glm::vec3 cam = p.position - fwd * b + rgt * side;
    while (!insideScene(cam, sc) && b > min_behind) {
        b -= 0.05f;
        cam = p.position - fwd * b + rgt * (side * b / tpDist);
    }

    float half = FOV_deg / 2.0f;
    float y_waist = waistY - b * tan(glm::radians(p.pitch - half));
    float yHead = headY + 0.1f - b * tan(glm::radians(p.pitch + half));

    if (y_waist > yHead)
        cam.y = p.position.y + y_waist;
    else
        cam.y = p.position.y + yHead;

    return cam;
}

glm::mat4 PlayerView(const Player& p, const Scene& sc)
{
    glm::vec3 from;
    if (p.thirdPerson)
        from = thirdPersonCam(p, sc);
    else
        from = eye_pos(p);

    return glm::lookAt(from, from + LookDir(p), glm::vec3(0.0f, 1.0f, 0.0f));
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
