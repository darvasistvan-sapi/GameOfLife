#include "MyApp.h"
#include "ObjParser.h"
#include "SDL_GLDebugMessageCallback.h"

#include <imgui.h>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <stdexcept>

#include "GeometryUtils.h"
#include "CellUpdaters/CpuCellUpdater.h"
#include "CellUpdaters/GpuCellUpdater.h"

using namespace std;

namespace
{
    constexpr std::size_t cellsPerWord = 32;
    constexpr float gridCellSize = 50.0f;
    constexpr double cellUpdateIntervalInSeconds = 1.0;
    constexpr double maximumCellUpdateDeltaInSeconds = 0.03;
    constexpr const char* backendLabels[] = { "CPU", "GPU" };
}

CMyApp::CMyApp() :
    m_cameraManipulator(m_camera)
{
    m_gridDataColumnCount = 4;
    m_gridDataRowCount = 4;
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    m_cellCenterHeight = gridCellSize / 2.0 + 1.0;
    ResizeGridData();
    m_initialGridCellStates[22] |= std::uint32_t{1} << 5;
    m_initialGridCellStates[26] |= std::uint32_t{1} << 4;
    m_initialGridCellStates[26] |= std::uint32_t{1} << 5;
    m_initialGridCellStates[26] |= std::uint32_t{1} << 6;
}

void CMyApp::SetGridDataColumnCount(std::size_t dataColumnCount)
{
    if (m_gridDataColumnCount == dataColumnCount)
    {
        return;
    }

    m_gridDataColumnCount = dataColumnCount;
    ResizeGridData();
    ResizeGridGeometry();
    RecreateCellUpdater();
}

void CMyApp::SetGridDataRowCount(std::size_t dataRowCount)
{
    if (m_gridDataRowCount == dataRowCount)
    {
        return;
    }

    m_gridDataRowCount = dataRowCount;
    ResizeGridData();
    ResizeGridGeometry();
    RecreateCellUpdater();
}

void CMyApp::ResizeGridData()
{
    const std::size_t oldColumnCount = m_gridWidth / cellsPerWord;
    const std::size_t oldRowCount = m_gridHeight;
    const std::size_t newGridWidth = m_gridDataColumnCount * cellsPerWord;
    const std::size_t newGridHeight = m_gridDataRowCount * cellsPerWord;
    std::vector<std::uint32_t> resizedGrid(m_gridDataColumnCount * newGridHeight, 0);

    m_firstGridPosition = glm::vec2(
        (0.5f - static_cast<float>(newGridWidth) / 2.0f) * gridCellSize,
        (0.5f - static_cast<float>(newGridHeight) / 2.0f) * gridCellSize
    );

    const std::size_t rowsToPreserve = std::min(oldRowCount, newGridHeight);
    const std::size_t columnsToPreserve = std::min(oldColumnCount, m_gridDataColumnCount);
    for (std::size_t row = 0; row < rowsToPreserve; ++row)
    {
        for (std::size_t column = 0; column < columnsToPreserve; ++column)
        {
            resizedGrid[row * m_gridDataColumnCount + column] = m_initialGridCellStates[row * oldColumnCount + column];
        }
    }

    m_gridWidth = newGridWidth;
    m_gridHeight = newGridHeight;
    m_initialGridCellStates.swap(resizedGrid);
}

void CMyApp::ResizeGridGeometry()
{
    if (m_cellInstanceBufferID == 0)
    {
        return;
    }

    const std::size_t maximumInstanceCount = m_gridWidth * m_gridHeight;
    const std::size_t maximumBufferElements =
        static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(glm::vec4);
    if (maximumInstanceCount >= maximumBufferElements)
    {
        throw std::length_error("The grid is too large for the instance-position buffer.");
    }

    const glm::vec4 zeroPosition(0.0f);
    glNamedBufferData(
        m_cellInstanceBufferID,
        static_cast<GLsizeiptr>((maximumInstanceCount + 1) * sizeof(glm::vec4)),
        nullptr,
        GL_DYNAMIC_DRAW
    );
    glNamedBufferSubData(m_cellInstanceBufferID, 0, sizeof(zeroPosition), &zeroPosition);

    CreateGeometryMeshes();
}

