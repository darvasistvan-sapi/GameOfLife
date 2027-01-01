#pragma once

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/transform.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

// GLEW
#include <GL/glew.h>

// SDL
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

// Utils
#include "Camera.h"
#include "CameraManipulator.h"
#include "CellUpdaters/CellUpdater.h"
#include "GLUtils.hpp"

struct SUpdateInfo
{
    float ElapsedTimeInSec = 0.0f;
    float DeltaTimeInSec   = 0.0f;
};

class CMyApp
{
public:
    CMyApp();
    ~CMyApp();

    bool Init();
    void Clean();

    void Update(const SUpdateInfo&);
    void Render();
    void RenderGUI();

    void MouseMove(const SDL_MouseMotionEvent&);
    void MouseWheel(const SDL_MouseWheelEvent&);
    void Resize(int, int);

    void SetGridDataColumnCount(std::size_t columnNumber);
    void SetGridDataRowCount(std::size_t rowNumber);

protected:
    void SetupDebugCallback();

    void ResizeGridData();
    void ResizeGridGeometry();
    void CreateGeometryMeshes();
    void SelectCellUpdater(bool useGpu);
    void RecreateCellUpdater();
    void GenerateRandomInitialGrid();
    CellGridInfo GetCellGridInfo() const;

    float m_ElapsedTimeInSec = 0.0f;

    glm::uvec2 m_windowSize = glm::uvec2(0, 0);

    // Camera
    Camera m_camera;
    CameraManipulator m_cameraManipulator;

    //
    // OpenGL
    // 

    // Shaders
    GLuint m_programID = 0;

    void InitShaders();
    void CleanShaders();

    // Geometries
    OGLObject m_gridGPU;
    OGLObject m_cellGPU;
    GLuint m_cellInstanceBufferID = 0;
    std::size_t m_gridDataColumnCount = 0;
    std::size_t m_gridDataRowCount = 0;
    std::size_t m_gridCellColumnCount = 0;
    std::size_t m_gridRowCount = 0;
    double m_cellUpdateAccumulator = 0.0;
    float m_cellUpdateSpeedMultiplier = 1.0f;
    glm::vec2 m_firstGridPosition;
    float m_cellCenterHeight;
    std::vector<std::uint32_t> m_initialGridCellStates;
    std::unique_ptr<CellUpdater> m_cellUpdater;
    bool m_useGpuCellUpdater = false;
    double m_previousCpuStepTimeMilliseconds = 0.0;
    double m_previousGpuStepTimeMilliseconds = 0.0;

    void SetCommonUniforms();
    void DrawObject(OGLObject& obj, const glm::mat4& world);

    void InitGeometry();
    void CleanGeometry();

    // Textures
    GLuint m_SamplerID = 0;
    GLuint m_cellTextureID;
    GLuint m_gridCellTextureID;

    GLuint CreateTexture(const char* imagePath);
    void InitTextures();
    void CleanTextures();
};