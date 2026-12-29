#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

#include "GLUtils.hpp"

struct CellGridInfo
{
    std::size_t wordColumns = 0;
    std::size_t rows = 0;
    float cellSize = 0.0f;
    float cellCenterHeight = 0.0f;
    glm::vec2 firstCellPosition = glm::vec2(0.0f);

    std::size_t WordCount() const
    {
        return wordColumns;
    }
};

class CellUpdater
{
public:
    virtual ~CellUpdater() = default;

    virtual void Advance() = 0;
    virtual void Draw(const OGLObject& cellObject) const = 0;
    virtual double AverageStepTimeMilliseconds() = 0;
    virtual const char* TimingDescription() const = 0;
};