void CMyApp::CreateGeometryMeshes()
{
    CleanOGLObject(m_gridGPU);
    CleanOGLObject(m_cellGPU);
    const std::initializer_list<VertexAttributeDescriptor> vertexAttributeList =
    {
        { 0, offsetof(Vertex, position), 3, GL_FLOAT },
        { 1, offsetof(Vertex, normal), 3, GL_FLOAT },
        { 2, offsetof(Vertex, texcoord), 2, GL_FLOAT },
        { 3, 0, 3, GL_FLOAT, 1, m_cellInstanceBufferID, static_cast<GLsizei>(sizeof(glm::vec4)), 1 },
    };

    MeshObject<Vertex> grid = createQuad(
        glm::vec2(0.0f),
        glm::vec2(m_gridWidth * gridCellSize, m_gridHeight * gridCellSize)
    );
    for (Vertex& vertex : grid.vertexArray)
    {
        vertex.texcoord.x *= m_gridWidth;
        vertex.texcoord.y *= m_gridHeight;
    }
    m_gridGPU = CreateGLObjectFromMesh(grid, vertexAttributeList);

    const MeshObject<Vertex> cell = createCube(glm::vec3(0.0f), glm::vec3(gridCellSize));
    m_cellGPU = CreateGLObjectFromMesh(cell, vertexAttributeList);
}

CellGridInfo CMyApp::GetCellGridInfo() const
{
    return {
        m_gridDataColumnCount,
        m_gridHeight,
        gridCellSize,
        m_cellCenterHeight,
        m_firstGridPosition
    };
}

void CMyApp::SelectCellUpdater(bool useGpu)
{
    if (m_cellUpdater)
    {
        const double previousAverage = m_cellUpdater->AverageStepTimeMilliseconds();
        if (m_useGpuCellUpdater)
        {
            m_previousGpuStepTimeMilliseconds = previousAverage;
        }
        else
        {
            m_previousCpuStepTimeMilliseconds = previousAverage;
        }
    }

    std::unique_ptr<CellUpdater> nextUpdater;
    const CellGridInfo gridInfo = GetCellGridInfo();
    if (useGpu)
    {
        auto gpuUpdater = std::make_unique<GpuCellUpdater>();
        gpuUpdater->Initialize(
            m_initialGridCellStates,
            gridInfo,
            m_cellInstanceBufferID,
            static_cast<GLuint>(m_cellGPU.count));
        nextUpdater = std::move(gpuUpdater);
    }
    else
    {
        nextUpdater = std::make_unique<CpuCellUpdater>(
            m_initialGridCellStates,
            gridInfo,
            m_cellInstanceBufferID);
    }

    m_cellUpdater = std::move(nextUpdater);
    m_useGpuCellUpdater = useGpu;
    m_cellUpdateAccumulator = 0.0;
}

void CMyApp::RecreateCellUpdater()
{
    if (m_cellInstanceBufferID != 0 && m_cellGPU.vaoID != 0)
    {
        SelectCellUpdater(m_useGpuCellUpdater);
    }
}

CMyApp::~CMyApp()
{
}

void CMyApp::SetupDebugCallback()
{
    GLint context_flags;
    glGetIntegerv(GL_CONTEXT_FLAGS, &context_flags);
    if (context_flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
        glDebugMessageControl(GL_DONT_CARE, GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR, GL_DONT_CARE, 0, nullptr, GL_FALSE);
        glDebugMessageCallback(SDL_GLDebugMessageCallback, nullptr);
    }
}

void CMyApp::InitShaders()
{
    m_programID = glCreateProgram();
    AttachShader(m_programID, GL_VERTEX_SHADER, "Shaders/Vertex.vert");
    AttachShader(m_programID, GL_FRAGMENT_SHADER, "Shaders/Fragment.frag");
    LinkProgram(m_programID);
}

void CMyApp::CleanShaders()
{
    glDeleteProgram(m_programID);
}

void CMyApp::InitGeometry()
{
    const std::size_t maximumInstanceCount = m_gridWidth * m_gridHeight;
    const std::size_t maximumBufferElements =
        static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(glm::vec4);
    if (maximumInstanceCount >= maximumBufferElements)
    {
        throw std::length_error("The grid is too large for the instance-position buffer.");
    }
    glCreateBuffers(1, &m_cellInstanceBufferID);
    const glm::vec4 zeroPosition(0.0f);
    glNamedBufferData(
        m_cellInstanceBufferID,
        static_cast<GLsizeiptr>((maximumInstanceCount + 1) * sizeof(glm::vec4)),
        nullptr,
        GL_DYNAMIC_DRAW
    );
    glNamedBufferSubData(m_cellInstanceBufferID, 0, sizeof(zeroPosition), &zeroPosition);

    CreateGeometryMeshes();
}

