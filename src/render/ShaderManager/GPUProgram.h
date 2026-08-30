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

#ifndef GPUPROGRAM
#define GPUPROGRAM

#include "render/ShaderManager/GPUShader.h"
#include "stdlib.h"

/**
 *	This class represent a gpu program made of a vertex and a fragment shader.
 *	To better use this class, use the GPUProgramManager.
 *
 * @author Hillaire Sébastien
 */
class GPUProgram {
   private:
    /**
     *	the GPU program id
     */
    GLuint id;

    /**
     *	the vertex shader
     */
    GPUShader vertexShader;
    /**
     * the fragment shader
     */
    GPUShader fragmentShader;
    /**
     * the geometry shader
     */
    GPUShader* geometryShader;

    /**
     *	copy constructor not allowed
     */
    GPUProgram(GPUProgram&);

   public:
    /**
     *	Constructor
     *
     * @pre OpenGL context exist and OpenGL extensions has been loaded by GLEW.
     */
    GPUProgram();
    /**
     *	Destructor
     */
    ~GPUProgram();

    /**
     *	load a GPU program using shader sources.
     *
     * @param vertexProgram : the vertex shader source
     * @param fragmentProgram : the fragment shader source
     * @param geometryProgram : the geometry shader source
     * @param GS_inputPrimitiveType : geometry shader input primitive type
     * @param GS_outputPrimitiveType : geometry shader output primitive type
     * @param GS_maxVerticesOut : geometry shader max vertices out
     *
     * @return true if compilation and link succeed.
     */
    bool load(const char* vertexProgram, const char* fragmentProgram, const char* geometryProgram = NULL,
              int GS_inputPrimitiveType = 0, int GS_outputPrimitiveType = 0, int GS_maxVerticesOut = 0);
    /**
     *	Unload all shader and the program
     */
    void unload();

    /**
     *	Bind this GPU Program for rendering
     */
    void bindGPUProgram() const;
    /**
     *	Unbind the active GPU Program
     */
    static void unbindGPUProgram();

    /**
     *	Return the uniform location for a uniform variable
     *
     * @param uniformName : uniform variable name
     *
     * @return uniform location
     */
    GLuint getUniformLocation(const char* uniformName) const;

    /**
     *	Set a texture unit to a uniform sampler location
     */
    static void setTextureToUniform(GLuint uniformLocation, GLuint textureUnit);

    /**
     *	Return this GPU Program ID
     *
     * @return program id
     */
    GLuint getID() const;
};

#endif
