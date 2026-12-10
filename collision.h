#pragma once

// Collisions between the player and the models of a scene.
//
// Idea: look at the room from above and cut the floor into small squares (cells).
// A cell is "blocked" when part of a model is inside it at body height (between the
// knees and the top of the head). Things lower than that (the floor, blood on the floor)
// can be walked over, and things higher (ceiling lamps) pass above the head.
// The player is a circle on the floor, and a step is only allowed if that circle
// doesn't touch a blocked cell.
//
// We use the models' real triangles, not one box per model, so odd shapes work:
// e.g. the curtain enclosure keeps its gap, and the player can walk around an L-shaped desk.
//
// The grid is built once per scene, after the scene's objects are placed.
// If an object is moved for good later, call buildCollisionGrid again for that scene
// (main.cpp does this whenever interaction.h sets collisionChanged); only the moved objects are re-read.

#include <vector>
#include <cmath>
#include <glm/glm.hpp>
#include "scene.h"
#include "config.h"

glm::mat4 makeModelMat(const SceneObject& obj);   // defined in main.cpp (translate, rotate, scale)

// CELL_SIZE, BODY_BOTTOM, BODY_TOP, PLAYER_RADIUS: config.h, section 6

struct CollisionGrid
{
    float startX = 0.0f, startZ = 0.0f;   // world x and z of the corner of cell (0, 0)
    int cols = 0, rows = 0;               // number of cells along x and along z
    std::vector<bool> blocked;            // one entry per cell, row by row: blocked[row * cols + col]

    // the cells each object blocks, kept so a rebuild only re-reads the objects that moved
    // (reading every triangle again, e.g. the big ceilings, froze the game for a moment)
    std::vector<std::vector<int>> objectCells;
    std::vector<glm::mat4> objectMat;     // where each object was when its cells were found
    std::vector<bool> objectShown;        // and whether it was visible
};

// Which column / row a world x / z falls in.
int cellCol(const CollisionGrid& g, float x)
{
    return (int)floor((x - g.startX) / CELL_SIZE);
}

int cellRow(const CollisionGrid& g, float z)
{
    return (int)floor((z - g.startZ) / CELL_SIZE);
}

bool isCellBlocked(const CollisionGrid& g, int col, int row)
{
    // outside the grid nothing is blocked (the scene bounds already stop the player there)
    if (col < 0 || col >= g.cols || row < 0 || row >= g.rows)
        return false;
    return g.blocked[row * g.cols + col];
}

// Blocks every cell under a triangle (the rectangle it covers seen from above),
// but only if the triangle reaches body height.
void blockTriangle(CollisionGrid& g, glm::vec3 a, glm::vec3 b, glm::vec3 c)
{
    float lowY = fmin(a.y, fmin(b.y, c.y));
    float highY = fmax(a.y, fmax(b.y, c.y));
    if (highY < BODY_BOTTOM || lowY > BODY_TOP)
        return;

    int col0 = cellCol(g, fmin(a.x, fmin(b.x, c.x)));
    int col1 = cellCol(g, fmax(a.x, fmax(b.x, c.x)));
    int row0 = cellRow(g, fmin(a.z, fmin(b.z, c.z)));
    int row1 = cellRow(g, fmax(a.z, fmax(b.z, c.z)));

    // keep the loops inside the grid
    if (col0 < 0) col0 = 0;
    if (row0 < 0) row0 = 0;
    if (col1 > g.cols - 1) col1 = g.cols - 1;
    if (row1 > g.rows - 1) row1 = g.rows - 1;

    for (int row = row0; row <= row1; row++)
        for (int col = col0; col <= col1; col++)
            g.blocked[row * g.cols + col] = true;
}

void blockObject(CollisionGrid& g, const SceneObject& o, const glm::mat4& M);

