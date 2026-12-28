#include "MyApp.h"
#include "ObjParser.h"
#include "SDL_GLDebugMessageCallback.h"

#include <imgui.h>
#include <algorithm>
#include <bit>
#include <stdexcept>

#include "GeometryUtils.h"

using namespace std;

namespace
{
	constexpr std::size_t cellsPerWord = 64;
	constexpr float gridCellSize = 50.0f;
	constexpr double cellUpdateIntervalInSeconds = 1.0;
}

CMyApp::CMyApp() :
	m_cameraManipulator(m_camera)
{
	m_gridDataColumnCount = 2;
	m_gridDataRowCount = 2;

	m_cellCenterHeight = gridCellSize / 2.0 + 1.0;
	ResizeGridData();
	m_gridCellStates[11] |= std::uint64_t{1} << 5;
	m_gridCellStates[13] |= std::uint64_t{1} << 4;
	m_gridCellStates[13] |= std::uint64_t{1} << 5;
	m_gridCellStates[13] |= std::uint64_t{1} << 6;
}

void CMyApp::SetGridDataColumnCount(std::size_t dataColumnCount)
{
	m_gridDataColumnCount = dataColumnCount;
	ResizeGridData();
}

void CMyApp::SetGridDataRowCount(std::size_t dataRowCount)
{
	m_gridDataRowCount = dataRowCount;
	ResizeGridData();
}

