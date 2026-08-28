cmake_minimum_required(VERSION 3.15)
project(ShaderManager CXX)

set(SHADERMANAGER_SRC
	GPUProgram.cpp
	GPUProgramManager.cpp
	GPUShader.cpp
)

set(SHADERMANAGER_H
	GPUProgram.h
	GPUProgramManager.h
	GPUShader.h
)

add_library(
	ShaderManager
	${SHADERMANAGER_SRC} 
	${SHADERMANAGER_H}
)

target_link_libraries(
	ShaderManager
	PUBLIC
	OpenGL::GL
	GLEW::GLEW
)

target_include_directories(ShaderManager PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})