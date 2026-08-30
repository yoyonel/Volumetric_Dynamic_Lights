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

#include "render/ShaderManager/GPUShader.h"

#include <cstring>
#include <iostream>

#define FRAGMENT_PROGRAM_STRING "fragment_program"
#define VERTEX_PROGRAM_STRING "vertex_program"
#define GEOMETRY_PROGRAM_STRING "geometry_program"

static const char* getShaderTypeName(ShaderType type) {
    switch (type) {
        case GPU_GEOMETRY_SHADER:
            return GEOMETRY_PROGRAM_STRING;
        case GPU_VERTEX_SHADER:
            return VERTEX_PROGRAM_STRING;
        case GPU_FRAGMENT_SHADER:
        default:
            return FRAGMENT_PROGRAM_STRING;
    }
}

GPUShader::GPUShader(ShaderType shaderType) {
    this->shaderType = shaderType;
    this->id = glCreateShader(static_cast<GLenum>(shaderType));
}

GPUShader::~GPUShader() {
    this->unload();
}

GPUShader::GPUShader(GPUShader& other) : id(0), shaderType(other.shaderType) {
    // not used
}

void GPUShader::compile(const char* program) {
    // compile the shader
    GLint sourceLen = static_cast<GLint>(strlen(program));
    glShaderSource(this->id, 1, &program, &sourceLen);
    glCompileShader(this->id);

    if (!this->getCompileStatus()) {
        int maxLength = 0;
        glGetShaderiv(this->id, GL_INFO_LOG_LENGTH, &maxLength);
        char* pInfoLog = new char[maxLength];
        int length = 0;
        glGetShaderInfoLog(this->id, maxLength, &length, pInfoLog);
        std::cout << "Error, Shader compilation failed for " << getShaderTypeName(this->shaderType) << " :'" << this->id
                  << "' :" << std::endl
                  << std::endl
                  << pInfoLog << std::endl;
        delete[] pInfoLog;
    } else {
        int maxLength = 0;
        glGetShaderiv(this->id, GL_INFO_LOG_LENGTH, &maxLength);
        if (maxLength > 0) {
            char* pInfoLog = new char[maxLength];
            int length = 0;
            glGetShaderInfoLog(this->id, maxLength, &length, pInfoLog);
            if (length > 0) {
                std::cout << "Warning for " << getShaderTypeName(this->shaderType) << " :'" << this->id
                          << "' :" << pInfoLog << std::endl
                          << std::endl
                          << program << std::endl
                          << std::endl;
            }
            delete[] pInfoLog;
        }
    }
}

void GPUShader::unload() {
    if (this->id != 0) {
        glDeleteShader(this->id);
        this->id = 0;
    }
}

GLuint GPUShader::getID() {
    return this->id;
}

bool GPUShader::getCompileStatus() {
    int ret = 0;
    glGetShaderiv(this->id, GL_COMPILE_STATUS, &ret);
    return (ret == GL_TRUE);
}

ShaderType GPUShader::getShaderType() {
    return this->shaderType;
}
