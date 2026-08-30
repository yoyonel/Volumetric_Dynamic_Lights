#include "pipeline/PipelineRenderer.h"

#include <algorithm>
#include <cstdio>
#include <vector>

#include "render/OGLShapes.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

PipelineRenderer gPipelineRenderer;

PipelineRenderer::PipelineRenderer() {
    gPrevVPMatrix.identity();
    gPrevInvVP.identity();
}

PipelineRenderer::~PipelineRenderer() {
    shutdown();
}

bool PipelineRenderer::captureScreenshotPNG(const char* filepath, int width, int height) {
    const size_t rowSize = static_cast<size_t>(width) * 3;
    const size_t totalSize = rowSize * static_cast<size_t>(height);
    std::vector<unsigned char> pixels(totalSize);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    std::vector<unsigned char> flipped(totalSize);
    for (int y = 0; y < height; ++y) {
        const int srcRow = height - 1 - y;
        const unsigned char* srcPtr = pixels.data() + static_cast<size_t>(srcRow) * rowSize;
        unsigned char* dstPtr = flipped.data() + static_cast<size_t>(y) * rowSize;
        std::memcpy(dstPtr, srcPtr, rowSize);
    }

    return stbi_write_png(filepath, width, height, 3, flipped.data(), width * 3) != 0;
}

bool PipelineRenderer::dumpTexturePNG(const char* filepath, GLuint texId, int width, int height) {
    const size_t rowSize = static_cast<size_t>(width) * 3;
    const size_t totalSize = rowSize * static_cast<size_t>(height);
    std::vector<unsigned char> pixels(totalSize);
    glBindTexture(GL_TEXTURE_2D, texId);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    std::vector<unsigned char> flipped(totalSize);
    for (int y = 0; y < height; ++y) {
        const int srcRow = height - 1 - y;
        const unsigned char* srcPtr = pixels.data() + static_cast<size_t>(srcRow) * rowSize;
        unsigned char* dstPtr = flipped.data() + static_cast<size_t>(y) * rowSize;
        std::memcpy(dstPtr, srcPtr, rowSize);
    }

    return stbi_write_png(filepath, width, height, 3, flipped.data(), width * 3) != 0;
}

