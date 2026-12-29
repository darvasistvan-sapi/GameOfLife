#include "GLUtils.hpp"

#include <stdio.h>
#include <string>
#include <iostream>
#include <fstream>

#include <SDL3_image/SDL_image.h>

/* 

 Based on http://www.opengl-tutorial.org/.
*/

static void loadShaderCode( std::string& shaderCode, const std::filesystem::path& _fileName )
{
    // Load shader code from _fileName.
    shaderCode = "";

    // Open _fileName.
    std::ifstream shaderStream( _fileName );
    if ( !shaderStream.is_open() )
    {
        SDL_LogMessage( SDL_LOG_CATEGORY_ERROR,
                        SDL_LOG_PRIORITY_ERROR,
                        "Error while opening shader code file %s!", _fileName.string().c_str());
        return;
    }

    // Read the file contents into shaderCode.
    std::string line = "";
    while ( std::getline( shaderStream, line ) )
    {
        shaderCode += line + "\n";
    }

    shaderStream.close();
}

GLuint AttachShader( const GLuint programID, GLenum shaderType, const std::filesystem::path& _fileName )
{
    // Load shader code from _fileName.
    std::string shaderCode;
    loadShaderCode( shaderCode, _fileName );

    return AttachShaderCode( programID, shaderType, shaderCode );
}

GLuint AttachShaderCode( const GLuint programID, GLenum shaderType, std::string_view shaderCode )
{
    if (programID == 0)
    {
        SDL_LogMessage(SDL_LOG_CATEGORY_ERROR,
                        SDL_LOG_PRIORITY_ERROR,
                        "Program needs to be inited before loading!");
        return 0;
    }

    // Create the shader.
    GLuint shaderID = glCreateShader( shaderType );

    // Attach the source code to the shader.
    const char* sourcePointer = shaderCode.data();
    GLint sourceLength = static_cast<GLint>( shaderCode.length() );

    glShaderSource( shaderID, 1, &sourcePointer, &sourceLength );

    // Compile the shader.
    glCompileShader( shaderID );

    // Check whether compilation succeeded.
    GLint result = GL_FALSE;
    int infoLogLength;

    // Retrieve the compilation status.
    glGetShaderiv( shaderID, GL_COMPILE_STATUS, &result );
    glGetShaderiv( shaderID, GL_INFO_LOG_LENGTH, &infoLogLength );

    if ( GL_FALSE == result || infoLogLength != 0 )
    {
        // Retrieve and print the error message.
        std::string ErrorMessage( infoLogLength, '\0' );
        glGetShaderInfoLog( shaderID, infoLogLength, NULL, ErrorMessage.data() );

        SDL_LogMessage( SDL_LOG_CATEGORY_ERROR,
                        ( result ) ? SDL_LOG_PRIORITY_WARN : SDL_LOG_PRIORITY_ERROR,
                        "[glCompileShader]: %s", ErrorMessage.data() );
    }

    // Attach the shader to the program.
    glAttachShader( programID, shaderID );

    return shaderID;

}

void LinkProgram( const GLuint programID, bool OwnShaders )
{
    // Link the shaders, matching their inputs and outputs.
    glLinkProgram( programID );

    // Check whether linking succeeded.
    GLint infoLogLength = 0, result = 0;

    glGetProgramiv( programID, GL_LINK_STATUS, &result );
    glGetProgramiv( programID, GL_INFO_LOG_LENGTH, &infoLogLength );
    if ( GL_FALSE == result || infoLogLength != 0 )
    {
        std::string ErrorMessage( infoLogLength, '\0' );
        glGetProgramInfoLog( programID, infoLogLength, nullptr, ErrorMessage.data() );
        SDL_LogMessage( SDL_LOG_CATEGORY_ERROR,
                        ( result ) ? SDL_LOG_PRIORITY_WARN : SDL_LOG_PRIORITY_ERROR,
                        "[glLinkProgram]: %s", ErrorMessage.data() );
    }

    // In this case, the shader objects belong to the program and can be marked for deletion.
    // According to the specification (https://registry.khronos.org/OpenGL-Refpages/gl4/html/glDeleteShader.xhtml),
    // shader objects are deleted only after they are no longer attached to any program.
    // They are therefore deleted when the program object is deleted.
    if ( OwnShaders )
    {
        // Retrieve the shader objects attached to the program...
        GLint attachedShaders = 0;
        glGetProgramiv( programID, GL_ATTACHED_SHADERS, &attachedShaders );
        std::vector<GLuint> shaders( attachedShaders );

        glGetAttachedShaders( programID, attachedShaders, nullptr, shaders.data() );

        // ...and mark them for deletion.
        for ( GLuint shader : shaders )
        {
            glDeleteShader( shader );
        }

    }
}

static inline ImageRGBA::TexelRGBA* get_image_row( ImageRGBA& image, int rowIndex )
{
    return &image.texelData[  rowIndex * image.width ];
}

