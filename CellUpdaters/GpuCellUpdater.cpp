#include "GpuCellUpdater.h"

#include "GLUtils.hpp"

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    struct DrawElementsIndirectCommand
    {
        GLuint indexNumber;
        GLuint instanceNumber;
        GLuint firstIndex;
        GLint baseVertexIndex;
        GLuint baseInstanceIndex;
    };

    static_assert(sizeof(DrawElementsIndirectCommand) == 5 * sizeof(GLuint));

    GLuint CreateComputeProgram()
    {
        const GLuint program = glCreateProgram();
        AttachShader(program, GL_COMPUTE_SHADER, "Shaders/CellUpdate.comp");
        LinkProgram(program);

        GLint linkSucceeded = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &linkSucceeded);
        if (linkSucceeded != GL_TRUE)
        {
            GLint logLength = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
            std::string log(static_cast<std::size_t>(logLength), '\0');
            glGetProgramInfoLog(program, logLength, nullptr, log.data());
            glDeleteProgram(program);
            throw std::runtime_error("Compute shader link failed: " + log);
        }
        return program;
    }
}

void GpuCellUpdater::Initialize(
    const std::vector<std::uint32_t>& initialGridCellStates,
    CellGridInfo gridInfo,
    GLuint instancePositionBuffer,
    GLuint cellIndexNumber
) {
    if (!GLEW_VERSION_4_3)
    {
        throw std::runtime_error("The GPU cell updater requires OpenGL 4.3 or newer.");
    }
    if (gridInfo.dataColumnCount == 0 || gridInfo.rowCount == 0 ||
        initialGridCellStates.size() != gridInfo.dataColumnCount * gridInfo.rowCount)
    {
        throw std::runtime_error("GPU cell updater received an invalid grid state.");
    }

    m_gridInfo = gridInfo;
    m_instancePositionBuffer = instancePositionBuffer;

    glCreateBuffers(2, m_stateBuffers);
    const GLsizeiptr stateBufferSize =
        static_cast<GLsizeiptr>(initialGridCellStates.size() * sizeof(std::uint32_t));
    for (GLuint stateBuffer : m_stateBuffers)
    {
        glNamedBufferData(
            stateBuffer,
            stateBufferSize,
            initialGridCellStates.data(),
            GL_DYNAMIC_DRAW
        );
    }

    const DrawElementsIndirectCommand initialCommand = {
        cellIndexNumber, 0, 0, 0, 1
    };
    glCreateBuffers(1, &m_indirectCommandBuffer);
    glNamedBufferData(
        m_indirectCommandBuffer,
        sizeof(initialCommand),
        &initialCommand,
        GL_DYNAMIC_DRAW
    );

    m_computeProgram = CreateComputeProgram();
    m_advanceGenerationLocation = glGetUniformLocation(m_computeProgram, "advanceGeneration");
    m_dataColumnCountLocation = glGetUniformLocation(m_computeProgram, "dataColumnCount");
    m_rowCountLocation = glGetUniformLocation(m_computeProgram, "rowCount");
    m_cellSizeLocation = glGetUniformLocation(m_computeProgram, "cellSize");
    m_cellCenterHeightLocation = glGetUniformLocation(m_computeProgram, "cellCenterHeight");
    m_firstCellPositionLocation = glGetUniformLocation(m_computeProgram, "firstCellPosition");

    glGenQueries(1, &m_timerQuery);
    Dispatch(false, false);
}

GpuCellUpdater::~GpuCellUpdater()
{
    Release();
}

void GpuCellUpdater::Advance()
{
    PollTimerQuery();
    Dispatch(true, !m_timerQueryPending);
    m_currentStateIndex = 1 - m_currentStateIndex;
}

void GpuCellUpdater::Draw(const OGLObject& cellObject) const
{
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, m_indirectCommandBuffer);
    glBindVertexArray(cellObject.vaoID);
    glDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, nullptr);
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
}

double GpuCellUpdater::AverageStepTimeMilliseconds()
{
    PollTimerQuery();
    return m_gpuSampleNumber == 0
        ? 0.0
        : m_totalGpuTimeMilliseconds / static_cast<double>(m_gpuSampleNumber);
}

const char* GpuCellUpdater::TimingDescription() const
{
    return "GPU compute + compaction";
}

void GpuCellUpdater::Dispatch(bool advanceGeneration, bool measureTime)
{
    if (measureTime)
    {
        glBeginQuery(GL_TIME_ELAPSED, m_timerQuery);
    }

    const GLuint zero = 0;
    glNamedBufferSubData(
        m_indirectCommandBuffer,
        offsetof(DrawElementsIndirectCommand, instanceNumber),
        sizeof(zero),
        &zero
    );

    glUseProgram(m_computeProgram);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_stateBuffers[m_currentStateIndex]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_stateBuffers[1 - m_currentStateIndex]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_instancePositionBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, m_indirectCommandBuffer);

    glUniform1i(m_advanceGenerationLocation, advanceGeneration ? GL_TRUE : GL_FALSE);
    glUniform1ui(m_dataColumnCountLocation, static_cast<GLuint>(m_gridInfo.dataColumnCount));
    glUniform1ui(m_rowCountLocation, static_cast<GLuint>(m_gridInfo.rowCount));
    glUniform1f(m_cellSizeLocation, m_gridInfo.cellSize);
    glUniform1f(m_cellCenterHeightLocation, m_gridInfo.cellCenterHeight);
    glUniform2fv(m_firstCellPositionLocation, 1, &m_gridInfo.firstCellPosition.x);

    const GLuint workGroupCount = static_cast<GLuint>(
        m_gridInfo.rowCount / 64 + (m_gridInfo.rowCount % 64 != 0 ? 1 : 0)
    );
    glDispatchCompute(
        workGroupCount,
        static_cast<GLuint>(m_gridInfo.dataColumnCount),
        1
    );
    glMemoryBarrier(
        GL_SHADER_STORAGE_BARRIER_BIT |
        GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT |
        GL_COMMAND_BARRIER_BIT
    );
    glUseProgram(0);

    if (measureTime)
    {
        glEndQuery(GL_TIME_ELAPSED);
        m_timerQueryPending = true;
    }
}

void GpuCellUpdater::PollTimerQuery()
{
    if (!m_timerQueryPending)
    {
        return;
    }

    GLuint available = GL_FALSE;
    glGetQueryObjectuiv(m_timerQuery, GL_QUERY_RESULT_AVAILABLE, &available);
    if (available != GL_TRUE)
    {
        return;
    }

    GLuint64 elapsedNanoseconds = 0;
    glGetQueryObjectui64v(m_timerQuery, GL_QUERY_RESULT, &elapsedNanoseconds);
    m_totalGpuTimeMilliseconds += static_cast<double>(elapsedNanoseconds) / 1'000'000.0;
    ++m_gpuSampleNumber;
    m_timerQueryPending = false;
}

void GpuCellUpdater::Release()
{
    if (m_timerQuery != 0)
    {
        glDeleteQueries(1, &m_timerQuery);
        m_timerQuery = 0;
    }
    if (m_computeProgram != 0)
    {
        glDeleteProgram(m_computeProgram);
        m_computeProgram = 0;
    }
    if (m_indirectCommandBuffer != 0)
    {
        glDeleteBuffers(1, &m_indirectCommandBuffer);
        m_indirectCommandBuffer = 0;
    }
    glDeleteBuffers(2, m_stateBuffers);
    m_stateBuffers[0] = 0;
    m_stateBuffers[1] = 0;
}
