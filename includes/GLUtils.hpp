#pragma once

#include <filesystem>
#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

/* 

 Based on http://www.opengl-tutorial.org/.
*/

// Helper types

struct VertexPosColor
{
    glm::vec3 position;
    glm::vec3 color;
};

struct VertexPosTex
{
    glm::vec3 position;
    glm::vec2 texcoord;
};

struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texcoord;
};

struct ImageRGBA
{
    typedef glm::u8vec4 TexelRGBA;

    static_assert( sizeof( TexelRGBA ) == sizeof( std::uint32_t ) );


    std::vector<TexelRGBA> texelData;
    unsigned int width           = 0;
    unsigned int height           = 0;

    bool Allocate( unsigned int _width, unsigned int _height )
    {
        width = _width;
        height = _height;

        texelData.resize( width * height );

        return !texelData.empty();
    }

    bool Assign( const std::uint32_t* _TexelData, unsigned int _width, unsigned int _height )
    {
        width = _width;
        height = _height;

        const TexelRGBA* _data = reinterpret_cast<const TexelRGBA*>( _TexelData );

        texelData.assign( _data, _data + width * height );

        return !texelData.empty();
    }

    TexelRGBA GetTexel( unsigned int x, unsigned int y ) const
    {
        return texelData[y * width + x];
    }

    void SetTexel( unsigned int x, unsigned int y,const TexelRGBA& texel )
    {
        texelData[y * width + x] = texel;
    }

    const TexelRGBA* data() const
    {
        return texelData.data();
    }
};

template<typename VertexT>
struct MeshObject
{
    std::vector<VertexT> vertexArray;
    std::vector<GLuint>  indexArray;
};

struct OGLObject
{
    GLuint  vaoID = 0; // Vertex Array Object handle
    GLuint  vboID = 0; // Vertex Buffer Object handle
    GLuint  iboID = 0; // Index Buffer Object handle
    GLsizei count = 0; // Number of indices or vertices to draw
};


struct VertexAttributeDescriptor
{
    GLuint index = -1;
    GLuint strideInBytes = 0;
    GLint  numberOfComponents = 0;
    GLenum glType = GL_NONE;
    GLuint bindingIndex = 0;
    GLuint bufferID = 0;
    GLsizei bindingStrideInBytes = 0;
    GLuint bindingDivisor = 0;
};

// Helper functions

GLuint AttachShader( const GLuint programID, GLenum shaderType, const std::filesystem::path& _fileName );
GLuint AttachShaderCode( const GLuint programID, GLenum shaderType, std::string_view shaderCode );
void LinkProgram( const GLuint programID, bool OwnShaders = true );


