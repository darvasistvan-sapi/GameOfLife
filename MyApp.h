#pragma once

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/transform.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

// GLEW
#include <GL/glew.h>

// SDL
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

// Utils
#include "Camera.h"
#include "CameraManipulator.h"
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

	void SetGridDataColumnCount(std::size_t columnCount);
	void SetGridDataRowCount(std::size_t rowCount);

protected:
	void SetupDebugCallback();

	void ResizeGridData();

	float m_ElapsedTimeInSec = 0.0f;

	glm::uvec2 m_windowSize = glm::uvec2(0, 0);

	// Kamera 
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
	GLsizei m_cellInstanceCount = 0;
	std::size_t m_gridDataColumnCount = 0;
	std::size_t m_gridDataRowCount = 0;
	std::size_t m_gridWidth = 0;
	std::size_t m_gridHeight = 0;
	double m_cellUpdateAccumulator = 0.0;
	glm::vec2 m_firstGridPosition;
	float m_cellCenterHeight;
	std::vector<std::uint64_t> m_gridCellStates;
	std::vector<glm::vec3> m_cellInstancePositions;

	std::uint64_t CellUpdate(std::size_t row, std::size_t wordX) const;
	void UpdateCellStates();

	void SetCommonUniforms();
	void DrawObject(OGLObject& obj, const glm::mat4& world);
	void DrawInstancedObject(OGLObject& obj, const glm::mat4& world, GLsizei instanceCount, GLuint baseInstance);

	void InitGeometry();
	void DrawCells();
	void CleanGeometry();

	// Textures
	GLuint m_SamplerID = 0;
	GLuint m_cellTextureID;
	GLuint m_gridCellTextureID;

	GLuint CreateTexture(const char* imagePath);
	void InitTextures();
	void CleanTextures();
};