#pragma once

#include "CellUpdater.h"

class GpuCellUpdater final : public CellUpdater
{
public:
    GpuCellUpdater() = default;
    ~GpuCellUpdater() override;

    void Initialize(
        const std::vector<std::uint32_t>& initialGridCellStates,
        CellGridInfo gridInfo,
        GLuint instancePositionBuffer,
        GLuint cellIndexNumber);

    void Advance() override;
    void Draw(const OGLObject& cellObject) const override;
    double AverageStepTimeMilliseconds() override;
    const char* TimingDescription() const override;

private:
    void Dispatch(bool advanceGeneration, bool measureTime);
    void PollTimerQuery();
    void Release();

    CellGridInfo m_gridInfo;
    GLuint m_instancePositionBuffer = 0;
    GLuint m_stateBuffers[2] = { 0, 0 };
    GLuint m_indirectCommandBuffer = 0;
    GLuint m_computeProgram = 0;
    GLuint m_timerQuery = 0;
    GLuint m_currentStateIndex = 0;
    GLint m_advanceGenerationLocation = -1;
    GLint m_dataColumnCountLocation = -1;
    GLint m_rowCountLocation = -1;
    GLint m_cellSizeLocation = -1;
    GLint m_cellCenterHeightLocation = -1;
    GLint m_firstCellPositionLocation = -1;
    bool m_timerQueryPending = false;
    double m_totalGpuTimeMilliseconds = 0.0;
    std::uint32_t m_gpuSampleNumber = 0;
};
