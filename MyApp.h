#pragma once

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/transform.hpp>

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

protected:
	void SetupDebugCallback();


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
	OGLObject m_cellGPU;

	void SetCommonUniforms();
	void DrawObject(OGLObject& obj, const glm::mat4& world);

	void InitGeometry();
	void CleanGeometry();

	// Textures
	GLuint m_SamplerID = 0;
	GLuint m_cellTextureID;

	GLuint CreateTexture(const char* imagePath);
	void InitTextures();
	void CleanTextures();
};