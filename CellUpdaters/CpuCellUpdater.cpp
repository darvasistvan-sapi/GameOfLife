#include "CpuCellUpdater.h"

#include <algorithm>
#include <bit>
#include <stdexcept>

namespace
{
    constexpr std::size_t g_cellsPerWord = 32;
}

CpuCellUpdater::CpuCellUpdater(
    const std::vector<std::uint32_t>& initialGridCellStates,
    CellGridInfo gridInfo,
    GLuint instancePositionBuffer
) :
    m_gridInfo(gridInfo),
    m_instancePositionBuffer(instancePositionBuffer),
    m_cellStates(initialGridCellStates),
    m_nextCellStates(initialGridCellStates)
{
    if (m_gridInfo.dataColumnCount == 0 || m_gridInfo.rowCount == 0 ||
        m_cellStates.size() != m_gridInfo.dataColumnCount * m_gridInfo.rowCount)
    {
        throw std::invalid_argument("CPU cell updater received an invalid grid state.");
    }
    RebuildInstancePositions();
}

void CpuCellUpdater::Advance()
{
    const auto start = std::chrono::steady_clock::now();

    for (std::size_t wordColumnIndex = 0;
         wordColumnIndex < m_gridInfo.dataColumnCount;
         ++wordColumnIndex)
    {
        for (std::size_t rowIndex = 0; rowIndex < m_gridInfo.rowCount; ++rowIndex)
        {
            m_nextCellStates[wordColumnIndex * m_gridInfo.rowCount + rowIndex] =
                UpdateWord(rowIndex, wordColumnIndex);
        }
    }
    m_cellStates.swap(m_nextCellStates);
    RebuildInstancePositions();

    const auto end = std::chrono::steady_clock::now();
    m_totalStepTimeMilliseconds +=
        std::chrono::duration<double, std::milli>(end - start).count();
    ++m_stepNumber;
}

void CpuCellUpdater::Draw(const OGLObject& cellObject) const
{
    glBindVertexArray(cellObject.vaoID);
    glDrawElementsInstancedBaseInstance(
        GL_TRIANGLES,
        cellObject.count,
        GL_UNSIGNED_INT,
        nullptr,
        m_instanceNumber,
        1
    );
}

double CpuCellUpdater::AverageStepTimeMilliseconds()
{
    return m_stepNumber == 0 ? 0.0 : m_totalStepTimeMilliseconds / m_stepNumber;
}

const char* CpuCellUpdater::TimingDescription() const
{
    return "CPU update + instance upload";
}

std::uint32_t CpuCellUpdater::UpdateWord(std::size_t rowIndex, std::size_t wordColumnIndex) const
{
    const std::size_t previousRowIndex =
        rowIndex == 0 ? m_gridInfo.rowCount - 1 : rowIndex - 1;
    const std::size_t nextRowIndex =
        rowIndex + 1 == m_gridInfo.rowCount ? 0 : rowIndex + 1;
    const std::size_t previousWordColumnIndex =
        wordColumnIndex == 0 ? m_gridInfo.dataColumnCount - 1 : wordColumnIndex - 1;
    const std::size_t nextWordColumnIndex =
        wordColumnIndex + 1 == m_gridInfo.dataColumnCount ? 0 : wordColumnIndex + 1;

    const auto getWord = [this](std::size_t sourceRowIndex, std::size_t sourceWordColumnIndex)
    {
        return m_cellStates[sourceWordColumnIndex * m_gridInfo.rowCount + sourceRowIndex];
    };
    const auto shiftLeft = [](std::uint32_t word, std::uint32_t previousWord)
    {
        return (word << 1) | (previousWord >> (g_cellsPerWord - 1));
    };
    const auto shiftRight = [](std::uint32_t word, std::uint32_t nextWord)
    {
        return (word >> 1) | (nextWord << (g_cellsPerWord - 1));
    };

    const std::uint32_t above = getWord(previousRowIndex, wordColumnIndex);
    const std::uint32_t aboveLeft =
        shiftLeft(above, getWord(previousRowIndex, previousWordColumnIndex));
    const std::uint32_t aboveRight =
        shiftRight(above, getWord(previousRowIndex, nextWordColumnIndex));
    const std::uint32_t current = getWord(rowIndex, wordColumnIndex);
    const std::uint32_t currentLeft =
        shiftLeft(current, getWord(rowIndex, previousWordColumnIndex));
    const std::uint32_t currentRight =
        shiftRight(current, getWord(rowIndex, nextWordColumnIndex));
    const std::uint32_t below = getWord(nextRowIndex, wordColumnIndex);
    const std::uint32_t belowLeft =
        shiftLeft(below, getWord(nextRowIndex, previousWordColumnIndex));
    const std::uint32_t belowRight =
        shiftRight(below, getWord(nextRowIndex, nextWordColumnIndex));

    std::uint32_t ones = 0;
    std::uint32_t twos = 0;
    std::uint32_t fours = 0;
    std::uint32_t eights = 0;
    const auto addNeighbors = [&](std::uint32_t neighbors)
    {
        const std::uint32_t carryToTwos = ones & neighbors;
        ones ^= neighbors;
        const std::uint32_t carryToFours = twos & carryToTwos;
        twos ^= carryToTwos;
        const std::uint32_t carryToEights = fours & carryToFours;
        fours ^= carryToFours;
        eights ^= carryToEights;
    };

    addNeighbors(aboveLeft);
    addNeighbors(above);
    addNeighbors(aboveRight);
    addNeighbors(currentLeft);
    addNeighbors(currentRight);
    addNeighbors(belowLeft);
    addNeighbors(below);
    addNeighbors(belowRight);

    const std::uint32_t exactlyTwo = ~ones & twos & ~fours & ~eights;
    const std::uint32_t exactlyThree = ones & twos & ~fours & ~eights;
    return exactlyThree | (current & exactlyTwo);
}

void CpuCellUpdater::RebuildInstancePositions()
{
    m_instancePositions.clear();

    for (std::size_t wordColumnIndex = 0;
         wordColumnIndex < m_gridInfo.dataColumnCount;
         ++wordColumnIndex)
    {
        for (std::size_t rowIndex = 0; rowIndex < m_gridInfo.rowCount; ++rowIndex)
        {
            std::uint32_t liveCellBits =
                m_cellStates[wordColumnIndex * m_gridInfo.rowCount + rowIndex];
            while (liveCellBits != 0)
            {
                const std::size_t bitIndex = static_cast<std::size_t>(std::countr_zero(liveCellBits));
                const std::size_t cellColumnIndex =
                    wordColumnIndex * g_cellsPerWord + bitIndex;
                m_instancePositions.emplace_back(
                    static_cast<float>(cellColumnIndex) * m_gridInfo.cellSize +
                        m_gridInfo.firstCellPosition.x,
                    m_gridInfo.cellCenterHeight,
                    static_cast<float>(rowIndex) * m_gridInfo.cellSize +
                        m_gridInfo.firstCellPosition.y,
                    0.0f
                );
                liveCellBits &= liveCellBits - 1;
            }
        }
    }

    m_instanceNumber = static_cast<GLsizei>(m_instancePositions.size());
    if (!m_instancePositions.empty())
    {
        glNamedBufferSubData(
            m_instancePositionBuffer,
            sizeof(glm::vec4),
            static_cast<GLsizeiptr>(m_instancePositions.size() * sizeof(glm::vec4)),
            m_instancePositions.data()
        );
    }
}
