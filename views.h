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


glm::mat4 orthoFill(float w, float h, float nearDist, float farDist)
{
    return glm::ortho(-w / 2.0f, w / 2.0f, -h / 2.0f, h / 2.0f, nearDist, farDist);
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


void viewButtonCamera(const RoomBox& box, glm::mat4& view, glm::mat4& projection)
{
    glm::vec3 middle = (box.minCorner + box.maxCorner) * 0.5f;
    glm::vec3 roomSize = box.maxCorner - box.minCorner;

    glm::vec3 camPos;


    if (viewMode == VIEW_TOP)
    {
        camPos = glm::vec3(middle.x, box.maxCorner.y + CAM_OUTSIDE, middle.z);

        view = glm::lookAt(camPos, glm::vec3(middle.x, box.minCorner.y, middle.z), glm::vec3(0.0f, 0.0f, -1.0f));
        projection = orthoFill(roomSize.x, roomSize.z, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + roomSize.y + VIEW_FAR_EXTRA);
    }

    if (viewMode == VIEW_FRONT)
    {
        camPos = glm::vec3(middle.x, middle.y, box.maxCorner.z + CAM_OUTSIDE);
        view = glm::lookAt(camPos, glm::vec3(middle.x, middle.y, box.minCorner.z), glm::vec3(0.0f, 1.0f, 0.0f));

        projection = orthoFill(roomSize.x, roomSize.y, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + roomSize.z + VIEW_FAR_EXTRA);
    }


    if (viewMode == VIEW_SIDE)
    {
        camPos = glm::vec3(box.maxCorner.x + CAM_OUTSIDE, middle.y, middle.z);
        view = glm::lookAt(camPos, glm::vec3(box.minCorner.x, middle.y, middle.z), glm::vec3(0.0f, 1.0f, 0.0f));
        projection = orthoFill(roomSize.z, roomSize.y, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + roomSize.x + VIEW_FAR_EXTRA);

    }
}