void CMyApp::ResizeGridData()
{
	const std::size_t oldColumnCount = m_gridWidth / cellsPerWord;
	const std::size_t oldRowCount = m_gridHeight;
	const std::size_t newGridWidth = m_gridDataColumnCount * cellsPerWord;
	const std::size_t newGridHeight = m_gridDataRowCount * cellsPerWord;
	std::vector<std::uint64_t> resizedGrid(m_gridDataColumnCount * newGridHeight, 0);

	m_firstGridPosition = glm::vec2(
		(0.5f - static_cast<float>(newGridWidth) / 2.0f) * gridCellSize,
		(0.5f - static_cast<float>(newGridHeight) / 2.0f) * gridCellSize);

	const std::size_t rowsToPreserve = std::min(oldRowCount, newGridHeight);
	const std::size_t columnsToPreserve = std::min(oldColumnCount, m_gridDataColumnCount);
	for (std::size_t row = 0; row < rowsToPreserve; ++row)
	{
		for (std::size_t column = 0; column < columnsToPreserve; ++column)
		{
			resizedGrid[row * m_gridDataColumnCount + column] =
				m_gridCellStates[row * oldColumnCount + column];
		}
	}

	m_gridWidth = newGridWidth;
	m_gridHeight = newGridHeight;
	m_gridCellStates.swap(resizedGrid);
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
	glCreateBuffers(1, &m_cellInstanceBufferID);
	const glm::vec3 zeroPosition(0.0f);
	glNamedBufferData(
		m_cellInstanceBufferID,
		sizeof(zeroPosition),
		&zeroPosition,
		GL_DYNAMIC_DRAW);

	const std::initializer_list<VertexAttributeDescriptor> vertexAttributeList =
	{
		{ 0, offsetof(Vertex, position), 3, GL_FLOAT },
		{ 1, offsetof(Vertex, normal), 3, GL_FLOAT },
		{ 2, offsetof(Vertex, texcoord), 2, GL_FLOAT },
		{ 3, 0, 3, GL_FLOAT, 1, m_cellInstanceBufferID, static_cast<GLsizei>(sizeof(glm::vec3)), 1 },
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

void CMyApp::DrawCells()
{
	m_cellInstancePositions.clear();
	m_cellInstancePositions.emplace_back(0.0f);

	for (std::size_t y = 0; y < m_gridHeight; ++y)
	{
		for (std::size_t wordX = 0; wordX < m_gridDataColumnCount; ++wordX)
		{
			const std::size_t wordIndex = y * m_gridDataColumnCount + wordX;
			std::uint64_t liveCells = m_gridCellStates[wordIndex];
			while (liveCells != 0)
			{
				const std::size_t lowestOneBitIndex = static_cast<std::size_t>(std::countr_zero(liveCells));
				const std::size_t x = wordX * cellsPerWord + lowestOneBitIndex;

				const float cellX = static_cast<float>(x) * gridCellSize + m_firstGridPosition.x;
				const float cellZ = static_cast<float>(y) * gridCellSize + m_firstGridPosition.y;
				m_cellInstancePositions.emplace_back(cellX, m_cellCenterHeight, cellZ);

				// Set the lowest 1 bit to 0
				liveCells &= liveCells - 1;
			}
		}
	}

	m_cellInstanceCount = static_cast<GLsizei>(m_cellInstancePositions.size() - 1);
	glNamedBufferData(
		m_cellInstanceBufferID,
		static_cast<GLsizeiptr>(m_cellInstancePositions.size() * sizeof(glm::vec3)),
		m_cellInstancePositions.data(),
		GL_DYNAMIC_DRAW);
	DrawInstancedObject(m_cellGPU, glm::identity<glm::mat4>(), m_cellInstanceCount, 1);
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
	CleanShaders();
	CleanGeometry();
	CleanTextures();
}

void CMyApp::Update(const SUpdateInfo& updateInfo)
{
	m_ElapsedTimeInSec = updateInfo.ElapsedTimeInSec;
	m_cameraManipulator.Update(updateInfo.DeltaTimeInSec);

	m_cellUpdateAccumulator += updateInfo.DeltaTimeInSec;
	while (m_cellUpdateAccumulator >= cellUpdateIntervalInSeconds)
	{
		UpdateCellStates();
		m_cellUpdateAccumulator -= cellUpdateIntervalInSeconds;
	}
}

std::uint64_t CMyApp::CellUpdate(std::size_t row, std::size_t wordX) const
{
	const std::size_t previousRow = row == 0 ? m_gridHeight - 1 : row - 1;
	const std::size_t nextRow = row + 1 == m_gridHeight ? 0 : row + 1;
	const std::size_t previousWordX = wordX == 0 ? m_gridDataColumnCount - 1 : wordX - 1;
	const std::size_t nextWordX = wordX + 1 == m_gridDataColumnCount ? 0 : wordX + 1;

	const auto getWord = [this](std::size_t wordRow, std::size_t wordColumn)
	{
		return m_gridCellStates[wordRow * m_gridDataColumnCount + wordColumn];
	};
	const auto shiftLeft = [](std::uint64_t word, std::uint64_t previousWord)
	{
		return (word << 1) | (previousWord >> (cellsPerWord - 1));
	};
	const auto shiftRight = [](std::uint64_t word, std::uint64_t nextWord)
	{
		return (word >> 1) | (nextWord << (cellsPerWord - 1));
	};

	const std::uint64_t above = getWord(previousRow, wordX);
	const std::uint64_t aboveLeft = shiftLeft(above, getWord(previousRow, previousWordX));
	const std::uint64_t aboveRight = shiftRight(above, getWord(previousRow, nextWordX));
	const std::uint64_t current = getWord(row, wordX);
	const std::uint64_t currentLeft = shiftLeft(current, getWord(row, previousWordX));
	const std::uint64_t currentRight = shiftRight(current, getWord(row, nextWordX));
	const std::uint64_t below = getWord(nextRow, wordX);
	const std::uint64_t belowLeft = shiftLeft(below, getWord(nextRow, previousWordX));
	const std::uint64_t belowRight = shiftRight(below, getWord(nextRow, nextWordX));

	std::uint64_t ones = 0;
	std::uint64_t twos = 0;
	std::uint64_t fours = 0;
	std::uint64_t eights = 0;
	const auto addNeighbors = [&](std::uint64_t neighbors)
	{
		const std::uint64_t carryToTwos = ones & neighbors;
		ones ^= neighbors;
		const std::uint64_t carryToFours = twos & carryToTwos;
		twos ^= carryToTwos;
		const std::uint64_t carryToEights = fours & carryToFours;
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

	const std::uint64_t exactlyTwo = ~ones & twos & ~fours & ~eights;
	const std::uint64_t exactlyThree = ones & twos & ~fours & ~eights;
	return exactlyThree | (current & exactlyTwo);
}

void CMyApp::UpdateCellStates()
{
	if (m_gridDataColumnCount == 0 || m_gridHeight == 0)
	{
		return;
	}

	std::vector<std::uint64_t> nextGrid(m_gridCellStates.size());
	for (std::size_t row = 0; row < m_gridHeight; ++row)
	{
		for (std::size_t wordX = 0; wordX < m_gridDataColumnCount; ++wordX)
		{
			nextGrid[row * m_gridDataColumnCount + wordX] = CellUpdate(row, wordX);
		}
	}
	m_gridCellStates.swap(nextGrid);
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

void CMyApp::DrawInstancedObject(OGLObject& obj, const glm::mat4& world, GLsizei instanceCount, GLuint baseInstance)
{
	glUniformMatrix4fv(ul("world"), 1, GL_FALSE, glm::value_ptr(world));
	glUniformMatrix4fv(ul("worldInvTransp"), 1, GL_FALSE, glm::value_ptr(glm::transpose(glm::inverse(world))));
	glBindVertexArray(obj.vaoID);
	glDrawElementsInstancedBaseInstance(GL_TRIANGLES, obj.count, GL_UNSIGNED_INT, nullptr, instanceCount, baseInstance);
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
	DrawCells();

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
