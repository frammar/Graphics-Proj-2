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
    float angle = glm::radians(p.yaw);

    return glm::normalize(glm::vec3(cos(angle), 0.0f, sin(angle)));
}

glm::vec3 LookDir(const Player& p)
{
    glm::vec3 direction;

    direction.x = cos(glm::radians(p.yaw)) * cos(glm::radians(p.pitch));
    direction.y = sin(glm::radians(p.pitch));
    direction.z = sin(glm::radians(p.yaw)) * cos(glm::radians(p.pitch));
    return glm::normalize(direction);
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
        float oldPhase = walkPhase;
        walkPhase += dt * STEPS_PER_SECOND * TWO_PI;

        if (floor(walkPhase / (TWO_PI * 0.5f)) != floor(oldPhase / (TWO_PI * 0.5f)))
            playFootstep();
    }

    float target;
    if (moving)
        target = 1.0f;
    else
        target = 0.0f;


    float amount = WALK_BLEND_SPEED * dt;
    if (amount > 1.0f)
        amount = 1.0f;
    walkBlend += (target - walkBlend) * amount;
}

void move_player(Player& p, int fwd, int side, float dt, const CollisionGrid& grid)
{
    updateBodyMotion(fwd != 0 || side != 0, dt);


    glm::vec3 forward = flatForward(p);
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

    glm::vec3 direction = forward * (float)fwd + right * (float)side;
    if (glm::length(direction) == 0.0f)
        return;

    glm::vec3 move = glm::normalize(direction) * p.speed * dt;

    bool stuck = playerCollides(grid, p.position.x, p.position.z);


    if (stuck || !playerCollides(grid, p.position.x + move.x, p.position.z)){
        p.position.x += move.x;
    }

    if (stuck || !playerCollides(grid, p.position.x, p.position.z + move.z)){
        p.position.z += move.z;
    }
}


void TurnPlayer(Player& p, int yawDir, int pitchDir, float dt)
{
    p.yaw += yawDir * TurnSpeed * dt;
    p.pitch += pitchDir * TurnSpeed * dt;


    float minPitch = FP_MIN_PITCH, maxPitch = FP_MAX_PITCH;
    if (p.thirdPerson) {
        minPitch = tp_min_pitch;
        maxPitch = TP_MAX_PITCH;
    }

    if (p.pitch > maxPitch) p.pitch = maxPitch;
    if (p.pitch < minPitch) p.pitch = minPitch;
}

void keepInside(Player& p, const Scene& scene)
{
    if (p.position.x < scene.minX) p.position.x = scene.minX;
    if (p.position.x > scene.maxX) p.position.x = scene.maxX;

    if (p.position.z < scene.minZ) p.position.z = scene.minZ;
    if (p.position.z > scene.maxZ) p.position.z = scene.maxZ;
}


bool insideScene(glm::vec3 point, const Scene& scene)
{
    return point.x >= scene.minX && point.x <= scene.maxX && point.z >= scene.minZ && point.z <= scene.maxZ;
}

const CollisionGrid* cameraGrid = nullptr;

