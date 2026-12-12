#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "model.h"
#include "shader.h"
#include "scene.h"
#include "collision.h"
#include "config.h"
#include "sound.h"

struct Player
{
    glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f);
    float yaw = -90.0f;
    float pitch = 0.0f;
    float speed = PLAYER_SPEED;

    Model* model = nullptr;
    bool thirdPerson = false;
};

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

float bodyTime = 0.0f;
float walkPhase = 0.0f;
float walkBlend = 0.0f;

void updateBodyMotion(bool moving, float dt)
{
    bodyTime += dt;
    if (moving)
    {
        float before = walkPhase;
        walkPhase += dt * STEPS_PER_SECOND * TWO_PI;
        if (floor(walkPhase / (TWO_PI * 0.5f)) != floor(before / (TWO_PI * 0.5f)))
            playFootstep();
    }

    float target = moving ? 1.0f : 0.0f;
    float k = WALK_BLEND_SPEED * dt;
    if (k > 1.0f)
        k = 1.0f;
    walkBlend += (target - walkBlend) * k;
}

void move_player(Player& p, int fwd, int side, float dt, const CollisionGrid& grid)
{
    updateBodyMotion(fwd != 0 || side != 0, dt);

    glm::vec3 f = flatForward(p);
    glm::vec3 Right = glm::normalize(glm::cross(f, glm::vec3(0.0f, 1.0f, 0.0f)));

    glm::vec3 dir = f * (float)fwd + Right * (float)side;
    if (glm::length(dir) == 0.0f)
        return;
    glm::vec3 step = glm::normalize(dir) * p.speed * dt;

    bool stuck = playerCollides(grid, p.position.x, p.position.z);

    if (stuck || !playerCollides(grid, p.position.x + step.x, p.position.z))
        p.position.x += step.x;
    if (stuck || !playerCollides(grid, p.position.x, p.position.z + step.z))
        p.position.z += step.z;
}

void TurnPlayer(Player& p, int yawDir, int pitch_dir, float dt)
{
    p.yaw += yawDir * TurnSpeed * dt;
    p.pitch += pitch_dir * TurnSpeed * dt;

    float lo = FP_MIN_PITCH, hi = FP_MAX_PITCH;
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

const CollisionGrid* cameraGrid = nullptr;

bool cameraBlocked(glm::vec3 pt, const Scene& sc)
{
    if (!insideScene(pt, sc) || pt.y > CAM_MAX_Y || pt.y < CAM_MIN_Y)
        return true;

    if (cameraGrid == nullptr || pt.y > BODY_TOP)
        return false;

    int col0 = cellCol(*cameraGrid, pt.x - CAM_RADIUS), col1 = cellCol(*cameraGrid, pt.x + CAM_RADIUS);
    int row0 = cellRow(*cameraGrid, pt.z - CAM_RADIUS), row1 = cellRow(*cameraGrid, pt.z + CAM_RADIUS);
    for (int row = row0; row <= row1; row++)
        for (int col = col0; col <= col1; col++)
            if (isCellBlocked(*cameraGrid, col, row))
                return true;
    return false;
}

float camSide = SHOULDER_SIDE;
float camDist = SHOULDER_DIST;
bool camReady = false;

glm::vec3 cameraRight(const Player& p)
{
    return glm::normalize(glm::cross(flatForward(p), glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::vec3 shoulderHead(const Player& p)
{
    return p.position + glm::vec3(0.0f, SHOULDER_Y, 0.0f);
}

float wantedSide(const Player& p, const Scene& sc)
{
    glm::vec3 head = shoulderHead(p);
    glm::vec3 rgt = cameraRight(p);
    if (!cameraBlocked(head + rgt * SHOULDER_SIDE, sc))
        return SHOULDER_SIDE;
    if (!cameraBlocked(head - rgt * SHOULDER_SIDE, sc))
        return -SHOULDER_SIDE;
    return 0.0f;
}

float wantedDist(const Player& p, const Scene& sc, glm::vec3 pivot)
{
    glm::vec3 back = -LookDir(p);
    float d = 0.0f;
    while (d + CAM_STEP <= SHOULDER_DIST && !cameraBlocked(pivot + back * (d + CAM_STEP), sc))
        d += CAM_STEP;

    if (d < SHOULDER_DIST)
        d -= CAM_GAP;
    if (d < SHOULDER_MIN_DIST)
        d = SHOULDER_MIN_DIST;
    return d;
}

float glide(float value, float target, float speed, float dt)
{
    float k = speed * dt;
    if (k > 1.0f)
        k = 1.0f;
    return value + (target - value) * k;
}

void updateThirdPersonCam(const Player& p, const Scene& sc, float dt)
{
    if (!p.thirdPerson)
    {
        camReady = false;
        return;
    }

    float side = wantedSide(p, sc);
    if (camReady)
        camSide = glide(camSide, side, GLIDE_SIDE, dt);
    else
        camSide = side;

    glm::vec3 pivot = shoulderHead(p) + cameraRight(p) * camSide;
    float dist = wantedDist(p, sc, pivot);
    if (!camReady)
        camDist = dist;
    else if (dist < camDist)
        camDist = glide(camDist, dist, GLIDE_IN, dt);
    else
        camDist = glide(camDist, dist, GLIDE_OUT, dt);

    camReady = true;
}

glm::vec3 shoulderCam(const Player& p, const Scene& sc)
{
    glm::vec3 pivot = shoulderHead(p) + cameraRight(p) * camSide;
    return pivot - LookDir(p) * camDist;
}

glm::vec3 thirdPersonCam(const Player& p, const Scene& sc)
{
    if (NEW_THIRD_PERSON)
        return shoulderCam(p, sc);

    glm::vec3 fwd = flatForward(p);
    glm::vec3 rgt = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f)));

    float side = TP_SIDE;
    if (!insideScene(p.position + rgt * side, sc))
        side = -TP_SIDE;

    float b = tpDist;
    glm::vec3 cam = p.position - fwd * b + rgt * side;
    while (!insideScene(cam, sc) && b > min_behind) {
        b -= TP_PULL_STEP;
        cam = p.position - fwd * b + rgt * (side * b / tpDist);
    }

    float half = FOV_deg / 2.0f;
    float y_waist = waistY - b * tan(glm::radians(p.pitch - half));
    float yHead = headY + TP_HEAD_MARGIN - b * tan(glm::radians(p.pitch + half));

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

    float breathe = BREATH_HEIGHT * sin(bodyTime * TWO_PI / BREATH_PERIOD) * (1.0f - walkBlend);
    float step = STEP_BOB * fabs(sin(walkPhase)) * walkBlend;
    float sway = STEP_SWAY * sin(walkPhase) * walkBlend;
    float lean = STEP_LEAN * sin(walkPhase) * walkBlend;

    glm::vec3 right = glm::normalize(glm::cross(flatForward(p), glm::vec3(0.0f, 1.0f, 0.0f)));
    glm::vec3 offset = glm::vec3(0.0f, breathe + step, 0.0f) + right * sway;

    glm::mat4 M = glm::mat4(1.0f);
    M = glm::translate(M, p.position + offset);
    M = glm::rotate(M, glm::radians(90.0f - p.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
    M = glm::rotate(M, glm::radians(lean), glm::vec3(0.0f, 0.0f, 1.0f));
    M = glm::scale(M, glm::vec3(PLAYER_SCALE));
    sh.setMat4("model", M);
    p.model->Draw(sh);
}
