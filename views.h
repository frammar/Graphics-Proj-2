#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "scene.h"
#include "player.h"
#include "config.h"

glm::mat4 makeModelMat(const SceneObject& obj);

enum ViewMode
{
    VIEW_PERSP,
    VIEW_TOP,
    VIEW_FRONT,
    VIEW_SIDE
};


ViewMode viewMode = VIEW_PERSP;

struct RoomBox
{
    glm::vec3 minCorner = glm::vec3(0.0f);

    glm::vec3 maxCorner = glm::vec3(0.0f);
};


void computeRoomBox(RoomBox& box, const Scene& scene)
{
    bool found = false;

    for (int i = 0; i < (int)scene.objects.size(); i++)
    {
        const SceneObject& obj = scene.objects[i];
        if (obj.model == nullptr)
            continue;


        glm::mat4 modelMat = makeModelMat(obj);

        for (int m = 0; m < (int)obj.model->meshes.size(); m++)
        {
            const Mesh& mesh = obj.model->meshes[m];

            for (int v = 0; v < (int)mesh.vertices.size(); v++)
            {
                glm::vec3 point = glm::vec3(modelMat * glm::vec4(mesh.vertices[v].Position, 1.0f));

                if (!found)
                {
                    box.minCorner = point;
                    box.maxCorner = point;
                    found = true;
                }


                box.minCorner = glm::min(box.minCorner, point);
                box.maxCorner = glm::max(box.maxCorner, point);
            }
        }
    }

    if (!found)
    {
        box.minCorner = glm::vec3(scene.minX, 0.0f, scene.minZ);
        box.maxCorner = glm::vec3(scene.maxX, EMPTY_ROOM_HEIGHT, scene.maxZ);

    }
}


void pressViewButton(ViewMode pressed, Player& player)
{
    if (pressed == VIEW_PERSP)
    {
        if (viewMode == VIEW_PERSP){
            player.thirdPerson = !player.thirdPerson;
        }

        viewMode = VIEW_PERSP;
        return;
    }


    if (pressed == viewMode)
    {
        viewMode = VIEW_PERSP;
        return;
    }

    viewMode = pressed;
}


void viewButtonCamera(const RoomBox& box, float aspect, glm::mat4& view, glm::mat4& projection)
{
    glm::vec3 middle = (box.minCorner + box.maxCorner) * 0.5f;
    glm::vec3 roomSize = box.maxCorner - box.minCorner;
    float tilt = glm::radians(VIEW_TILT);

    glm::vec3 camDir = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 up = glm::vec3(0.0f, 0.0f, -1.0f);

    if (viewMode == VIEW_FRONT)
    {
        camDir = glm::vec3(0.0f, sin(tilt), cos(tilt));
        up = glm::vec3(0.0f, 1.0f, 0.0f);
        middle.z += roomSize.z * VIEW_SHIFT;
    }
    if (viewMode == VIEW_SIDE)
    {
        camDir = glm::vec3(cos(tilt), sin(tilt), 0.0f);
        up = glm::vec3(0.0f, 1.0f, 0.0f);
        middle.x += roomSize.x * VIEW_SHIFT;
    }

    float tanH = tan(glm::radians(VIEW_FOV / 2.0f));
    float tanW = tanH * aspect;
    float dist = 0.0f;

    glm::mat4 facing = glm::lookAt(middle, middle - camDir, up);
    for (int i = 0; i < 8; i++)
    {
        glm::vec3 corner = box.minCorner;
        if (i % 2 == 1) corner.x = box.maxCorner.x;
        if (i % 4 >= 2) corner.y = box.maxCorner.y;
        if (i >= 4) corner.z = box.maxCorner.z;

        glm::vec4 seen = facing * glm::vec4(corner, 1.0f);
        dist = fmax(dist, seen.z + fabs(seen.x) / tanW);
        dist = fmax(dist, seen.z + fabs(seen.y) / tanH);
    }
    dist *= VIEW_MARGIN;


    view = glm::lookAt(middle + camDir * dist, middle, up);
    projection = glm::perspective(glm::radians(VIEW_FOV), aspect, 1.0f, dist * 3.0f);
}


void setRoomCut(Shader& shader, const RoomBox& box, glm::vec2 wallCut, bool cutOpen)
{
    glm::vec3 cut = glm::vec3(1000.0f);

    if (cutOpen)
    {
        cut.y = box.maxCorner.y - CEILING_CUT;
        if (viewMode == VIEW_FRONT)
            cut.z = wallCut.y;
        if (viewMode == VIEW_SIDE)
            cut.x = wallCut.x;
    }

    shader.setVec3("cutPoint", cut);
    shader.setFloat("lowWall", LOW_WALL);
}


Mesh* ground = nullptr;

void initGround()
{
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    float s = GROUND_SIZE;

    std::vector<Vertex> corners = {
        { glm::vec3(-s, GROUND_Y, -s), up, glm::vec2(0.0f, 0.0f) },
        { glm::vec3(-s, GROUND_Y,  s), up, glm::vec2(0.0f, s) },
        { glm::vec3( s, GROUND_Y,  s), up, glm::vec2(s, s) },
        { glm::vec3( s, GROUND_Y, -s), up, glm::vec2(s, 0.0f) }
    };
    std::vector<unsigned int> order = { 0, 1, 2, 0, 2, 3 };

    Texture floorTexture;
    floorTexture.id = TextureFromFile("Tiling_floor_baseColor.png", "models/lobby/lobby_room");
    floorTexture.type = "texture_diffuse";

    ground = new Mesh(corners, order, { floorTexture });
}

void drawGround(Shader& shader)
{
    shader.setMat4("model", glm::mat4(1.0f));
    shader.setVec3("tint", GROUND_TINT);
    shader.setFloat("highlight", 0.0f);

    shader.setFloat("flashlightOnThis", 0.0f);
    shader.setFloat("vignetteStrength", 1.0f);
    ground->Draw(shader);
    shader.setFloat("vignetteStrength", 0.0f);
    shader.setFloat("flashlightOnThis", 1.0f);
}