// Builds the grid for one scene from the triangles of all its placed models.
// Called again after something moves: objects that are where they were reuse their cells.
void buildCollisionGrid(CollisionGrid& g, const Scene& sc)
{
    if (g.objectCells.size() != sc.objects.size())   // first build
    {
        g.objectCells.assign(sc.objects.size(), std::vector<int>());
        g.objectMat.assign(sc.objects.size(), glm::mat4(0.0f));   // no real model matrix is all zeros
        g.objectShown.assign(sc.objects.size(), false);
    }

    // cover the walkable area plus a small border, so objects just outside it still count
    float border = PLAYER_RADIUS + CELL_SIZE;
    g.startX = sc.minX - border;
    g.startZ = sc.minZ - border;
    g.cols = (int)ceil((sc.maxX - sc.minX + 2.0f * border) / CELL_SIZE);
    g.rows = (int)ceil((sc.maxZ - sc.minZ + 2.0f * border) / CELL_SIZE);
    g.blocked.assign(g.cols * g.rows, false);

    for (int i = 0; i < (int)sc.objects.size(); i++)
    {
        const SceneObject& o = sc.objects[i];
        bool shown = o.model != nullptr && o.visible;   // hidden things (e.g. the zombie waiting for the ending) don't block
        glm::mat4 M = shown ? makeModelMat(o) : glm::mat4(0.0f);
        if (shown != g.objectShown[i] || M != g.objectMat[i])
        {
            // new or moved: find its cells on an empty grid of the same size
            CollisionGrid one;
            one.startX = g.startX; one.startZ = g.startZ;
            one.cols = g.cols; one.rows = g.rows;
            one.blocked.assign(g.cols * g.rows, false);
            if (shown)
                blockObject(one, o, M);
            g.objectCells[i].clear();
            for (int c = 0; c < (int)one.blocked.size(); c++)
                if (one.blocked[c])
                    g.objectCells[i].push_back(c);
            g.objectMat[i] = M;
            g.objectShown[i] = shown;
        }
        for (int c : g.objectCells[i])
            g.blocked[c] = true;
    }
}

// Blocks the cells under one object's triangles.
void blockObject(CollisionGrid& g, const SceneObject& o, const glm::mat4& M)
{
    for (int m = 0; m < (int)o.model->meshes.size(); m++)
    {
        const Mesh& mesh = o.model->meshes[m];

        // move every vertex of this mesh to where it is in the world (same matrix used to draw it)
        std::vector<glm::vec3> world(mesh.vertices.size());
        for (int v = 0; v < (int)mesh.vertices.size(); v++)
            world[v] = glm::vec3(M * glm::vec4(mesh.vertices[v].Position, 1.0f));

        // every 3 indices make one triangle
        for (int t = 0; t + 2 < (int)mesh.indices.size(); t += 3)
            blockTriangle(g, world[mesh.indices[t]], world[mesh.indices[t + 1]], world[mesh.indices[t + 2]]);
    }
}

// True if the player, standing at (x, z), would touch a blocked cell.
// Checks the cells in the square around the player, and counts a cell only
// if its centre is inside the player's circle.
bool playerCollides(const CollisionGrid& g, float x, float z)
{
    int col0 = cellCol(g, x - PLAYER_RADIUS), col1 = cellCol(g, x + PLAYER_RADIUS);
    int row0 = cellRow(g, z - PLAYER_RADIUS), row1 = cellRow(g, z + PLAYER_RADIUS);

    for (int row = row0; row <= row1; row++)
    {
        for (int col = col0; col <= col1; col++)
        {
            if (!isCellBlocked(g, col, row))
                continue;

            float centerX = g.startX + (col + 0.5f) * CELL_SIZE;
            float centerZ = g.startZ + (row + 0.5f) * CELL_SIZE;
            float dx = centerX - x;
            float dz = centerZ - z;
            if (dx * dx + dz * dz <= PLAYER_RADIUS * PLAYER_RADIUS)
                return true;
        }
    }
    return false;
}