bool cameraBlocked(glm::vec3 point, const Scene& scene)
{
    if (!insideScene(point, scene) || point.y > CAM_MAX_Y || point.y < CAM_MIN_Y)
        return true;


    if (cameraGrid == nullptr || point.y > BODY_TOP)
        return false;

    int col0 = cellCol(*cameraGrid, point.x - CAM_RADIUS), col1 = cellCol(*cameraGrid, point.x + CAM_RADIUS);
    int row0 = cellRow(*cameraGrid, point.z - CAM_RADIUS), row1 = cellRow(*cameraGrid, point.z + CAM_RADIUS);

    for (int row = row0; row <= row1; row++){
        for (int col = col0; col <= col1; col++){

            if (isCellBlocked(*cameraGrid, col, row))
                return true;
        }
    }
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


float wantedSide(const Player& p, const Scene& scene)
{
    glm::vec3 headPos = shoulderHead(p);
    glm::vec3 right = cameraRight(p);

    if (!cameraBlocked(headPos + right * SHOULDER_SIDE, scene))
        return SHOULDER_SIDE;

    if (!cameraBlocked(headPos - right * SHOULDER_SIDE, scene))
        return -SHOULDER_SIDE;
    return 0.0f;
}

float wantedDist(const Player& p, const Scene& scene, glm::vec3 pivot)
{
    glm::vec3 backward = -LookDir(p);
    float dist = 0.0f;


    while (dist + CAM_STEP <= SHOULDER_DIST && !cameraBlocked(pivot + backward * (dist + CAM_STEP), scene)){
        dist += CAM_STEP;
    }

    if (dist < SHOULDER_DIST)
        dist -= CAM_GAP;
    if (dist < SHOULDER_MIN_DIST)
        dist = SHOULDER_MIN_DIST;

    return dist;
}


float glide(float value, float target, float speed, float dt)
{
    float amount = speed * dt;
    if (amount > 1.0f)
        amount = 1.0f;

    return value + (target - value) * amount;
}

void updateThirdPersonCam(const Player& p, const Scene& scene, float dt)
{
    if (!p.thirdPerson)
    {
        camReady = false;
        return;
    }


    float newSide = wantedSide(p, scene);
    if (camReady)
        camSide = glide(camSide, newSide, GLIDE_SIDE, dt);
    else
        camSide = newSide;

    glm::vec3 pivot = shoulderHead(p) + cameraRight(p) * camSide;

    float newDist = wantedDist(p, scene, pivot);
    if (!camReady)
        camDist = newDist;
    else if (newDist < camDist)
        camDist = glide(camDist, newDist, GLIDE_IN, dt);
    else
        camDist = glide(camDist, newDist, GLIDE_OUT, dt);


    camReady = true;
}

glm::vec3 shoulderCam(const Player& p, const Scene& scene)
{
    glm::vec3 pivot = shoulderHead(p) + cameraRight(p) * camSide;

    return pivot - LookDir(p) * camDist;
}


glm::vec3 thirdPersonCam(const Player& p, const Scene& scene)
{
    if (NEW_THIRD_PERSON)
        return shoulderCam(p, scene);


    glm::vec3 forward = flatForward(p);
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

    float side = TP_SIDE;
    if (!insideScene(p.position + right * side, scene))
        side = -TP_SIDE;

    float behind = tpDist;
    glm::vec3 camPos = p.position - forward * behind + right * side;


    while (!insideScene(camPos, scene) && behind > min_behind) {
        behind -= TP_PULL_STEP;

        camPos = p.position - forward * behind + right * (side * behind / tpDist);
    }

    float halfFov = FOV_deg / 2.0f;
    float waistHeight = waistY - behind * tan(glm::radians(p.pitch - halfFov));
    float headHeight = headY + TP_HEAD_MARGIN - behind * tan(glm::radians(p.pitch + halfFov));

    if (waistHeight > headHeight)
        camPos.y = p.position.y + waistHeight;
    else
        camPos.y = p.position.y + headHeight;


    return camPos;
}

glm::mat4 PlayerView(const Player& p, const Scene& scene)
{
    glm::vec3 camPos;

    if (p.thirdPerson)
        camPos = thirdPersonCam(p, scene);
    else
        camPos = eye_pos(p);

    return glm::lookAt(camPos, camPos + LookDir(p), glm::vec3(0.0f, 1.0f, 0.0f));
}


void drawPlayer(Player& p, Shader& shader)
{
    if (p.model == nullptr) return;

    float breathe = BREATH_HEIGHT * sin(bodyTime * TWO_PI / BREATH_PERIOD) * (1.0f - walkBlend);
    float bob = STEP_BOB * fabs(sin(walkPhase)) * walkBlend;

    float sway = STEP_SWAY * sin(walkPhase) * walkBlend;
    float lean = STEP_LEAN * sin(walkPhase) * walkBlend;


    glm::vec3 right = glm::normalize(glm::cross(flatForward(p), glm::vec3(0.0f, 1.0f, 0.0f)));
    glm::vec3 offset = glm::vec3(0.0f, breathe + bob, 0.0f) + right * sway;

    glm::mat4 modelMat = glm::mat4(1.0f);

    modelMat = glm::translate(modelMat, p.position + offset);
    modelMat = glm::rotate(modelMat, glm::radians(90.0f - p.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
    modelMat = glm::rotate(modelMat, glm::radians(lean), glm::vec3(0.0f, 0.0f, 1.0f));
    modelMat = glm::scale(modelMat, glm::vec3(PLAYER_SCALE));


    shader.setMat4("model", modelMat);
    p.model->Draw(shader);
}