template <typename VertexT>
[[nodiscard]] OGLObject CreateGLObjectFromMesh( const MeshObject<VertexT>& mesh, std::initializer_list<VertexAttributeDescriptor> vertexAttrDescList )
{
    OGLObject meshGPU = { 0 };


    // Create a new VBO.
    glCreateBuffers(1, &meshGPU.vboID);

    // Upload vertex data to the VBO.
    glNamedBufferData(meshGPU.vboID,    // Upload data to this VBO
                       mesh.vertexArray.size() * sizeof(VertexT),        // Number of bytes to upload
                       mesh.vertexArray.data(),    // Source address in system memory
                       GL_STATIC_DRAW);    // Data is not modified and is reused for drawing

    // Create and populate the index buffer.
    glCreateBuffers(1, &meshGPU.iboID);
    //glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, meshGPU.iboID);
    glNamedBufferData(meshGPU.iboID, mesh.indexArray.size() * sizeof(GLuint), mesh.indexArray.data(), GL_STATIC_DRAW);

    meshGPU.count = static_cast<GLsizei>(mesh.indexArray.size());

    // Create one VAO.
    glCreateVertexArrays(1, &meshGPU.vaoID);
    // Configure the newly created VAO.

    // Configure the attributes.
    for ( const auto& vertexAttrDesc: vertexAttrDescList )
    {
        const GLuint bufferID = vertexAttrDesc.bufferID == 0 ? meshGPU.vboID : vertexAttrDesc.bufferID;
        const GLsizei bindingStride = vertexAttrDesc.bindingStrideInBytes == 0
            ? static_cast<GLsizei>(sizeof(VertexT))
            : vertexAttrDesc.bindingStrideInBytes;
        glVertexArrayVertexBuffer(
            meshGPU.vaoID,
            vertexAttrDesc.bindingIndex,
            bufferID,
            0,
            bindingStride);
        glVertexArrayBindingDivisor(
            meshGPU.vaoID,
            vertexAttrDesc.bindingIndex,
            vertexAttrDesc.bindingDivisor);

        glEnableVertexArrayAttrib( meshGPU.vaoID, vertexAttrDesc.index ); // Enable the attribute
        glVertexArrayAttribBinding(
            meshGPU.vaoID,
            vertexAttrDesc.index,
            vertexAttrDesc.bindingIndex); // Select the source buffer binding

        switch ( vertexAttrDesc.glType )
        {
            
        case GL_FLOAT: // The attribute contains 32-bit floats
            glVertexArrayAttribFormat(
                meshGPU.vaoID,                          // VAO whose attribute is being configured
                vertexAttrDesc.index,                  // Attribute index
                vertexAttrDesc.numberOfComponents,      // Number of components
                vertexAttrDesc.glType,                  // Data type
                GL_FALSE,                              // Whether values are normalized
                vertexAttrDesc.strideInBytes       // Attribute offset within the vertex
            );
            break;
        case GL_UNSIGNED_INT: // The attribute contains unsigned integers
            glVertexArrayAttribIFormat(
                meshGPU.vaoID,                          // VAO whose attribute is being configured
                vertexAttrDesc.index,                  // Attribute index
                vertexAttrDesc.numberOfComponents,      // Number of components
                vertexAttrDesc.glType,                  // Data type
                vertexAttrDesc.strideInBytes       // Attribute offset within the vertex
            );
            break;
        case GL_DOUBLE: // The attribute contains doubles
            glVertexArrayAttribLFormat(
                meshGPU.vaoID,                          // VAO whose attribute is being configured
                vertexAttrDesc.index,                  // Attribute index
                vertexAttrDesc.numberOfComponents,      // Number of components
                vertexAttrDesc.glType,                  // Data type
                vertexAttrDesc.strideInBytes       // Attribute offset within the vertex
            );
            break;
        default: // Other integer attributes are assumed to use normalized values in [0, 1] or [-1, 1].
            glVertexArrayAttribFormat(
                meshGPU.vaoID,                          // VAO whose attribute is being configured
                vertexAttrDesc.index,                  // Attribute index
                vertexAttrDesc.numberOfComponents,      // Number of components
                vertexAttrDesc.glType,                  // Data type
                GL_TRUE,                              // Normalize values
                vertexAttrDesc.strideInBytes       // Attribute offset within the vertex
            );
            break;
        }

    }
    glVertexArrayElementBuffer( meshGPU.vaoID, meshGPU.iboID );

    return meshGPU;
}

void CleanOGLObject( OGLObject& ObjectGPU );

[[nodiscard]] ImageRGBA ImageFromFile( const std::filesystem::path& fileName, bool needsFlip = true );
GLsizei NumberOfMIPLevels( const ImageRGBA& );

// Get a uniform location from the specified program.
inline GLint ul( GLuint programID, const GLchar* uniformName ) noexcept
{
    // https://registry.khronos.org/OpenGL-Refpages/gl4/html/glGetUniformLocation.xhtml
    return glGetUniformLocation( programID, uniformName );
}
// Get a uniform location from the active program.
inline GLint ul(const GLchar* uniformName) noexcept
{
    GLint prog; glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    if (prog == 0) {
        glDebugMessageInsert(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_ERROR, 1, GL_DEBUG_SEVERITY_HIGH, -1, "Trying to get uniform location but no shader is active.");
        return -1;
    }
    return ul(prog, uniformName);
}


//
// Ray intersection functions
//

// Ray
struct Ray
{
    glm::vec3 origin; // Origin
    glm::vec3 direction; // Direction (not necessarily normalized)
};

// Intersection
struct Intersection
{
    glm::vec2 uv; // Plane parameters (u, v)
    glm::vec3 position; // Intersection position
    float t; // "Distance" from the ray origin
};

// Intersect a ray with a plane.
bool HitPlane( const Ray& ray, const glm::vec3& planeQ, const glm::vec3& planeI, const glm::vec3& planeJ, Intersection& result );

// Intersect a ray with a sphere.
bool HitSphere( const Ray& ray, const glm::vec3& sphereCenter, float sphereRadius, Intersection& result );
