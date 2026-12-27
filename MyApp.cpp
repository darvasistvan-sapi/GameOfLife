#include "MyApp.h"
#include "ObjParser.h"
#include "SDL_GLDebugMessageCallback.h"

#include <imgui.h>

#include "GeometryUtils.h"

CMyApp::CMyApp() : m_cameraManipulator(m_camera)
{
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
	const std::initializer_list<VertexAttributeDescriptor> vertexAttributeList =
	{
		{ 0, offsetof(Vertex, position), 3, GL_FLOAT },
		{ 1, offsetof(Vertex, normal), 3, GL_FLOAT },
		{ 2, offsetof(Vertex, texcoord), 2, GL_FLOAT },
	};

	m_cellGPU = CreateGLObjectFromMesh(createCube(glm::vec3(0, 0, 0), glm::vec3(30, 30, 30)), vertexAttributeList);
}

void CMyApp::CleanGeometry()
{
	CleanOGLObject(m_cellGPU);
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

	m_cellTextureID = CreateTexture("Assets/Table_Cell_Texture.png");
}

void CMyApp::CleanTextures()
{
	glDeleteTextures(1, &m_cellTextureID);
	glDeleteSamplers(1, &m_SamplerID);
}

bool CMyApp::Init()
{
	SetupDebugCallback();

	glClearColor(0.125f, 0.25f, 0.5f, 1.0f);

	InitShaders();
	InitGeometry();
	InitTextures();

	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);

	glEnable(GL_DEPTH_TEST);

	m_camera.SetView(
		glm::vec3(0.0, 60.0, 150.0),  // eye
		glm::vec3(0.0, 0.0, 0.0),  // at
		glm::vec3(0.0, 1.0, 0.0) // up
	);

	m_cameraManipulator.SetStateFromCamera();

	return true;
}

void CMyApp::Clean()
{
	CleanShaders();
	CleanGeometry();
	CleanTextures();
}

void CMyApp::Update(const SUpdateInfo& updateInfo)
{
	m_ElapsedTimeInSec = updateInfo.ElapsedTimeInSec;
	m_cameraManipulator.Update(updateInfo.DeltaTimeInSec);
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

	glBindTextureUnit(0, m_cellTextureID);
	DrawObject(m_cellGPU, glm::identity<glm::mat4>());

	glBindTextureUnit(0, 0);
	glBindSampler(0, 0);

	glBindVertexArray(0);
	glUseProgram(0);
}

void CMyApp::RenderGUI()
{
	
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
