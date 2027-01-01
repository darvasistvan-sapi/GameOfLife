#pragma once

#include "CellUpdater.h"

#include <chrono>

class CpuCellUpdater final : public CellUpdater
{
public:
    CpuCellUpdater(
        const std::vector<std::uint32_t>& initialGridCellStates,
        CellGridInfo gridInfo,
        GLuint instancePositionBuffer);

    void Advance() override;
    void Draw(const OGLObject& cellObject) const override;
    double AverageStepTimeMilliseconds() override;
    const char* TimingDescription() const override;

private:
    std::uint32_t UpdateWord(std::size_t rowIndex, std::size_t wordColumnIndex) const;
    void RebuildInstancePositions();

    CellGridInfo m_gridInfo;
    GLuint m_instancePositionBuffer = 0;
    std::vector<std::uint32_t> m_cellStates;
    std::vector<std::uint32_t> m_nextCellStates;
    std::vector<glm::vec4> m_instancePositions;
    GLsizei m_instanceNumber = 0;
    double m_totalStepTimeMilliseconds = 0.0;
    std::uint32_t m_stepNumber = 0;
};
