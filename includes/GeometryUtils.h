#pragma once
#include "GLUtils.hpp"

inline MeshObject<Vertex> createCube(glm::vec3 position, glm::vec3 size)
{
    MeshObject<Vertex> mesh;
    
    mesh.vertexArray = {
        // Front side
        {{ position.x - size.x / 2.0, position.y - size.y / 2.0, position.z + size.z / 2.0 }, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}}, // Bottom left
        {{ position.x + size.x / 2.0, position.y - size.y / 2.0, position.z + size.z / 2.0 }, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}},  // Bottom right
        {{ position.x + size.x / 2.0, position.y + size.y / 2.0, position.z + size.z / 2.0 }, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},   // Top right
        {{ position.x - size.x / 2.0, position.y + size.y / 2.0, position.z + size.z / 2.0 }, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},  // Top left

        // Back side
        {{ position.x + size.x / 2.0, position.y - size.y / 2.0, position.z - size.z / 2.0 }, {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f}}, // Bottom left
        {{ position.x - size.x / 2.0, position.y - size.y / 2.0, position.z - size.z / 2.0 }, {0.0f, 0.0f, -1.0f}, {1.0f, 0.0f}},// Bottom right
        {{ position.x - size.x / 2.0, position.y + size.y / 2.0, position.z - size.z / 2.0 }, {0.0f, 0.0f, -1.0f}, {1.0f, 1.0f}}, // Top right
        {{ position.x + size.x / 2.0, position.y + size.y / 2.0, position.z - size.z / 2.0 }, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f}},  // Top left

        // Left side
        {{ position.x - size.x / 2.0, position.y - size.y / 2.0, position.z - size.z / 2.0 }, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},// Bottom left
        {{ position.x - size.x / 2.0, position.y - size.y / 2.0, position.z + size.z / 2.0 }, {-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}}, // Bottom right
        {{ position.x - size.x / 2.0, position.y + size.y / 2.0, position.z + size.z / 2.0 }, {-1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}},  // Top right
        {{ position.x - size.x / 2.0, position.y + size.y / 2.0, position.z - size.z / 2.0 }, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}}, // Top left

        // Right side
        {{ position.x + size.x / 2.0, position.y - size.y / 2.0, position.z + size.z / 2.0 }, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},  // Bottom left
        {{ position.x + size.x / 2.0, position.y - size.y / 2.0, position.z - size.z / 2.0 }, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}}, // Bottom right
        {{ position.x + size.x / 2.0, position.y + size.y / 2.0, position.z - size.z / 2.0 }, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}},  // Top right
        {{ position.x + size.x / 2.0, position.y + size.y / 2.0, position.z + size.z / 2.0 }, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}},   // Top left

        // Up side
        {{ position.x - size.x / 2.0, position.y + size.y / 2.0, position.z + size.z / 2.0 }, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},  // Bottom left
        {{ position.x + size.x / 2.0, position.y + size.y / 2.0, position.z + size.z / 2.0 }, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},   // Bottom right
        {{ position.x + size.x / 2.0, position.y + size.y / 2.0, position.z - size.z / 2.0 }, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}},  // Top right
        {{ position.x - size.x / 2.0, position.y + size.y / 2.0, position.z - size.z / 2.0 }, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}}, // Top left

        // Bottom side
        {{ position.x - size.x / 2.0, position.y - size.y / 2.0, position.z - size.z / 2.0 }, {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f}},// Top left
        {{ position.x + size.x / 2.0, position.y - size.y / 2.0, position.z - size.z / 2.0 }, {0.0f, -1.0f, 0.0f}, {1.0f, 0.0f}}, // Top right
        {{ position.x + size.x / 2.0, position.y - size.y / 2.0, position.z + size.z / 2.0 }, {0.0f, -1.0f, 0.0f}, {1.0f, 1.0f}},  // Bottom right
        {{ position.x - size.x / 2.0, position.y - size.y / 2.0, position.z + size.z / 2.0 }, {0.0f, -1.0f, 0.0f}, {0.0f, 1.0f}}, // Bottom left
    };

    mesh.indexArray = {
        // Front side
        0, 1, 2, 2, 3, 0,
        // Back side 
        4, 5, 6, 6, 7, 4,
        // Left side 
        8, 9, 10, 10, 11, 8,
        // Right side 
        12, 13, 14, 14, 15, 12,
        // Up side 
        16, 17, 18, 18, 19, 16,
        // Bottom side 
        20, 21, 22, 22, 23, 20
    };

    return mesh;
}

// Quad 
inline MeshObject<Vertex> createQuad(glm::vec2 position, glm::vec2 size)
{
    MeshObject<Vertex> quadMeshCPU;

    glm::vec3 upNormal = glm::vec3(0.0, 1.0, 0.0);
    glm::vec3 downNormal = glm::vec3(0.0, -1.0, 0.0);

    quadMeshCPU.vertexArray =
    {
        { glm::vec3(position.x - 0.5 * size.x, 0, position.y + 0.5 * size.y), upNormal, glm::vec2(0.0, 0.0) },
        { glm::vec3(position.x + 0.5 * size.x, 0, position.y + 0.5 * size.y), upNormal, glm::vec2(1.0, 0.0) },
        { glm::vec3(position.x - 0.5 * size.x, 0, position.y - 0.5 * size.y), upNormal, glm::vec2(0.0, 1.0) },
        { glm::vec3(position.x + 0.5 * size.x, 0, position.y - 0.5 * size.y), upNormal, glm::vec2(1.0, 1.0) },
        { glm::vec3(position.x - 0.5 * size.x, 0, position.y + 0.5 * size.y), downNormal, glm::vec2(0.0, 0.0) },
        { glm::vec3(position.x + 0.5 * size.x, 0, position.y + 0.5 * size.y), downNormal, glm::vec2(1.0, 0.0) },
        { glm::vec3(position.x - 0.5 * size.x, 0, position.y - 0.5 * size.y), downNormal, glm::vec2(0.0, 1.0) },
        { glm::vec3(position.x + 0.5 * size.x, 0, position.y - 0.5 * size.y), downNormal, glm::vec2(1.0, 1.0) }
    };

    quadMeshCPU.indexArray =
    {
        0, 1, 2,
        1, 3, 2,
        6, 7, 5,
        6, 5, 4
    };

    return quadMeshCPU;
}

inline std::vector<MeshObject<Vertex>> CreateGrid(glm::vec2 gridSize, glm::vec2 cellSize)
{
    std::vector<MeshObject<Vertex>> grid;
    for (int x = -gridSize.x / 2; x < gridSize.x / 2; ++x)
    {
        for (int y = -gridSize.y / 2; y < gridSize.y / 2; ++y)
        {
            glm::vec2 cellPosition = glm::vec2((x + 0.5) * cellSize.x, (y + 0.5) * cellSize.y);
            MeshObject<Vertex> cell = createQuad(cellPosition, cellSize);
            grid.push_back(cell);
        }
    }
    return grid;
}
