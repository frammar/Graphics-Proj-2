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
    glm::vec3 lo = glm::vec3(0.0f);
    glm::vec3 hi = glm::vec3(0.0f);
};

void computeRoomBox(RoomBox& box, const Scene& sc)
{
    bool found = false;
    for (int i = 0; i < (int)sc.objects.size(); i++)
    {
        const SceneObject& o = sc.objects[i];
        if (o.model == nullptr)
            continue;

        glm::mat4 M = makeModelMat(o);
        for (int m = 0; m < (int)o.model->meshes.size(); m++)
        {
            const Mesh& mesh = o.model->meshes[m];
            for (int v = 0; v < (int)mesh.vertices.size(); v++)
            {
                glm::vec3 p = glm::vec3(M * glm::vec4(mesh.vertices[v].Position, 1.0f));
                if (!found)
                {
                    box.lo = p;
                    box.hi = p;
                    found = true;
                }
                box.lo = glm::min(box.lo, p);
                box.hi = glm::max(box.hi, p);
            }
        }
    }

    if (!found)
    {
        box.lo = glm::vec3(sc.minX, 0.0f, sc.minZ);
        box.hi = glm::vec3(sc.maxX, EMPTY_ROOM_HEIGHT, sc.maxZ);
    }
}

glm::mat4 orthoFill(float width, float height, float nearDist, float farDist)
{
    return glm::ortho(-width / 2.0f, width / 2.0f, -height / 2.0f, height / 2.0f, nearDist, farDist);
}

void pressViewButton(ViewMode mode, Player& player)
{
    if (mode == VIEW_PERSP)
    {
        if (viewMode == VIEW_PERSP)
            player.thirdPerson = !player.thirdPerson;
        viewMode = VIEW_PERSP;
        return;
    }
    if (mode == viewMode)
    {
        viewMode = VIEW_PERSP;
        return;
    }
    viewMode = mode;
}

void viewButtonCamera(const RoomBox& box, glm::mat4& view, glm::mat4& projection)
{
    glm::vec3 center = (box.lo + box.hi) * 0.5f;
    glm::vec3 size = box.hi - box.lo;
    glm::vec3 eye;

    if (viewMode == VIEW_TOP)
    {
        eye = glm::vec3(center.x, box.hi.y + CAM_OUTSIDE, center.z);
        view = glm::lookAt(eye, glm::vec3(center.x, box.lo.y, center.z), glm::vec3(0.0f, 0.0f, -1.0f));
        projection = orthoFill(size.x, size.z, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + size.y + VIEW_FAR_EXTRA);
    }
    if (viewMode == VIEW_FRONT)
    {
        eye = glm::vec3(center.x, center.y, box.hi.z + CAM_OUTSIDE);
        view = glm::lookAt(eye, glm::vec3(center.x, center.y, box.lo.z), glm::vec3(0.0f, 1.0f, 0.0f));
        projection = orthoFill(size.x, size.y, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + size.z + VIEW_FAR_EXTRA);
    }
    if (viewMode == VIEW_SIDE)
    {
        eye = glm::vec3(box.hi.x + CAM_OUTSIDE, center.y, center.z);
        view = glm::lookAt(eye, glm::vec3(box.lo.x, center.y, center.z), glm::vec3(0.0f, 1.0f, 0.0f));
        projection = orthoFill(size.z, size.y, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + size.x + VIEW_FAR_EXTRA);
    }
}
