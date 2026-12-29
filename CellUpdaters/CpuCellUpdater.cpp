#include "CpuCellUpdater.h"

#include <algorithm>
#include <bit>
#include <stdexcept>

namespace
{
    constexpr std::size_t cellsPerWord = 32;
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
    if (m_gridInfo.wordColumns == 0 || m_gridInfo.rows == 0 ||
        m_cellStates.size() != m_gridInfo.wordColumns * m_gridInfo.rows)
    {
        throw std::invalid_argument("CPU cell updater received an invalid grid state.");
    }
    RebuildInstancePositions();
}

void CpuCellUpdater::Advance()
{
    const auto start = std::chrono::steady_clock::now();

    for (std::size_t row = 0; row < m_gridInfo.rows; ++row)
    {
        for (std::size_t wordX = 0; wordX < m_gridInfo.wordColumns; ++wordX)
        {
            m_nextCellStates[row * m_gridInfo.wordColumns + wordX] = UpdateWord(row, wordX);
        }
    }
    m_cellStates.swap(m_nextCellStates);
    RebuildInstancePositions();

    const auto end = std::chrono::steady_clock::now();
    m_totalStepTimeMilliseconds +=
        std::chrono::duration<double, std::milli>(end - start).count();
    ++m_stepCount;
}

void CpuCellUpdater::Draw(const OGLObject& cellObject) const
{
    glBindVertexArray(cellObject.vaoID);
    glDrawElementsInstancedBaseInstance(
        GL_TRIANGLES,
        cellObject.count,
        GL_UNSIGNED_INT,
        nullptr,
        m_instanceCount,
        1
    );
}

double CpuCellUpdater::AverageStepTimeMilliseconds()
{
    return m_stepCount == 0 ? 0.0 : m_totalStepTimeMilliseconds / m_stepCount;
}

const char* CpuCellUpdater::TimingDescription() const
{
    return "CPU update + instance upload";
}

std::uint32_t CpuCellUpdater::UpdateWord(std::size_t row, std::size_t wordX) const
{
    const std::size_t previousRow = row == 0 ? m_gridInfo.rows - 1 : row - 1;
    const std::size_t nextRow = row + 1 == m_gridInfo.rows ? 0 : row + 1;
    const std::size_t previousWordX = wordX == 0 ? m_gridInfo.wordColumns - 1 : wordX - 1;
    const std::size_t nextWordX = wordX + 1 == m_gridInfo.wordColumns ? 0 : wordX + 1;

    const auto getWord = [this](std::size_t wordRow, std::size_t wordColumn)
    {
        return m_cellStates[wordRow * m_gridInfo.wordColumns + wordColumn];
    };
    const auto shiftLeft = [](std::uint32_t word, std::uint32_t previousWord)
    {
        return (word << 1) | (previousWord >> (cellsPerWord - 1));
    };
    const auto shiftRight = [](std::uint32_t word, std::uint32_t nextWord)
    {
        return (word >> 1) | (nextWord << (cellsPerWord - 1));
    };

    const std::uint32_t above = getWord(previousRow, wordX);
    const std::uint32_t aboveLeft = shiftLeft(above, getWord(previousRow, previousWordX));
    const std::uint32_t aboveRight = shiftRight(above, getWord(previousRow, nextWordX));
    const std::uint32_t current = getWord(row, wordX);
    const std::uint32_t currentLeft = shiftLeft(current, getWord(row, previousWordX));
    const std::uint32_t currentRight = shiftRight(current, getWord(row, nextWordX));
    const std::uint32_t below = getWord(nextRow, wordX);
    const std::uint32_t belowLeft = shiftLeft(below, getWord(nextRow, previousWordX));
    const std::uint32_t belowRight = shiftRight(below, getWord(nextRow, nextWordX));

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

    for (std::size_t y = 0; y < m_gridInfo.rows; ++y)
    {
        for (std::size_t wordX = 0; wordX < m_gridInfo.wordColumns; ++wordX)
        {
            std::uint32_t liveCells = m_cellStates[y * m_gridInfo.wordColumns + wordX];
            while (liveCells != 0)
            {
                const std::size_t bitIndex = static_cast<std::size_t>(std::countr_zero(liveCells));
                const std::size_t x = wordX * cellsPerWord + bitIndex;
                m_instancePositions.emplace_back(
                    static_cast<float>(x) * m_gridInfo.cellSize + m_gridInfo.firstCellPosition.x,
                    m_gridInfo.cellCenterHeight,
                    static_cast<float>(y) * m_gridInfo.cellSize + m_gridInfo.firstCellPosition.y,
                    0.0f
                );
                liveCells &= liveCells - 1;
            }
        }
    }

    m_instanceCount = static_cast<GLsizei>(m_instancePositions.size());
    if (!m_instancePositions.empty())
    {
        glNamedBufferSubData(
            m_instancePositionBuffer,
            sizeof(glm::vec4),
            static_cast<GLsizeiptr>(m_instancePositions.size() * sizeof(glm::vec4)),
            m_instancePositions.data());
    }
}