void PipelineRenderer::createFBOs(int w, int h, int resDiv) {
    releaseFBOs();

    const unsigned int colorBufferInternalFormat16F = GL_RGBA16F;
    const unsigned int colorBufferInternalFormatRGBA8 = GL_RGBA8;
    const unsigned int colorBufferSWRAP = GL_CLAMP_TO_EDGE;
    const unsigned int colorBufferTWRAP = GL_CLAMP_TO_EDGE;
    const unsigned int colorBufferFilterLinear = GL_LINEAR;
    const unsigned int colorBufferFilterNearest = GL_NEAREST;
    const unsigned int halfResDepthFormat = depthAsRGBA ? colorBufferInternalFormatRGBA8 : colorBufferInternalFormat16F;

    lpMainFBO = std::make_unique<FrameBufferObject>(static_cast<unsigned int>(w), static_cast<unsigned int>(h), 1,
                                                    &colorBufferInternalFormat16F, &colorBufferSWRAP, &colorBufferTWRAP,
                                                    &colorBufferFilterNearest, &colorBufferFilterNearest,
                                                    FBO_DepthBufferType_TEXTURE, GL_NEAREST, GL_NEAREST);
    int resolutionDiv = resDiv;
    if (resolutionDiv < 1) resolutionDiv = 1;
    int volW = std::max(1, w / resolutionDiv);
    int volH = std::max(1, h / resolutionDiv);

    for (int i = 0; i < 2; ++i) {
        lpVolumetricFBO[i] = std::make_unique<FrameBufferObject>(
            static_cast<unsigned int>(volW), static_cast<unsigned int>(volH), 1, &colorBufferInternalFormat16F,
            &colorBufferSWRAP, &colorBufferTWRAP, &colorBufferFilterLinear, &colorBufferFilterLinear,
            FBO_DepthBufferType_NONE);
        lpHalfResDepthFBO[i] = std::make_unique<FrameBufferObject>(
            static_cast<unsigned int>(volW), static_cast<unsigned int>(volH), 1, &halfResDepthFormat, &colorBufferSWRAP,
            &colorBufferTWRAP, &colorBufferFilterNearest, &colorBufferFilterNearest, FBO_DepthBufferType_NONE,
            GL_NEAREST, GL_NEAREST);

        lpVolumetricFBO[i]->enableRenderToColorAndDepth(0);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        lpHalfResDepthFBO[i]->enableRenderToColorAndDepth(0);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        lpTempHalfResColorFBO[i] = std::make_unique<FrameBufferObject>(
            static_cast<unsigned int>(volW), static_cast<unsigned int>(volH), 1, &colorBufferInternalFormat16F,
            &colorBufferSWRAP, &colorBufferTWRAP, &colorBufferFilterLinear, &colorBufferFilterNearest,
            FBO_DepthBufferType_NONE);
        lpTempHalfResColorFBO[i]->enableRenderToColorAndDepth(0);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    FrameBufferObject::disableRenderToColorDepth();
}

void PipelineRenderer::releaseFBOs() {
    lpMainFBO.reset();
    for (int i = 0; i < 2; ++i) {
        lpVolumetricFBO[i].reset();
        lpHalfResDepthFBO[i].reset();
        lpTempHalfResColorFBO[i].reset();
    }
}

void PipelineRenderer::rebuildCubeShadow(unsigned int res) {
    GLuint colorTexFormat = depthAsRGBA ? GL_RGBA8 : GL_RGBA16F;
    for (int i = 0; i < MAX_SCENE_LIGHTS; ++i) {
        cubeShadows[i] = std::make_unique<CubeBufferObject>(res, res, true, colorTexFormat);
    }
}

bool PipelineRenderer::init() {
    glClientActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &giRenderedTexture);
    glBindTexture(GL_TEXTURE_2D, giRenderedTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    std::vector<GLubyte> gRenderedTexture(3, 255);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, gRenderedTexture.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    glClientActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &giRedTexture);
    glBindTexture(GL_TEXTURE_2D, giRedTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    std::vector<GLubyte> gRedTexture(3, 0);
    gRedTexture[1] = 255;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, gRedTexture.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    glClientActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &giDensityNoiseTexture);
    glBindTexture(GL_TEXTURE_3D, giDensityNoiseTexture);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_REPEAT);
    gu3dNoiseTextureSize = 16;
    std::vector<GLubyte> densityNoiseTexture(gu3dNoiseTextureSize * gu3dNoiseTextureSize * gu3dNoiseTextureSize);
    for (unsigned int s = 0; s < gu3dNoiseTextureSize; s++) {
        for (unsigned int t = 0; t < gu3dNoiseTextureSize; t++) {
            for (unsigned int r = 0; r < gu3dNoiseTextureSize; r++) {
                int addr =
                    static_cast<int>(r * gu3dNoiseTextureSize * gu3dNoiseTextureSize + t * gu3dNoiseTextureSize + s);
                float noise = rand01() * 0.9f + 0.1f;
                GLubyte ubNoise = static_cast<GLubyte>(noise * 255.0f);
                densityNoiseTexture[static_cast<size_t>(addr)] = ubNoise;
            }
        }
    }
    glTexImage3D(GL_TEXTURE_3D, 0, GL_LUMINANCE8, static_cast<GLsizei>(gu3dNoiseTextureSize),
                 static_cast<GLsizei>(gu3dNoiseTextureSize), static_cast<GLsizei>(gu3dNoiseTextureSize), 0,
                 GL_LUMINANCE, GL_UNSIGNED_BYTE, densityNoiseTexture.data());
    glBindTexture(GL_TEXTURE_3D, 0);

    glClientActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &giRaymarchNoiseTexture);
    glBindTexture(GL_TEXTURE_2D, giRaymarchNoiseTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    gu2dNoiseTextureSize = 8;
    std::vector<GLubyte> gRayMarchNoiseTex(gu2dNoiseTextureSize * gu2dNoiseTextureSize);
    for (unsigned int s = 0; s < gu2dNoiseTextureSize; s++) {
        for (unsigned int t = 0; t < gu2dNoiseTextureSize; t++) {
            int addr = static_cast<int>(t * gu2dNoiseTextureSize + s);
            float noise = rand01();
            GLubyte ubNoise = static_cast<GLubyte>(noise * 255.0f);
            gRayMarchNoiseTex[static_cast<size_t>(addr)] = ubNoise;
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE8, static_cast<GLsizei>(gu2dNoiseTextureSize),
                 static_cast<GLsizei>(gu2dNoiseTextureSize), 0, GL_LUMINANCE, GL_UNSIGNED_BYTE,
                 gRayMarchNoiseTex.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    auto shaderPath = [](const char* name) -> std::string {
        std::string p1 = std::string("assets/shaders/") + name;
        FILE* f = fopen(p1.c_str(), "rb");
        if (f) {
            fclose(f);
            return p1;
        }
        return std::string("./Resources/Shaders/") + name;
    };

    std::vector<std::string> glslIncludedHeaders;
    glslIncludedHeaders.push_back(shaderPath("defines.glsl"));
    glslIncludedHeaders.push_back(shaderPath("depthFunc.glsl"));

    std::vector<std::string> glslDefines;
    if (depthAsRGBA) glslDefines.push_back(std::string("D_DEPTH_PACKED_AS_RGBA"));

    GPUProgramManager& gpupMan = GPUProgramManager::getInstance();
    gpupMan.setIncludedHeaderFiles(glslIncludedHeaders);
    gpupMan.setDefines(glslDefines);

    if (!gpupMan.loadGPUProgramFromDisk("Shader1", shaderPath("Shader.vp").c_str(), shaderPath("Shader.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupSurface = GPUProgramManager::getInstance().getGPUProgram("Shader1");
        gpupSurface_viewProjMat = gpupSurface->getUniformLocation("viewProjMat");
        gpupSurface_lightPosRad = gpupSurface->getUniformLocation("lightPosRad");
        gpupSurface_lightColor = gpupSurface->getUniformLocation("lightColor");
        gpupSurface_objectMat = gpupSurface->getUniformLocation("objectMat");
    }

    if (!gpupMan.loadGPUProgramFromDisk("vpl", shaderPath("VolumetricPointLight.vp").c_str(),
                                        shaderPath("VolumetricPointLight.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupVolumetricPointLight = GPUProgramManager::getInstance().getGPUProgram("vpl");
        gpupVolumetricPointLight_viewDepthTex = gpupVolumetricPointLight->getUniformLocation("viewDepthTex");
        gpupVolumetricPointLight_virtualShadowCubeMapTex =
            gpupVolumetricPointLight->getUniformLocation("virtualShadowCubeMapTex");
        gpupVolumetricPointLight_shadowCubeMapIndirectionTex =
            gpupVolumetricPointLight->getUniformLocation("shadowCubeMapIndirectionTex");
        gpupVolumetricPointLight_halfDepthTex = gpupVolumetricPointLight->getUniformLocation("halfDepthTex");
        gpupVolumetricPointLight_noise3dTex = gpupVolumetricPointLight->getUniformLocation("noise3dTex");
        gpupVolumetricPointLight_noise2dTex = gpupVolumetricPointLight->getUniformLocation("noise2dTex");
        gpupVolumetricPointLight_invVP = gpupVolumetricPointLight->getUniformLocation("invVP");
        gpupVolumetricPointLight_viewPos = gpupVolumetricPointLight->getUniformLocation("viewPos");
        gpupVolumetricPointLight_rtResolutionAndInv =
            gpupVolumetricPointLight->getUniformLocation("rtResolutionAndInv");
        gpupVolumetricPointLight_linearDepthParam = gpupVolumetricPointLight->getUniformLocation("linearDepthParam");
        gpupVolumetricPointLight_lightPosRad = gpupVolumetricPointLight->getUniformLocation("lightPosRad");
        gpupVolumetricPointLight_lightColor = gpupVolumetricPointLight->getUniformLocation("lightColor");
        gpupVolumetricPointLight_cubeShadowProjParam =
            gpupVolumetricPointLight->getUniformLocation("cubeShadowProjParam");
        gpupVolumetricPointLight_noiseTexturesSize = gpupVolumetricPointLight->getUniformLocation("noiseTexturesSize");
        gpupVolumetricPointLight_noiseOffset = gpupVolumetricPointLight->getUniformLocation("noiseOffset");
        gpupVolumetricPointLight_phaseAnisotropy = gpupVolumetricPointLight->getUniformLocation("phaseAnisotropy");
        gpupVolumetricPointLight_numRaymarchSteps = gpupVolumetricPointLight->getUniformLocation("numRaymarchSteps");
    }

    if (!gpupMan.loadGPUProgramFromDisk("comp", shaderPath("composite.vp").c_str(),
                                        shaderPath("composite.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupComposite = GPUProgramManager::getInstance().getGPUProgram("comp");
        gpupComposite_hdrLinTex = gpupComposite->getUniformLocation("hdrLinTex");
        gpupComposite_hdrVolTex = gpupComposite->getUniformLocation("hdrVolTex");
        gpupComposite_mainDepthTex = gpupComposite->getUniformLocation("mainDepthTex");
        gpupComposite_lowDepthTex = gpupComposite->getUniformLocation("lowDepthTex");
        gpupComposite_lowResTexelSize = gpupComposite->getUniformLocation("lowResTexelSize");
        gpupComposite_linearDepthParam = gpupComposite->getUniformLocation("linearDepthParam");
        gpupComposite_useBilateralUpsample = gpupComposite->getUniformLocation("useBilateralUpsample");
    }

    if (!gpupMan.loadGPUProgramFromDisk("dpthDs", shaderPath("depthDownSample.vp").c_str(),
                                        shaderPath("depthDownSample.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupDepthDownSample = GPUProgramManager::getInstance().getGPUProgram("dpthDs");
        gpupDepthDownSample_hiResDepthTex = gpupDepthDownSample->getUniformLocation("hiResDepthTex");
        gpupDepthDownSample_offsets = gpupDepthDownSample->getUniformLocation("offsets");
    }

    if (!gpupMan.loadGPUProgramFromDisk("bdb", shaderPath("bilatDirBlur.vp").c_str(),
                                        shaderPath("bilatDirBlur.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupBilatDirBlur = GPUProgramManager::getInstance().getGPUProgram("bdb");
        gpupBilatDirBlur_blurDirStep = gpupBilatDirBlur->getUniformLocation("blurDirStep");
        gpupBilatDirBlur_textureSrc = gpupBilatDirBlur->getUniformLocation("textureSrc");
    }

    if (!gpupMan.loadGPUProgramFromDisk("bdb2", shaderPath("bilatDirBlur2.vp").c_str(),
                                        shaderPath("bilatDirBlur2.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupBilatDirBlur2 = GPUProgramManager::getInstance().getGPUProgram("bdb2");
        gpupBilatDirBlur2_blurDirStep = gpupBilatDirBlur2->getUniformLocation("blurDirStep");
        gpupBilatDirBlur2_textureSrc = gpupBilatDirBlur2->getUniformLocation("textureSrc");
        gpupBilatDirBlur2_textureDepth = gpupBilatDirBlur2->getUniformLocation("textureDepth");
    }

    if (!gpupMan.loadGPUProgramFromDisk("tempBlnd", shaderPath("temporalBlend.vp").c_str(),
                                        shaderPath("temporalBlend.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupTemporalBlend = GPUProgramManager::getInstance().getGPUProgram("tempBlnd");
        gpupTemporalBlend_texVolumetricPrevFrame = gpupTemporalBlend->getUniformLocation("texVolumetricPrevFrame");
    }
    if (!gpupMan.loadGPUProgramFromDisk("tempUps", shaderPath("temporalUpsampling.vp").c_str(),
                                        shaderPath("temporalUpsampling.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupTemporalUpsample = GPUProgramManager::getInstance().getGPUProgram("tempUps");
        gpupTemporalUpsample_texVolumetricPrevFrame =
            gpupTemporalUpsample->getUniformLocation("texVolumetricPrevFrame");
        gpupTemporalUpsample_texVolumDepthPrevFrame =
            gpupTemporalUpsample->getUniformLocation("texVolumDepthPrevFrame");
        gpupTemporalUpsample_texVolumDepthCurrFrame =
            gpupTemporalUpsample->getUniformLocation("texVolumDepthCurrFrame");

        gpupTemporalUpsample_viewPos = gpupTemporalUpsample->getUniformLocation("viewPos");
        gpupTemporalUpsample_prevViewPos = gpupTemporalUpsample->getUniformLocation("prevViewPos");
        gpupTemporalUpsample_linearDepthParam = gpupTemporalUpsample->getUniformLocation("linearDepthParam");
        gpupTemporalUpsample_invVP = gpupTemporalUpsample->getUniformLocation("invVP");
        gpupTemporalUpsample_prevInvVP = gpupTemporalUpsample->getUniformLocation("prevInvVP");
        gpupTemporalUpsample_prevFrameVP = gpupTemporalUpsample->getUniformLocation("prevFrameVP");

        gpupTemporalUpsample_timeBasedMaxContribution =
            gpupTemporalUpsample->getUniformLocation("timeBasedMaxContribution");
    }

    return true;
}

void PipelineRenderer::shutdown() {
    glDeleteTextures(1, &giRenderedTexture);
    glDeleteTextures(1, &giRedTexture);
    glDeleteTextures(1, &giDensityNoiseTexture);
    glDeleteTextures(1, &giRaymarchNoiseTexture);
    releaseFBOs();
    for (int i = 0; i < MAX_SCENE_LIGHTS; ++i) {
        cubeShadows[i].reset();
    }
}

void PipelineRenderer::renderShadowMapPass(int lightIdx, const Vector4& lightPosRad, PointLightState& light,
                                           bool shadowCache, int shadowTimeSliceMode) {
    if (lightIdx < 0 || lightIdx >= MAX_SCENE_LIGHTS || !cubeShadows[lightIdx] || !light.enabled) return;

    bool updateShadow = true;
    if (shadowCache && !light.isDirty && !light.isAnimated) {
        updateShadow = false;
    }

    if (updateShadow) {
        CubeBufferObject* cubeShadow = cubeShadows[lightIdx].get();
        Vector3 lightPos = Vector3(lightPosRad.x, lightPosRad.y, lightPosRad.z);
        cubeShadow->setCenterPosition(lightPos);
        cubeShadow->setClipPlanes(0.01f, lightPosRad.w);
        cubeShadow->updateFrustums();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClearDepth(1.0f);

        static int sShadowFaceOffsets[MAX_SCENE_LIGHTS] = {0, 0};
        int facesToRender[6];
        int numFaces = 6;

        if (light.isDirty || !light.isAnimated || shadowTimeSliceMode == 0) {
            numFaces = 6;
            for (int i = 0; i < 6; ++i) {
                facesToRender[i] = i;
            }
            sShadowFaceOffsets[lightIdx] = 0;
        } else {
            if (shadowTimeSliceMode == 1) {
                numFaces = 3;
            } else if (shadowTimeSliceMode == 2) {
                numFaces = 2;
            } else {
                numFaces = 1;
            }

            for (int i = 0; i < numFaces; ++i) {
                facesToRender[i] = (sShadowFaceOffsets[lightIdx] + i) % 6;
            }
            sShadowFaceOffsets[lightIdx] = (sShadowFaceOffsets[lightIdx] + numFaces) % 6;
        }

        cubeShadow->enableRenderToColorAndDepth();
        gpupSurface->bindGPUProgram();
        glUniform4fv(static_cast<GLint>(gpupSurface_lightPosRad), 1, lightPosRad.toFloatPtr());
        const Vector4 whiteColor(1.0f, 1.0f, 1.0f, 1.0f);
        glUniform4fv(static_cast<GLint>(gpupSurface_lightColor), 1, whiteColor.toFloatPtr());

        const float cubeShadowNear = 0.01f;
        const float cubeShadowFar = lightPosRad.w;
        Matrix4 shadowProj;
        shadowProj.setPerspective(90.0f, 1.0f, cubeShadowNear, cubeShadowFar);

        for (int i = 0; i < numFaces; i++) {
            int f = facesToRender[i];
            CBO_Frustum cubeFace = static_cast<CBO_Frustum>(f);

            cubeShadow->clearFaceBuffer(cubeFace, true, true);
            cubeShadow->saveAndSetViewPort(cubeFace);
            const Frustum& cubeFaceFrustum = cubeShadow->getFrustum(cubeFace);
            Matrix4 shadowModelView(cubeFaceFrustum.getModelViewMat());
            Matrix4 cubeFaceVP = shadowProj * shadowModelView;
            glUniformMatrix4fv(static_cast<GLint>(gpupSurface_viewProjMat), 1, false, cubeFaceVP.toFloatPtr());

            renderSceneGeometry(gpupSurface_objectMat);

            cubeShadow->restoreViewPort();
        }

        GPUProgram::unbindGPUProgram();
        FrameBufferObject::disableRenderToColorDepth();

        light.isDirty = false;
    }
}

void PipelineRenderer::renderMainScenePass(const Matrix4& viewProjMatrix, const PointLightState* lights, int numLights,
                                           float totalTime) {
    lpMainFBO->enableRenderToColorAndDepth(0);
    lpMainFBO->saveAndSetViewPort();
    glClearColor(0.15f, 0.15f, 0.15f, 0.0f);
    glClearDepth(1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    gpupSurface->bindGPUProgram();
    glUniformMatrix4fv(static_cast<GLint>(gpupSurface_viewProjMat), 1, false, viewProjMatrix.toFloatPtr());

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);

    bool isFirstLight = true;
    for (int i = 0; i < numLights; ++i) {
        if (!lights[i].enabled) continue;

        Vector4 lPosRad = lights[i].getPositionAndRadius(totalTime);
        Vector4 lColor = lights[i].getColor();

        glUniform4fv(static_cast<GLint>(gpupSurface_lightPosRad), 1, lPosRad.toFloatPtr());
        glUniform4fv(static_cast<GLint>(gpupSurface_lightColor), 1, lColor.toFloatPtr());

        if (isFirstLight) {
            glDisable(GL_BLEND);
            glDepthFunc(GL_LESS);
            glDepthMask(GL_TRUE);
            isFirstLight = false;
        } else {
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
            glDepthFunc(GL_EQUAL);
            glDepthMask(GL_FALSE);
        }

        renderSceneGeometry(gpupSurface_objectMat);
    }

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);

    GPUProgram::unbindGPUProgram();
    lpMainFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void PipelineRenderer::renderDepthDownsamplePass() {
    const FrameBufferObject* curVolumDepthFBO = getCurVolumDepthFBO();
    curVolumDepthFBO->enableRenderToColorAndDepth(0);
    curVolumDepthFBO->saveAndSetViewPort();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glActiveTexture(GL_TEXTURE0);
    lpMainFBO->bindDepthTexture();
    gpupDepthDownSample->bindGPUProgram();
    GPUProgram::setTextureToUniform(gpupDepthDownSample_hiResDepthTex, 0);
    const float ratioX = static_cast<float>(lpMainFBO->getWidth()) / static_cast<float>(curVolumDepthFBO->getWidth());
    const float ratioY = static_cast<float>(lpMainFBO->getHeight()) / static_cast<float>(curVolumDepthFBO->getHeight());
    const float depthDownSampleOffsetX = (0.25f * ratioX) / static_cast<float>(lpMainFBO->getWidth());
    const float depthDownSampleOffsetY = (0.25f * ratioY) / static_cast<float>(lpMainFBO->getHeight());
    Vector4 depthDownSampleOffsets =
        Vector4(depthDownSampleOffsetX, depthDownSampleOffsetY, -depthDownSampleOffsetX, -depthDownSampleOffsetY);
    glUniform4fv(static_cast<GLint>(gpupDepthDownSample_offsets), 1, depthDownSampleOffsets.toFloatPtr());
    renderScreenQuad();

    curVolumDepthFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void PipelineRenderer::renderVolumetricLightPass(const Matrix4& invVP, const Vector3& cameraPos,
                                                 const LinearDepthProjection& linearDepth,
                                                 const PointLightState* lights, int numLights, float totalTime) {
    const FrameBufferObject* curVolumetricFBO = getCurVolumetricFBO();
    const FrameBufferObject* curVolumDepthFBO = getCurVolumDepthFBO();

    curVolumetricFBO->enableRenderToColorAndDepth(0);
    curVolumetricFBO->saveAndSetViewPort();
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClearDepth(1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    Vector4 volRtSizeAndInv(static_cast<float>(curVolumetricFBO->getWidth()),
                            static_cast<float>(curVolumetricFBO->getHeight()),
                            1.0f / static_cast<float>(curVolumetricFBO->getWidth()),
                            1.0f / static_cast<float>(curVolumetricFBO->getHeight()));
    Vector4 noiseTexturesSize(static_cast<float>(gu2dNoiseTextureSize), static_cast<float>(gu3dNoiseTextureSize), 0.0f,
                              0.0f);
    unsigned int intNoiseOffsetX = static_cast<unsigned int>(rand01() * 128.0f * (useTemporalNoise ? 1.0f : 0.0f));
    unsigned int intNoiseOffsetY = static_cast<unsigned int>(rand01() * 128.0f * (useTemporalNoise ? 1.0f : 0.0f));
    Vector2 noiseOffset = Vector2(static_cast<float>(intNoiseOffsetX), static_cast<float>(intNoiseOffsetY));

    bool isFirstLight = true;

    for (int i = 0; i < numLights; ++i) {
        if (!lights[i].enabled || !cubeShadows[i]) continue;

        CubeBufferObject* cubeShadow = cubeShadows[i].get();
        Vector4 lightPosRad = lights[i].getPositionAndRadius(totalTime);
        Vector4 lightColor = lights[i].getColor();

        const float cubeShadowNear = 0.01f;
        const float cubeShadowFar = lightPosRad.w;
        Vector2 cubeShadowProjParam;
        cubeShadowProjParam.y = cubeShadowFar / (cubeShadowFar - cubeShadowNear);
        cubeShadowProjParam.x = cubeShadowNear * cubeShadowProjParam.y;

        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, giRaymarchNoiseTexture);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_3D, giDensityNoiseTexture);
        glActiveTexture(GL_TEXTURE3);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTexture(GL_TEXTURE2);
        cubeShadow->bindIndirectionCubeMap();
        glActiveTexture(GL_TEXTURE1);
        cubeShadow->bindVirtualDepthMap();
        glActiveTexture(GL_TEXTURE0);
        lpMainFBO->bindDepthTexture();

        gpupVolumetricPointLight->bindGPUProgram();
        GPUProgram::setTextureToUniform(gpupVolumetricPointLight_viewDepthTex, 0);
        GPUProgram::setTextureToUniform(gpupVolumetricPointLight_virtualShadowCubeMapTex, 1);
        GPUProgram::setTextureToUniform(gpupVolumetricPointLight_shadowCubeMapIndirectionTex, 2);
        GPUProgram::setTextureToUniform(gpupVolumetricPointLight_halfDepthTex, 3);
        GPUProgram::setTextureToUniform(gpupVolumetricPointLight_noise3dTex, 4);
        GPUProgram::setTextureToUniform(gpupVolumetricPointLight_noise2dTex, 5);

        glUniformMatrix4fv(static_cast<GLint>(gpupVolumetricPointLight_invVP), 1, false, invVP.toFloatPtr());
        glUniform3fv(static_cast<GLint>(gpupVolumetricPointLight_viewPos), 1, cameraPos.toFloatPtr());
        glUniform4fv(static_cast<GLint>(gpupVolumetricPointLight_rtResolutionAndInv), 1, volRtSizeAndInv.toFloatPtr());
        glUniform2f(static_cast<GLint>(gpupVolumetricPointLight_linearDepthParam), linearDepth.paramA,
                    linearDepth.paramB);
        glUniform4fv(static_cast<GLint>(gpupVolumetricPointLight_lightPosRad), 1, lightPosRad.toFloatPtr());
        glUniform4fv(static_cast<GLint>(gpupVolumetricPointLight_lightColor), 1, lightColor.toFloatPtr());
        glUniform2fv(static_cast<GLint>(gpupVolumetricPointLight_cubeShadowProjParam), 1,
                     cubeShadowProjParam.toFloatPtr());
        glUniform4fv(static_cast<GLint>(gpupVolumetricPointLight_noiseTexturesSize), 1, noiseTexturesSize.toFloatPtr());
        glUniform2fv(static_cast<GLint>(gpupVolumetricPointLight_noiseOffset), 1, noiseOffset.toFloatPtr());
        glUniform1f(static_cast<GLint>(gpupVolumetricPointLight_phaseAnisotropy), phaseAnisotropy);
        glUniform1i(static_cast<GLint>(gpupVolumetricPointLight_numRaymarchSteps), numRaymarchSteps);

        if (isFirstLight) {
            glDisable(GL_BLEND);
            isFirstLight = false;
        } else {
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
        }

        renderScreenQuad();
        GPUProgram::unbindGPUProgram();
    }

    glDisable(GL_BLEND);
    curVolumetricFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void PipelineRenderer::renderTemporalUpsamplingPass(const TemporalUpsampleParams& params) {
    if (useTemporalUpsampling <= 0 || params.historyReset) return;

    const FrameBufferObject* curVolumetricFBO = getCurVolumetricFBO();
    const FrameBufferObject* curVolumDepthFBO = getCurVolumDepthFBO();

    int prevVolumetricFboId = 1 - currentVolumetricFboId;
    const FrameBufferObject* prevVolumetricFBO = lpVolumetricFBO[prevVolumetricFboId].get();
    const FrameBufferObject* prevVolumDepthFBO = lpHalfResDepthFBO[prevVolumetricFboId].get();

    if (useTemporalUpsampling == 1) {
        glActiveTexture(GL_TEXTURE0);
        prevVolumetricFBO->bindColorTexture(0);

        gpupTemporalBlend->bindGPUProgram();
        GPUProgram::setTextureToUniform(gpupTemporalBlend_texVolumetricPrevFrame, 0);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        glDisable(GL_BLEND);
        FrameBufferObject::disableRenderToColorDepth();
    } else {
        glActiveTexture(GL_TEXTURE2);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTexture(GL_TEXTURE1);
        prevVolumDepthFBO->bindColorTexture(0);
        glActiveTexture(GL_TEXTURE0);
        prevVolumetricFBO->bindColorTexture(0);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

        gpupTemporalUpsample->bindGPUProgram();
        GPUProgram::setTextureToUniform(gpupTemporalUpsample_texVolumetricPrevFrame, 0);
        GPUProgram::setTextureToUniform(gpupTemporalUpsample_texVolumDepthPrevFrame, 1);
        GPUProgram::setTextureToUniform(gpupTemporalUpsample_texVolumDepthCurrFrame, 2);

        glUniformMatrix4fv(static_cast<GLint>(gpupTemporalUpsample_invVP), 1, false, params.invVP.toFloatPtr());
        glUniformMatrix4fv(static_cast<GLint>(gpupTemporalUpsample_prevInvVP), 1, false, gPrevInvVP.toFloatPtr());
        glUniform3fv(static_cast<GLint>(gpupTemporalUpsample_viewPos), 1, params.cameraPos.toFloatPtr());
        glUniform3fv(static_cast<GLint>(gpupTemporalUpsample_prevViewPos), 1, gPrevViewPos.toFloatPtr());
        glUniform2f(static_cast<GLint>(gpupTemporalUpsample_linearDepthParam), params.linearDepth.paramA,
                    params.linearDepth.paramB);
        glUniformMatrix4fv(static_cast<GLint>(gpupTemporalUpsample_prevFrameVP), 1, false, gPrevVPMatrix.toFloatPtr());

        const float temporalUpSamplingBaseFrameTime = 1 / 30.0f;
        const float timeBasedMaxContribution = std::max(
            maxCurrentFrameContribution * (std::max(0.001f, params.elapsedTime) / temporalUpSamplingBaseFrameTime),
            maxCurrentFrameContribution);
        glUniform1f(static_cast<GLint>(gpupTemporalUpsample_timeBasedMaxContribution), timeBasedMaxContribution);

        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_SRC_ALPHA);
        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();
        glDisable(GL_BLEND);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void PipelineRenderer::renderBilateralBlurPass() {
    if (volumetricBlur <= 0) return;

    const FrameBufferObject* curVolumetricFBO = getCurVolumetricFBO();
    const FrameBufferObject* curVolumDepthFBO = getCurVolumDepthFBO();

    if (volumetricBlur == 1) {
        // Pass 1: Horizontal 5-tap bilateral blur: curVolumetricFBO -> lpTempHalfResColorFBO[0]
        lpTempHalfResColorFBO[0]->enableRenderToColorAndDepth(0);
        lpTempHalfResColorFBO[0]->saveAndSetViewPort();
        glActiveTexture(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTexture(GL_TEXTURE0);
        curVolumetricFBO->bindColorTexture(0);
        gpupBilatDirBlur->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(1.0f / static_cast<float>(curVolumetricFBO->getWidth()), 0.0f, 0.0f, 0.0f);
            glUniform4fv(static_cast<GLint>(gpupBilatDirBlur_blurDirStep), 1, blurDirStep.toFloatPtr());
            GPUProgram::setTextureToUniform(gpupBilatDirBlur_textureSrc, 0);
        }
        renderScreenQuad();
        lpTempHalfResColorFBO[0]->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();

        // Pass 2: Vertical 5-tap bilateral blur: lpTempHalfResColorFBO[0] -> lpTempHalfResColorFBO[1]
        lpTempHalfResColorFBO[1]->enableRenderToColorAndDepth(0);
        lpTempHalfResColorFBO[1]->saveAndSetViewPort();
        glActiveTexture(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTexture(GL_TEXTURE0);
        lpTempHalfResColorFBO[0]->bindColorTexture(0);
        gpupBilatDirBlur->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(0.0f, 1.0f / static_cast<float>(curVolumetricFBO->getHeight()), 0.0f, 0.0f);
            glUniform4fv(static_cast<GLint>(gpupBilatDirBlur_blurDirStep), 1, blurDirStep.toFloatPtr());
            GPUProgram::setTextureToUniform(gpupBilatDirBlur_textureSrc, 0);
        }
        renderScreenQuad();
        lpTempHalfResColorFBO[1]->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();
    } else if (volumetricBlur == 2) {
        // Pass 1: Horizontal 9-tap bilateral blur: curVolumetricFBO -> lpTempHalfResColorFBO[0]
        lpTempHalfResColorFBO[0]->enableRenderToColorAndDepth(0);
        lpTempHalfResColorFBO[0]->saveAndSetViewPort();
        glActiveTexture(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTexture(GL_TEXTURE0);
        curVolumetricFBO->bindColorTexture(0);
        gpupBilatDirBlur2->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(1.0f / static_cast<float>(curVolumetricFBO->getWidth()), 0.0f, 0.0f, 0.0f);
            glUniform4fv(static_cast<GLint>(gpupBilatDirBlur2_blurDirStep), 1, blurDirStep.toFloatPtr());
            GPUProgram::setTextureToUniform(gpupBilatDirBlur2_textureSrc, 0);
            GPUProgram::setTextureToUniform(gpupBilatDirBlur2_textureDepth, 1);
        }
        renderScreenQuad();
        lpTempHalfResColorFBO[0]->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();

        // Pass 2: Vertical 9-tap bilateral blur: lpTempHalfResColorFBO[0] -> lpTempHalfResColorFBO[1]
        lpTempHalfResColorFBO[1]->enableRenderToColorAndDepth(0);
        lpTempHalfResColorFBO[1]->saveAndSetViewPort();
        glActiveTexture(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTexture(GL_TEXTURE0);
        lpTempHalfResColorFBO[0]->bindColorTexture(0);
        gpupBilatDirBlur2->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(0.0f, 1.0f / static_cast<float>(curVolumetricFBO->getHeight()), 0.0f, 0.0f);
            glUniform4fv(static_cast<GLint>(gpupBilatDirBlur2_blurDirStep), 1, blurDirStep.toFloatPtr());
            GPUProgram::setTextureToUniform(gpupBilatDirBlur2_textureSrc, 0);
            GPUProgram::setTextureToUniform(gpupBilatDirBlur2_textureDepth, 1);
        }
        renderScreenQuad();
        lpTempHalfResColorFBO[1]->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();
    }
}

void PipelineRenderer::renderCompositePass(ViewportDimension viewport, LinearDepthProjection linearDepth) {
    const FrameBufferObject* finalVolumetricFBO = getFinalVolumetricFBO();
    const FrameBufferObject* curVolumDepthFBO = getCurVolumDepthFBO();

    glDepthMask(GL_FALSE);
    glDepthFunc(GL_ALWAYS);

    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK);
    glViewport(0, 0, static_cast<GLsizei>(viewport.width), static_cast<GLsizei>(viewport.height));

    glActiveTexture(GL_TEXTURE3);
    curVolumDepthFBO->bindColorTexture(0);
    glActiveTexture(GL_TEXTURE2);
    lpMainFBO->bindDepthTexture();
    glActiveTexture(GL_TEXTURE1);
    finalVolumetricFBO->bindColorTexture(0);
    glActiveTexture(GL_TEXTURE0);
    lpMainFBO->bindColorTexture(0);

    gpupComposite->bindGPUProgram();
    GPUProgram::setTextureToUniform(gpupComposite_hdrLinTex, 0);
    GPUProgram::setTextureToUniform(gpupComposite_hdrVolTex, 1);
    GPUProgram::setTextureToUniform(gpupComposite_mainDepthTex, 2);
    GPUProgram::setTextureToUniform(gpupComposite_lowDepthTex, 3);

    Vector2 lowResTexelSize(1.0f / static_cast<float>(finalVolumetricFBO->getWidth()),
                            1.0f / static_cast<float>(finalVolumetricFBO->getHeight()));
    glUniform2fv(static_cast<GLint>(gpupComposite_lowResTexelSize), 1, lowResTexelSize.toFloatPtr());

    Vector2 linDepthParam(linearDepth.paramA, linearDepth.paramB);
    glUniform2fv(static_cast<GLint>(gpupComposite_linearDepthParam), 1, linDepthParam.toFloatPtr());

    glUniform1i(static_cast<GLint>(gpupComposite_useBilateralUpsample), useBilateralUpsampling ? 1 : 0);

    renderScreenQuad();
    GPUProgram::unbindGPUProgram();

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void PipelineRenderer::renderPipeline(const FrameRenderParams& params) {
    gSceneGeometryStats.reset();

    const float mainViewNearDepth = 0.1f;
    const float mainViewFarDepth = 100.0f;
    LinearDepthProjection linearDepth;
    linearDepth.paramA = mainViewFarDepth / (mainViewFarDepth - mainViewNearDepth);
    linearDepth.paramB = (-mainViewFarDepth * mainViewNearDepth) / (mainViewFarDepth - mainViewNearDepth);

    const Matrix4 lViewMatrix = params.camera.getViewMatrix();
    Matrix4 lProjectionMatrix;
    lProjectionMatrix.setPerspective(
        params.camera.fov, static_cast<float>(params.viewport.width) / static_cast<float>(params.viewport.height),
        mainViewNearDepth, mainViewFarDepth);
    const Matrix4 lViewProjectionMatrix = lProjectionMatrix * lViewMatrix;
    Matrix4 invVP = lViewProjectionMatrix;
    invVP.inverse();

    // 1. Main Scene Pass (Base + Additive multi-light forward shading)
    renderMainScenePass(lViewProjectionMatrix, params.lights, params.numLights, params.totalTime);

    // 2. Shadow Map Passes for all enabled lights
    for (int i = 0; i < params.numLights; ++i) {
        if (params.lights[i].enabled) {
            const Vector4 lPosRad = params.lights[i].getPositionAndRadius(params.totalTime);
            renderShadowMapPass(i, lPosRad, params.lights[i], params.shadowCache, params.shadowTimeSliceMode);
        }
    }

    // 3. Depth Downsample Pass
    renderDepthDownsamplePass();

    // 4. Volumetric Light Raymarching Pass (Multi-light additive in-scattering)
    renderVolumetricLightPass(invVP, params.camera.getPosition(), linearDepth, params.lights, params.numLights,
                              params.totalTime);

    // 5. Temporal Upsampling / Filter Pass
    TemporalUpsampleParams tempParams{invVP, params.camera.getPosition(), linearDepth, params.elapsedTime,
                                      params.historyReset};
    renderTemporalUpsamplingPass(tempParams);

    // 6. Bilateral Blur Pass
    renderBilateralBlurPass();

    // 7. Composite Pass to Back Buffer (with Joint Bilateral Upsampling)
    renderCompositePass(params.viewport, linearDepth);

    // History tracking
    gPrevVPMatrix = lViewProjectionMatrix;
    gPrevInvVP = invVP;
    gPrevViewPos = params.camera.getPosition();
    currentVolumetricFboId = 1 - currentVolumetricFboId;
    params.historyReset = false;
}
