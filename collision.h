#pragma once

#include <vector>
#include <cmath>
#include <glm/glm.hpp>
#include "scene.h"
#include "config.h"

glm::mat4 makeModelMat(const SceneObject& obj);

struct CollisionGrid
{
    float startX = 0.0f, startZ = 0.0f;
    int cols = 0, rows = 0;

    std::vector<bool> blocked;

    std::vector<std::vector<int>> objectCells;

    std::vector<glm::mat4> objectMat;
    std::vector<bool> objectShown;
};

int cellCol(const CollisionGrid& g, float x)
{
    return floor((x - g.startX) / CELL_SIZE);
}

int cellRow(const CollisionGrid& g, float z)
{
    return floor((z - g.startZ) / CELL_SIZE);
}

bool isCellBlocked(const CollisionGrid& g, int col, int row)
{
    if (col < 0 || col >= g.cols || row < 0 || row >= g.rows)
        return false;

    return g.blocked[row * g.cols + col];
}

void blockTriangle(CollisionGrid& grid, glm::vec3 a, glm::vec3 b, glm::vec3 c)
{
    float lY = fmin(a.y, fmin(b.y, c.y));
    float hY = fmax(a.y, fmax(b.y, c.y));


    if (hY < BODY_BOTTOM || lY > BODY_TOP)
        return;

    int col0 = cellCol(grid, fmin(a.x, fmin(b.x, c.x)));
    int col1 = cellCol(grid, fmax(a.x, fmax(b.x, c.x)));
    int row0 = cellRow(grid, fmin(a.z, fmin(b.z, c.z)));
    int row1 = cellRow(grid, fmax(a.z, fmax(b.z, c.z)));

    if (col0 < 0) col0 = 0;
    if (row0 < 0) row0 = 0;
    if (col1 > grid.cols - 1) col1 = grid.cols - 1;
    if (row1 > grid.rows - 1) row1 = grid.rows - 1;

    for (int row = row0; row <= row1; row++){
        for (int col = col0; col <= col1; col++){

            grid.blocked[row * grid.cols + col] = true;
        }
    }
}

void blockObject(CollisionGrid& g, const SceneObject& o, const glm::mat4& M);



void buildCollisionGrid(CollisionGrid& g, const Scene& scene)
{
    if (g.objectCells.size() != scene.objects.size())
    {
        g.objectCells.assign(scene.objects.size(), std::vector<int>());
        g.objectMat.assign(scene.objects.size(), glm::mat4(0.0f));
        g.objectShown.assign(scene.objects.size(), false);

    }

    float border = PLAYER_RADIUS + CELL_SIZE;

    g.startX = scene.minX - border;
    g.startZ = scene.minZ - border;


    g.cols = (int)ceil((scene.maxX - scene.minX + 2.0f * border) / CELL_SIZE);
    g.rows = (int)ceil((scene.maxZ - scene.minZ + 2.0f * border) / CELL_SIZE);


    g.blocked.assign(g.cols * g.rows, false);

    for (int i = 0; i < (int)scene.objects.size(); i++)
    {
        const SceneObject& o = scene.objects[i];
        bool shown = o.model != nullptr && o.visible;

        glm::mat4 M;
        if (shown)
            M = makeModelMat(o);
        else
            M = glm::mat4(0.0f);


        if (shown != g.objectShown[i] || M != g.objectMat[i])
        {
            CollisionGrid one;
            one.startX = g.startX; one.startZ = g.startZ;
            one.cols = g.cols; one.rows = g.rows;
            one.blocked.assign(g.cols * g.rows, false);


            if (shown)
                blockObject(one, o, M);

            g.objectCells[i].clear();

            for (int c = 0; c < (int)one.blocked.size(); c++){
                if (one.blocked[c])
                    g.objectCells[i].push_back(c);
            }
            g.objectMat[i] = M;
            g.objectShown[i] = shown;
        }
        for (int c : g.objectCells[i])
            g.blocked[c] = true;
    }
}

void blockObject(CollisionGrid& g, const SceneObject& o, const glm::mat4& M)
{
    for (int m = 0; m < (int)o.model->meshes.size(); m++)
    {
        const Mesh& mesh = o.model->meshes[m];

        std::vector<glm::vec3> world(mesh.vertices.size());

        for (int v = 0; v < (int)mesh.vertices.size(); v++){
            world[v] = glm::vec3(M * glm::vec4(mesh.vertices[v].Position, 1.0f));
        }

        for (int t = 0; t + 2 < (int)mesh.indices.size(); t += 3)
            blockTriangle(g, world[mesh.indices[t]], world[mesh.indices[t + 1]], world[mesh.indices[t + 2]]);
    }
}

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
