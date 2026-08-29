cmake_minimum_required(VERSION 3.15)
project(OpenGLRenderer CXX)

set(OPENGL_SRC
	AppUI.cpp
	Camera3D.cpp
	Config.cpp
	CubeBufferObject.cpp
	FrameBufferObject.cpp
	Frustum.cpp
	GpuTimerQuery.cpp
	OGLShapes.cpp
	OGLStateMachine.cpp
	OrientPos.cpp
	PipelineRenderer.cpp
	Scene.cpp
	TextureProjection.cpp
	TextureProjectionOrtho.cpp	
)

set(OPENGL_H
	AppUI.h
	Camera3D.h
	Config.h
	CubeBufferObject.h
	FrameBufferObject.h
	Frustum.h
	GpuTimerQuery.h
	OGLShapes.h
	OGLStateMachine.h
	OrientPos.h
	PipelineRenderer.h
	Scene.h
	TextureProjection.h
	TextureProjectionOrtho.h
)

add_subdirectory(MathLib)
add_subdirectory(ShaderManager)
add_subdirectory(TextureManager)

add_library(
	OpenGLRenderer
	${OPENGL_SRC} 
	${OPENGL_H}
)

target_link_libraries(
	OpenGLRenderer
	PUBLIC
	MathLib
	TextureManager
	ShaderManager
	imgui
	OpenGL::GL
	OpenGL::GLU
	GLEW::GLEW
	GLUT::GLUT
)

target_include_directories(OpenGLRenderer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../deps/imgui ${CMAKE_CURRENT_SOURCE_DIR}/../deps/stb)