static void invert_image_RGBA(ImageRGBA& image)
{
    int height_div_2 = image.height / 2;


    for ( int index = 0; index < height_div_2; index++ )
    {
        std::uint32_t* lower_data  =reinterpret_cast<std::uint32_t*>(get_image_row( image, index) );
        std::uint32_t* higher_data =reinterpret_cast<std::uint32_t*>(get_image_row( image, image.height - 1 - index ) );

        for ( unsigned int rowIndex = 0; rowIndex < image.width; rowIndex++ )
        {
            lower_data[ rowIndex ] ^= higher_data[ rowIndex ];
            higher_data[ rowIndex ] ^= lower_data[ rowIndex ];
            lower_data[ rowIndex ] ^= higher_data[ rowIndex ];
        }
    }
}

GLsizei NumberOfMIPLevels( const ImageRGBA& image )
{
    GLsizei targetlevel = 1;
    unsigned int index = std::max( image.width, image.height );

    while (index >>= 1) ++targetlevel;

    return targetlevel;
}

[[nodiscard]] ImageRGBA ImageFromFile( const std::filesystem::path& fileName, bool needsFlip )
{
    ImageRGBA img;

    // Load the image.
    std::unique_ptr<SDL_Surface, decltype( &SDL_DestroySurface )> loaded_img( IMG_Load( fileName.string().c_str() ), SDL_DestroySurface );
    if ( !loaded_img )
    {
        SDL_LogMessage( SDL_LOG_CATEGORY_ERROR, 
                        SDL_LOG_PRIORITY_ERROR,
                        "[ImageFromFile] Error while loading image file: %s", fileName.string().c_str());
        return img;
    }

    // SDL stores colors as Uint32 values, so byte order matters.
#if SDL_BYTEORDER == SDL_LIL_ENDIAN
    SDL_PixelFormat format = SDL_PIXELFORMAT_ABGR8888;
#else
    SDL_PixelFormat format = SDL_PIXELFORMAT_RGBA8888;
#endif

    // Convert to 32-bit RGBA if necessary.
    std::unique_ptr<SDL_Surface, decltype( &SDL_DestroySurface )> formattedSurf( SDL_ConvertSurface( loaded_img.get(), format ), SDL_DestroySurface );

    if (!formattedSurf)
    {
        SDL_LogMessage( SDL_LOG_CATEGORY_ERROR, 
                        SDL_LOG_PRIORITY_ERROR,
                        "[ImageFromFile] Error while processing texture");
        return img;
    }

    // Copy the SDL surface into ImageRGBA.
    img.Assign( reinterpret_cast<const std::uint32_t*>(formattedSurf->pixels), formattedSurf->w, formattedSurf->h );

    // Convert from SDL coordinates (0, 0) at the top-left to OpenGL texture coordinates (0, 0) at the bottom-left.

    if ( needsFlip ) invert_image_RGBA( img );

    return img;
}

void CleanOGLObject( OGLObject& ObjectGPU )
{
    glDeleteBuffers(1,      &ObjectGPU.vboID);
    ObjectGPU.vboID = 0;
    glDeleteBuffers(1,      &ObjectGPU.iboID);
    ObjectGPU.iboID = 0;
    glDeleteVertexArrays(1, &ObjectGPU.vaoID);
    ObjectGPU.vaoID = 0;
}

// Intersect a ray with a plane.
bool HitPlane(const Ray& ray, const glm::vec3& planeQ, const glm::vec3& planeI, const glm::vec3& planeJ, Intersection& result)
{
    // Parametric plane equation: planeQ + u * planeI + v * planeJ.
    glm::mat3 A(-ray.direction, planeI, planeJ);
    glm::vec3 B = ray.origin - planeQ;

    if (fabsf(glm::determinant(A)) < 1e-6) return false;
    glm::vec3 X = glm::inverse(A) * B;

    if (X.x < 0.0) {
        return false;
    }
    result.t = X.x;
    result.uv.x = X.y;
    result.uv.y = X.z;

    result.position = ray.origin + result.t * ray.direction;

    return true;
}

// Intersect a ray with a sphere.
bool HitSphere(const Ray& ray, const glm::vec3& sphereCenter, float sphereRadius, Intersection& result)
{
    glm::vec3 p_m_c = ray.origin - sphereCenter;
    float a = glm::dot(ray.direction, ray.direction);
    float b = 2.0f * glm::dot(ray.direction, p_m_c);
    float c = glm::dot(p_m_c, p_m_c) - sphereRadius * sphereRadius;

    float discriminant = b * b - 4.0f * a * c;

    if (discriminant < 0.0f)
    {
        return false;
    }

    float sqrtDiscriminant = sqrtf(discriminant);

    // Since 2*a and sqrt(D) are positive, t0 is less than t1.
    float t0 = (-b - sqrtDiscriminant) / (2.0f * a);
    float t1 = (-b + sqrtDiscriminant) / (2.0f * a);

    if (t1 < 0.0f) // Since t0 < t1, t0 is also negative if t1 is negative.
    {
        return false;
    }

    if (t0 < 0.0f)
    {
        result.t = t1;
    }
    else
    {
        result.t = t0;
    }

    result.position = ray.origin + result.t * ray.direction;

    return true;
}