void CMyApp::CleanGeometry()
{
    CleanOGLObject(m_gridGPU);
    CleanOGLObject(m_cellGPU);
    if (m_cellInstanceBufferID != 0)
    {
        glDeleteBuffers(1, &m_cellInstanceBufferID);
        m_cellInstanceBufferID = 0;
    }
}

GLuint CMyApp::CreateTexture(const char* imagePath)
{
    GLuint textureID;
    ImageRGBA image = ImageFromFile(imagePath);

    glCreateTextures(GL_TEXTURE_2D, 1, &textureID);
    glTextureStorage2D(
        textureID,
        NumberOfMIPLevels(image),
        GL_RGBA8,
        image.width,
        image.height
    );
    glTextureSubImage2D(
        textureID,
        0, 0, 0,
        image.width,
        image.height,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        image.data()
    );

    glGenerateTextureMipmap(textureID);
    return textureID;
}

void CMyApp::InitTextures()
{
    glCreateSamplers(1, &m_SamplerID);
    glSamplerParameteri(m_SamplerID, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glSamplerParameteri(m_SamplerID, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glSamplerParameteri(m_SamplerID, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glSamplerParameteri(m_SamplerID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    m_gridCellTextureID = CreateTexture("Assets/Grid_Cell_Texture.png");
    m_cellTextureID = CreateTexture("Assets/Cell_Texture.png");
}

void CMyApp::CleanTextures()
{
    glDeleteTextures(1, &m_cellTextureID);
    glDeleteTextures(1, &m_gridCellTextureID);
    glDeleteSamplers(1, &m_SamplerID);
}

bool CMyApp::Init()
{
    SetupDebugCallback();

    glClearColor(0.125f, 0.25f, 0.5f, 1.0f);

    InitShaders();
    InitGeometry();
    SelectCellUpdater(m_useGpuCellUpdater);
    InitTextures();

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    glEnable(GL_DEPTH_TEST);

    m_camera.SetView(
        glm::vec3(5000.0, 5000.0, 5000.0),  // eye
        glm::vec3(0.0, 0.0, 0.0),  // at
        glm::vec3(0.0, 1.0, 0.0) // up
    );

    m_cameraManipulator.SetStateFromCamera();

    return true;
}

void CMyApp::Clean()
{
    m_cellUpdater.reset();
    CleanShaders();
    CleanGeometry();
    CleanTextures();
}

void CMyApp::Update(const SUpdateInfo& updateInfo)
{
    m_ElapsedTimeInSec = updateInfo.ElapsedTimeInSec;
    m_cameraManipulator.Update(updateInfo.DeltaTimeInSec);

    const double cellUpdateDelta = std::min(
        static_cast<double>(updateInfo.DeltaTimeInSec),
        maximumCellUpdateDeltaInSeconds
    );
    m_cellUpdateAccumulator += cellUpdateDelta * m_cellUpdateSpeedMultiplier;
    while (m_cellUpdateAccumulator >= cellUpdateIntervalInSeconds)
    {
        m_cellUpdater->Advance();
        m_cellUpdateAccumulator -= cellUpdateIntervalInSeconds;
    }
}

void CMyApp::SetCommonUniforms()
{
    glUniformMatrix4fv(ul("viewProj"), 1, GL_FALSE, glm::value_ptr(m_camera.GetViewProj()));
    glUniform3fv( ul("cameraPosition"), 1, glm::value_ptr(m_camera.GetEye()));
}

void CMyApp::DrawObject(OGLObject& obj, const glm::mat4& world)
{
    glUniformMatrix4fv(ul("world"), 1, GL_FALSE, glm::value_ptr(world));
    glUniformMatrix4fv(ul("worldInvTransp"), 1, GL_FALSE, glm::value_ptr(glm::transpose(glm::inverse(world))));
    glBindVertexArray(obj.vaoID);
    glDrawElements(GL_TRIANGLES, obj.count, GL_UNSIGNED_INT, nullptr);
}

void CMyApp::Render()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(m_programID);

    SetCommonUniforms();

    glBindSampler(0, m_SamplerID);
    glBindTextureUnit(0, m_gridCellTextureID);
    DrawObject(m_gridGPU, glm::identity<glm::mat4>());

    glBindTextureUnit(0, m_cellTextureID);
    m_cellUpdater->Draw(m_cellGPU);

    glBindTextureUnit(0, 0);
    glBindSampler(0, 0);

    glBindVertexArray(0);
    glUseProgram(0);
}

void CMyApp::GenerateRandomInitialGrid()
{
    try
    {
        const std::size_t totalCells = m_gridWidth * m_gridHeight;
        const std::size_t minimumLiveCells = totalCells / 4 + (totalCells % 4 != 0);
        const std::size_t maximumLiveCells = (totalCells / 4) * 3 + (totalCells % 4) * 3 / 4;
        const std::size_t liveCellCount =
            minimumLiveCells + std::rand() % (maximumLiveCells - minimumLiveCells + 1);

        std::vector<std::uint32_t> newCellStates(m_initialGridCellStates.size(), 0);
        for (std::size_t generatedCells = 0; generatedCells < liveCellCount;)
        {
            const std::size_t row = std::rand() % m_gridHeight;
            const std::size_t column = std::rand() % m_gridWidth;
            std::uint32_t& cellWord = newCellStates[row * m_gridDataColumnCount + column / cellsPerWord];
            const std::uint32_t cellMask = std::uint32_t{1} << (column % cellsPerWord);
            if ((cellWord & cellMask) == 0)
            {
                cellWord |= cellMask;
                ++generatedCells;
            }
        }

        m_initialGridCellStates.swap(newCellStates);
        try
        {
            RecreateCellUpdater();
            m_cellUpdateAccumulator = 0.0;
        }
        catch (const std::exception&)
        {
            m_initialGridCellStates.swap(newCellStates);
            throw;
        }
    }
    catch (const std::exception& error)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not generate a random start: %s", error.what());
    }
}

void CMyApp::RenderGUI()
{
    int gridColumnCount = static_cast<int>(m_gridDataColumnCount);
    if (ImGui::SliderInt("Grid width (32-cell blocks)", &gridColumnCount, 1, 32))
    {
        SetGridDataColumnCount(static_cast<std::size_t>(gridColumnCount));
    }

    int gridRowCount = static_cast<int>(m_gridDataRowCount);
    if (ImGui::SliderInt("Grid height (32-cell blocks)", &gridRowCount, 1, 32))
    {
        SetGridDataRowCount(static_cast<std::size_t>(gridRowCount));
    }

    if (ImGui::Button("Generate random start"))
    {
        GenerateRandomInitialGrid();
    }

    ImGui::SliderFloat("Update speed", &m_cellUpdateSpeedMultiplier, 1.0f, 100.0f, "%.1fx");

    int selectedBackend = m_useGpuCellUpdater ? 1 : 0;
    if (ImGui::Combo("Cell update backend", &selectedBackend, backendLabels, 2))
    {
        try
        {
            SelectCellUpdater(selectedBackend == 1);
        }
        catch (const std::runtime_error& error)
        {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not select cell update backend: %s", error.what());
        }
    }

    if (m_cellUpdater)
    {
        ImGui::Text(
            "%s average: %.4f ms",
            m_cellUpdater->TimingDescription(),
            m_cellUpdater->AverageStepTimeMilliseconds()
        );
        if (m_useGpuCellUpdater)
        {
            ImGui::Text("CPU previous run average: %.4f ms", m_previousCpuStepTimeMilliseconds);
        }
        else
        {
            ImGui::Text("GPU previous run average: %.4f ms", m_previousGpuStepTimeMilliseconds);
        }
    }
}

void CMyApp::MouseMove(const SDL_MouseMotionEvent& mouse)
{
    m_cameraManipulator.MouseMove(mouse);
}

void CMyApp::MouseWheel(const SDL_MouseWheelEvent& wheel)
{
    m_cameraManipulator.MouseWheel(wheel);
}

void CMyApp::Resize(int width, int height)
{
    glViewport(0, 0, width, height);
    m_windowSize = glm::uvec2(width, height);
    m_camera.SetAspect(static_cast<float>(width) / height);
}
