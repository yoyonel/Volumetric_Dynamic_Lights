/**********************************************************************\
* AUTHOR : HILLAIRE Sébastien
*
* MAIL   : hillaire_sebastien@yahoo.fr
* SITE   : sebastien.hillaire.free.fr
*
*	You are free to totally or partially use this file/code.
* If you do, please credit me in your software or demo and leave this
* note.
*	Share your work and your ideas as much as possible!
\*********************************************************************/

#ifndef GPUSHADER
#define GPUSHADER

#ifdef __linux__
#include <GL/glew.h>

#include <GL/glut.h>
#else
#include <glew/glew.h>

#include <glut/glut.h>
#endif

// Shader type
enum ShaderType {
    GPU_VERTEX_SHADER = GL_VERTEX_SHADER,
    GPU_FRAGMENT_SHADER = GL_FRAGMENT_SHADER,
    GPU_GEOMETRY_SHADER = GL_GEOMETRY_SHADER
};

/**
 * This class represent a vertex or fragment shader.
 *
 * @author Hillaire Sébastien
 */
class GPUShader {
   private:
    /**
     *	Copy constructor forbidden
     */
    GPUShader(GPUShader&);

    /**
     *	The shader id
     */
    GLuint id;
    /**
     *	The shader type
     */
    ShaderType shaderType;

   public:
    /**
     *	Constructor
     *
     * @param shaderType : this shader type
     */
    explicit GPUShader(ShaderType shaderType);
    /**
     *	Destructor
     */
    ~GPUShader();

    /**
     *	Use to compile this shader in memory
     *
     * @param program : the source program string
     */
    void compile(const char* program);
    /**
     *	Unload this shader from the memory
     */
    void unload();

    /**
     *	Give this shader id.
     *
     * @return the id
     */
    GLuint getID();
    /**
     *	Return the compile status
     *
     * @return true if the shader is compiled, false if an error occurred during compilation
     */
    bool getCompileStatus();
    /**
     *	Return the shader type.
     *
     * @return the shader type
     */
    ShaderType getShaderType();
};

#endif
