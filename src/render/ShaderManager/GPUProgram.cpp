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

#include "render/ShaderManager/GPUProgram.h"

#include <iostream>

GPUProgram::GPUProgram()
    : id(0), vertexShader(GPU_VERTEX_SHADER), fragmentShader(GPU_FRAGMENT_SHADER), geometryShader(nullptr) {
    this->id = glCreateProgram();
}

GPUProgram::~GPUProgram() {
    this->unload();
}

GPUProgram::GPUProgram(GPUProgram&)
    : id(0), vertexShader(GPU_VERTEX_SHADER), fragmentShader(GPU_FRAGMENT_SHADER), geometryShader(nullptr) {
    // not used
}

bool GPUProgram::load(const char* vertexProgram, const char* fragmentProgram, const char* geometryProgram,
                      int GS_inputPrimitiveType, int GS_outputPrimitiveType, int GS_maxVerticesOut) {
    (void)GS_inputPrimitiveType;
    (void)GS_outputPrimitiveType;
    (void)GS_maxVerticesOut;

    // load vertex shader
    this->vertexShader.compile(vertexProgram);
    if (vertexShader.getCompileStatus())
        glAttachShader(this->id, vertexShader.getID());
    else
        return false;

    // load fragment program
    this->fragmentShader.compile(fragmentProgram);
    if (fragmentShader.getCompileStatus())
        glAttachShader(this->id, fragmentShader.getID());
    else
        return false;

    if (geometryProgram != nullptr) {
        return false;
    }

    // linking
    glLinkProgram(this->id);

    GLint linkStatus;
    glGetProgramiv(this->id, GL_LINK_STATUS, &linkStatus);
    if (linkStatus == GL_FALSE) {
        int maxLength = 0;
        glGetProgramiv(this->id, GL_INFO_LOG_LENGTH, &maxLength);

        char* pInfoLog = new char[maxLength];
        int length = 0;
        glGetProgramInfoLog(this->id, maxLength, &length, pInfoLog);
        std::cout << "Error, GPU program using '" << vertexProgram << "' and '" << fragmentProgram
                  << "', link failed : " << std::endl
                  << pInfoLog << std::endl;
        delete[] pInfoLog;
        return false;
    }

    return true;
}

void GPUProgram::unload() {
    vertexShader.unload();
    fragmentShader.unload();
    if (geometryShader != nullptr) {
        geometryShader->unload();
        glDetachShader(this->id, geometryShader->getID());
    }
    glDetachShader(this->id, vertexShader.getID());
    glDetachShader(this->id, fragmentShader.getID());
    if (this->id != 0) {
        glDeleteProgram(this->id);
        this->id = 0;
    }
}

void GPUProgram::bindGPUProgram() const {
    glUseProgram(this->id);
}

void GPUProgram::unbindGPUProgram() {
    glUseProgram(0);
}

GLuint GPUProgram::getUniformLocation(const char* uniformName) const {
    glUseProgram(this->id);
    GLint ret = glGetUniformLocation(this->id, uniformName);
    glUseProgram(0);
    return ret >= 0 ? static_cast<GLuint>(ret) : 0;
}

void GPUProgram::setTextureToUniform(GLuint uniformLocation, GLuint textureUnit) {
    glUniform1i(static_cast<GLint>(uniformLocation), static_cast<GLint>(textureUnit));
}

GLuint GPUProgram::getID() const {
    return this->id;
}
