cmake_minimum_required(VERSION 3.15)

project(Volumetric_Dynamic_Lights CXX C)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(VOLUMETRIC_DYNAMIC_LIGHTS_SRC
    main.cpp
)

set(VOLUMETRIC_DYNAMIC_LIGHTS_SHADERS
    Resources/Shaders/bilatDirBlur2.fp
    Resources/Shaders/bilatDirBlur.fp
    Resources/Shaders/composite.fp
    Resources/Shaders/depthDownSample.fp
    Resources/Shaders/downsample.fp
    Resources/Shaders/Shader.fp
    Resources/Shaders/temporalBlend.fp
    Resources/Shaders/temporalUpsampling.fp
    Resources/Shaders/VolumetricPointLight.fp
    Resources/Shaders/bilatDirBlur2.vp
    Resources/Shaders/bilatDirBlur.vp
    Resources/Shaders/composite.vp
    Resources/Shaders/depthDownSample.vp
    Resources/Shaders/downsample.vp
    Resources/Shaders/Shader.vp
    Resources/Shaders/temporalBlend.vp
    Resources/Shaders/temporalUpsampling.vp
    Resources/Shaders/VolumetricPointLight.vp
)

# Packages
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
find_package(GLEW REQUIRED)

# ImGui
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/deps/imgui)
set(IMGUI_SRC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glut.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp
)

add_library(imgui STATIC ${IMGUI_SRC})
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC GLUT::GLUT OpenGL::GL)

# Subdirectories
add_subdirectory(OpenGL)

# Executable
add_executable(
    Volumetric_Dynamic_Lights
    ${VOLUMETRIC_DYNAMIC_LIGHTS_SRC}
    ${VOLUMETRIC_DYNAMIC_LIGHTS_SHADERS}
)

target_link_libraries(
    Volumetric_Dynamic_Lights
    PRIVATE
    imgui
    OpenGLRenderer
    OpenGL::GL
    OpenGL::GLU
    GLUT::GLUT
    GLEW::GLEW
)

target_include_directories(
    Volumetric_Dynamic_Lights
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/OpenGL
    ${CMAKE_CURRENT_SOURCE_DIR}/OpenGL/MathLib
    ${CMAKE_CURRENT_SOURCE_DIR}/OpenGL/ShaderManager
    ${CMAKE_CURRENT_SOURCE_DIR}/OpenGL/TextureManager
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/stb
)

# Copy Resources directory to build directory so shaders are found when running
add_custom_command(
    TARGET Volumetric_Dynamic_Lights POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources
        $<TARGET_FILE_DIR:Volumetric_Dynamic_Lights>/Resources
)
