#pragma once

// The cameras behind the four view buttons:
//   3 = Top     the scene from directly above        (orthographic, fills the screen)
//   4 = Front   the scene from the door wall         (orthographic, fills the screen)
//   5 = Side    the scene from the right wall        (orthographic, fills the screen)
//   6 = Persp   the player's own perspective view; pressing 6 again switches between
//               first person and third person
// Pressing Top, Front or Side again (or pressing 6) goes back to normal navigation.
// The player keeps moving with WASD and the arrow keys in every view.
//
// Top, Front and Side use glm::ortho (like reference/lab4): there is no perspective,
// so the room's size on screen doesn't depend on how far away the camera is.
// The ortho box is exactly the size of the room, so the room fills the whole window
// (stretched a little, because the room and the window don't have the same shape).
// The camera sits just outside the room, and the near plane is pushed a little way
// into the room, so the wall (or ceiling) closest to the camera is cut away and
// we can see inside, like a dollhouse.

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "scene.h"
#include "player.h"

glm::mat4 makeModelMat(const SceneObject& obj);   // defined in main.cpp (translate, rotate, scale)

enum ViewMode
{
    VIEW_PERSP,      // normal navigation: first or third person, following the player
    VIEW_TOP,
    VIEW_FRONT,
    VIEW_SIDE
};

ViewMode viewMode = VIEW_PERSP;

const float CAM_OUTSIDE = 1.0f;   // how far outside the room the orthographic cameras sit
const float WALL_CUT = 0.25f;     // how far into the room the near plane cuts (removes the nearest wall/ceiling)

// The box around everything in a scene (the room's walls, floor and ceiling).
struct RoomBox
{
    glm::vec3 lo = glm::vec3(0.0f);   // smallest x, y, z
    glm::vec3 hi = glm::vec3(0.0f);   // largest x, y, z
};

// Goes through every vertex of every placed model (moved to where it is in the world)
// and keeps the smallest and largest x, y and z.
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

    // an empty scene: use the walking bounds and a 3 m tall room
    if (!found)
    {
        box.lo = glm::vec3(sc.minX, 0.0f, sc.minZ);
        box.hi = glm::vec3(sc.maxX, 3.0f, sc.maxZ);
    }
}

// An orthographic projection that shows exactly a width x height area (in meters),
// stretched over the whole window.
glm::mat4 orthoFill(float width, float height, float nearDist, float farDist)
{
    return glm::ortho(-width / 2.0f, width / 2.0f, -height / 2.0f, height / 2.0f, nearDist, farDist);
}

// Called when a view key (3, 4, 5 or 6) is pressed.
void pressViewButton(ViewMode mode, Player& player)
{
    if (mode == VIEW_PERSP)
    {
        // already in the player's view: switch between first and third person
        if (viewMode == VIEW_PERSP)
            player.thirdPerson = !player.thirdPerson;
        viewMode = VIEW_PERSP;     // from Top/Front/Side: back to normal navigation
        return;
    }
    if (mode == viewMode)
    {
        viewMode = VIEW_PERSP;     // same button again: back to normal navigation
        return;
    }
    viewMode = mode;
}

// Sets the view and projection matrices for the Top, Front or Side view.
void viewButtonCamera(const RoomBox& box, glm::mat4& view, glm::mat4& projection)
{
    glm::vec3 center = (box.lo + box.hi) * 0.5f;
    glm::vec3 size = box.hi - box.lo;
    glm::vec3 eye;

    if (viewMode == VIEW_TOP)
    {
        // above the ceiling, looking straight down; the back wall (-z) is at the top of the screen
        eye = glm::vec3(center.x, box.hi.y + CAM_OUTSIDE, center.z);
        view = glm::lookAt(eye, glm::vec3(center.x, box.lo.y, center.z), glm::vec3(0.0f, 0.0f, -1.0f));
        projection = orthoFill(size.x, size.z, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + size.y + 1.0f);
    }
    if (viewMode == VIEW_FRONT)
    {
        // outside the door wall (+z), looking into the room
        eye = glm::vec3(center.x, center.y, box.hi.z + CAM_OUTSIDE);
        view = glm::lookAt(eye, glm::vec3(center.x, center.y, box.lo.z), glm::vec3(0.0f, 1.0f, 0.0f));
        projection = orthoFill(size.x, size.y, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + size.z + 1.0f);
    }
    if (viewMode == VIEW_SIDE)
    {
        // outside the right wall (+x), looking into the room
        eye = glm::vec3(box.hi.x + CAM_OUTSIDE, center.y, center.z);
        view = glm::lookAt(eye, glm::vec3(box.lo.x, center.y, center.z), glm::vec3(0.0f, 1.0f, 0.0f));
        projection = orthoFill(size.z, size.y, CAM_OUTSIDE + WALL_CUT, CAM_OUTSIDE + size.x + 1.0f);
    }
}
