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
    std::vector<unsigned char> pixels(size_t(width) * size_t(height) * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    stbi_flip_vertically_on_write(1);
    int success = stbi_write_png(filepath, width, height, 3, pixels.data(), width * 3);
    return success != 0;
}

bool PipelineRenderer::dumpTexturePNG(const char* filepath, GLuint texId, int width, int height) {
    if (!texId || width <= 0 || height <= 0) return false;
    std::vector<unsigned char> pixels(size_t(width) * size_t(height) * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D, texId);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_flip_vertically_on_write(1);
    int success = stbi_write_png(filepath, width, height, 3, pixels.data(), width * 3);
    return success != 0;
}

void PipelineRenderer::rebuildCubeShadow(unsigned int res) {
    if (cubeShadow) {
        delete cubeShadow;
    }
    cubeShadow = new CubeBufferObject(res, res, false, GL_RGBA8);
}

void PipelineRenderer::releaseFBOs() {
    if (lpMainFBO) {
        delete lpMainFBO;
        lpMainFBO = nullptr;
    }
    for (int i = 0; i < 2; ++i) {
        if (lpVolumetricFBO[i]) {
            delete lpVolumetricFBO[i];
            lpVolumetricFBO[i] = nullptr;
        }
        if (lpHalfResDepthFBO[i]) {
            delete lpHalfResDepthFBO[i];
            lpHalfResDepthFBO[i] = nullptr;
        }
    }
    if (lpTempHalfResColorFBO) {
        delete lpTempHalfResColorFBO;
        lpTempHalfResColorFBO = nullptr;
    }
}

void PipelineRenderer::createFBOs(int w, int h, int resDiv) {
    releaseFBOs();

    const unsigned int colorBufferInternalFormat16F = GL_RGBA16F_ARB;
    const unsigned int colorBufferInternalFormatRGBA8 = GL_RGBA8;
    const unsigned int colorBufferSWRAP = GL_CLAMP_TO_EDGE;
    const unsigned int colorBufferTWRAP = GL_CLAMP_TO_EDGE;
    const unsigned int colorBufferFilterLinear = GL_LINEAR;
    const unsigned int colorBufferFilterNearest = GL_NEAREST;
    const unsigned int halfResDepthFormat = depthAsRGBA ? colorBufferInternalFormatRGBA8 : colorBufferInternalFormat16F;

    lpMainFBO = new FrameBufferObject(w, h, 1, &colorBufferInternalFormat16F, &colorBufferSWRAP, &colorBufferTWRAP,
                                      &colorBufferFilterNearest, &colorBufferFilterNearest, FBO_DepthBufferType_TEXTURE,
                                      GL_NEAREST, GL_NEAREST);
    int resolutionDiv = resDiv;
    if (resolutionDiv < 1) resolutionDiv = 1;
    int volW = std::max(1, w / resolutionDiv);
    int volH = std::max(1, h / resolutionDiv);

    for (int i = 0; i < 2; ++i) {
        lpVolumetricFBO[i] =
            new FrameBufferObject(volW, volH, 1, &colorBufferInternalFormat16F, &colorBufferSWRAP, &colorBufferTWRAP,
                                  &colorBufferFilterLinear, &colorBufferFilterLinear, FBO_DepthBufferType_NONE);
        lpHalfResDepthFBO[i] = new FrameBufferObject(
            volW, volH, 1, &halfResDepthFormat, &colorBufferSWRAP, &colorBufferTWRAP, &colorBufferFilterNearest,
            &colorBufferFilterNearest, FBO_DepthBufferType_NONE, GL_NEAREST, GL_NEAREST);

        lpVolumetricFBO[i]->enableRenderToColorAndDepth(0);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        lpHalfResDepthFBO[i]->enableRenderToColorAndDepth(0);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    lpTempHalfResColorFBO =
        new FrameBufferObject(volW, volH, 1, &colorBufferInternalFormat16F, &colorBufferSWRAP, &colorBufferTWRAP,
                              &colorBufferFilterLinear, &colorBufferFilterNearest, FBO_DepthBufferType_NONE);
    lpTempHalfResColorFBO->enableRenderToColorAndDepth(0);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    FrameBufferObject::disableRenderToColorDepth();
}

bool PipelineRenderer::init() {
    glClearColor(0, 0, 0, 0);
    glClearDepth(1.0);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glEnable(GL_DEPTH_TEST);

    glClientActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &giRenderedTexture);
    glBindTexture(GL_TEXTURE_2D, giRenderedTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    std::vector<GLubyte> gTexture(8 * 8 * 3);
    for (int s = 0; s < 8; s++) {
        for (int t = 0; t < 8; t++) {
            int addr = (t * 8 + s) * 3;
            if (s % 2) {
                gTexture[addr] = 255 * (t % 5);
                gTexture[addr + 1] = 255 * (t % 5);
                gTexture[addr + 2] = 255 * (t % 5);
            } else {
                gTexture[addr] = 155 * (1 - t % 2) + 100;
                gTexture[addr + 1] = 155 * (1 - t % 2) + 100;
                gTexture[addr + 2] = 155 * (1 - t % 2) + 100;
            }
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 8, 8, 0, GL_RGB, GL_UNSIGNED_BYTE, gTexture.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenTextures(1, &giRedTexture);
    glBindTexture(GL_TEXTURE_2D, giRedTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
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
                int addr = r * gu3dNoiseTextureSize * gu3dNoiseTextureSize + t * gu3dNoiseTextureSize + s;
                float noise = rand01() * 0.9f + 0.1f;
                GLubyte ubNoise = GLubyte(noise * 255.0f);
                densityNoiseTexture[addr] = ubNoise;
            }
        }
    }
    glTexImage3D(GL_TEXTURE_3D, 0, GL_LUMINANCE8, gu3dNoiseTextureSize, gu3dNoiseTextureSize, gu3dNoiseTextureSize, 0,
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
            int addr = t * gu2dNoiseTextureSize + s;
            float noise = rand01();
            GLubyte ubNoise = GLubyte(noise * 255.0f);
            gRayMarchNoiseTex[addr] = ubNoise;
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE8, gu2dNoiseTextureSize, gu2dNoiseTextureSize, 0, GL_LUMINANCE,
                 GL_UNSIGNED_BYTE, gRayMarchNoiseTex.data());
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
    }

    if (!gpupMan.loadGPUProgramFromDisk("comp", shaderPath("composite.vp").c_str(),
                                        shaderPath("composite.fp").c_str())) {
        printf("Gpu program not found!");
    } else {
        gpupComposite = GPUProgramManager::getInstance().getGPUProgram("comp");
        gpupComposite_hdrLinTex = gpupComposite->getUniformLocation("hdrLinTex");
        gpupComposite_hdrVolTex = gpupComposite->getUniformLocation("hdrVolTex");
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
    if (cubeShadow) {
        delete cubeShadow;
        cubeShadow = nullptr;
    }
}

void PipelineRenderer::renderShadowMapPass(const Vector4& lightPosRad, bool isDirty, bool isAnimated, bool shadowCache,
                                           int shadowTimeSliceMode) {
    bool updateShadow = true;
    if (shadowCache && !isDirty && !isAnimated) {
        updateShadow = false;
    }

    if (updateShadow && cubeShadow) {
        Vector3 lightPos = Vector3(lightPosRad.x, lightPosRad.y, lightPosRad.z);
        cubeShadow->setCenterPosition(lightPos);
        cubeShadow->setClipPlanes(0.01f, lightPosRad.w);
        cubeShadow->updateFrustums();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClearDepth(1.0f);

        static int sShadowFaceOffset = 0;
        int facesToRender[6];
        int numFaces = 6;

        if (isDirty || !isAnimated || shadowTimeSliceMode == 0) {
            numFaces = 6;
            for (int i = 0; i < 6; ++i) {
                facesToRender[i] = i;
            }
            sShadowFaceOffset = 0;
        } else {
            if (shadowTimeSliceMode == 1) {
                numFaces = 3;
            } else if (shadowTimeSliceMode == 2) {
                numFaces = 2;
            } else {
                numFaces = 1;
            }

            for (int i = 0; i < numFaces; ++i) {
                facesToRender[i] = (sShadowFaceOffset + i) % 6;
            }
            sShadowFaceOffset = (sShadowFaceOffset + numFaces) % 6;
        }

        cubeShadow->enableRenderToColorAndDepth();
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        cubeShadow->saveAndSetProjectionMatrix();
        gpupSurface->bindGPUProgram();

        for (int i = 0; i < numFaces; i++) {
            int f = facesToRender[i];
            CBO_Frustum cubeFace = CBO_Frustum(f);

            cubeShadow->clearFaceBuffer(cubeFace, true, true);
            cubeShadow->saveAndSetViewPort(cubeFace);
            Frustum& cubeFaceFrustum = cubeShadow->getFrustum(cubeFace);
            glMatrixMode(GL_MODELVIEW);
            glLoadMatrixf(cubeFaceFrustum.getModelViewMat());

            renderSceneGeometry(gpupSurface_objectMat);

            cubeShadow->restoreViewPort();
        }

        GPUProgram::unbindGPUProgram();
        cubeShadow->restoreProjectionMatrix();
        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();
        FrameBufferObject::disableRenderToColorDepth();
    }
}

void PipelineRenderer::renderMainScenePass(const Vector4& lightPosRad, const Vector4& lightColor) {
    lpMainFBO->enableRenderToColorAndDepth(0);
    lpMainFBO->saveAndSetViewPort();
    glClearColor(0.15f, 0.15f, 0.15f, 0.0f);
    glClearDepth(1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    gpupSurface->bindGPUProgram();
    glUniform4fv(gpupSurface_lightPosRad, 1, lightPosRad.toFloatPtr());
    glUniform4fv(gpupSurface_lightColor, 1, lightColor.toFloatPtr());

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDisable(GL_CULL_FACE);

    renderSceneGeometry(gpupSurface_objectMat);

    GPUProgram::unbindGPUProgram();
    lpMainFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void PipelineRenderer::renderDepthDownsamplePass(const FrameBufferObject* curVolumDepthFBO) {
    curVolumDepthFBO->enableRenderToColorAndDepth(0);
    curVolumDepthFBO->saveAndSetViewPort();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glActiveTextureARB(GL_TEXTURE0);
    lpMainFBO->bindDepthTexture();
    gpupDepthDownSample->bindGPUProgram();
    gpupDepthDownSample->setTextureToUniform(gpupDepthDownSample_hiResDepthTex, 0);
    const float depthDownSampleOffsetX = 0.5f / float(lpMainFBO->getWidth());
    const float depthDownSampleOffsetY = 0.5f / float(lpMainFBO->getHeight());
    Vector4 depthDownSampleOffsets =
        Vector4(depthDownSampleOffsetX, depthDownSampleOffsetY, -depthDownSampleOffsetX, -depthDownSampleOffsetY);
    glUniform4fv(gpupDepthDownSample_offsets, 1, depthDownSampleOffsets.toFloatPtr());
    renderScreenQuad();

    curVolumDepthFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void PipelineRenderer::renderVolumetricLightPass(const FrameBufferObject* curVolumetricFBO,
                                                 const FrameBufferObject* curVolumDepthFBO, const Matrix4& invVP,
                                                 const Vector3& cameraPos, const Vector4& lightPosRad,
                                                 const Vector4& lightColor, const Vector2& cubeShadowProjParam,
                                                 float linearDepthProjectionA, float linearDepthProjectionB) {
    curVolumetricFBO->enableRenderToColorAndDepth(0);
    curVolumetricFBO->saveAndSetViewPort();
    glClearColor(0.0f, 0.25f, 0.0f, 0.0f);
    glClearDepth(1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glActiveTextureARB(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_2D, giRaymarchNoiseTexture);
    glActiveTextureARB(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_3D, giDensityNoiseTexture);
    glActiveTextureARB(GL_TEXTURE3);
    curVolumDepthFBO->bindColorTexture(0);
    glActiveTextureARB(GL_TEXTURE2);
    cubeShadow->bindIndirectionCubeMap();
    glActiveTextureARB(GL_TEXTURE1);
    cubeShadow->bindVirtualDepthMap();
    glActiveTextureARB(GL_TEXTURE0);
    lpMainFBO->bindDepthTexture();

    gpupVolumetricPointLight->bindGPUProgram();
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_viewDepthTex, 0);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_virtualShadowCubeMapTex, 1);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_shadowCubeMapIndirectionTex, 2);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_halfDepthTex, 3);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_noise3dTex, 4);
    gpupVolumetricPointLight->setTextureToUniform(gpupVolumetricPointLight_noise2dTex, 5);
    glUniformMatrix4fv(gpupVolumetricPointLight_invVP, 1, false, invVP.toFloatPtr());
    glUniform3fv(gpupVolumetricPointLight_viewPos, 1, cameraPos.toFloatPtr());
    Vector4 volRtSizeAndInv(float(curVolumetricFBO->getWidth()), float(curVolumetricFBO->getHeight()),
                            1.0f / float(curVolumetricFBO->getWidth()), 1.0f / float(curVolumetricFBO->getHeight()));
    glUniform4fv(gpupVolumetricPointLight_rtResolutionAndInv, 1, volRtSizeAndInv.toFloatPtr());
    glUniform2f(gpupVolumetricPointLight_linearDepthParam, linearDepthProjectionA, linearDepthProjectionB);
    glUniform4fv(gpupVolumetricPointLight_lightPosRad, 1, lightPosRad.toFloatPtr());
    glUniform4fv(gpupVolumetricPointLight_lightColor, 1, lightColor.toFloatPtr());
    glUniform2fv(gpupVolumetricPointLight_cubeShadowProjParam, 1, cubeShadowProjParam.toFloatPtr());
    Vector4 noiseTexturesSize(gu2dNoiseTextureSize, gu3dNoiseTextureSize, 0.0f, 0.0f);
    glUniform4fv(gpupVolumetricPointLight_noiseTexturesSize, 1, noiseTexturesSize.toFloatPtr());
    unsigned int intNoiseOffsetX = rand01() * 128.0f * float(useTemporalNoise);
    unsigned int intNoiseOffsetY = rand01() * 128.0f * float(useTemporalNoise);
    Vector2 noiseOffset = Vector2(intNoiseOffsetX, intNoiseOffsetY);
    glUniform2fv(gpupVolumetricPointLight_noiseOffset, 1, noiseOffset.toFloatPtr());
    renderScreenQuad();
    GPUProgram::unbindGPUProgram();
    curVolumetricFBO->restoreViewPort();
    FrameBufferObject::disableRenderToColorDepth();
}

void PipelineRenderer::renderTemporalUpsamplingPass(const FrameBufferObject* curVolumetricFBO,
                                                    const FrameBufferObject* curVolumDepthFBO, const Matrix4& invVP,
                                                    const Vector3& cameraPos, float linearDepthProjectionA,
                                                    float linearDepthProjectionB, float elapsedTime,
                                                    bool historyReset) {
    if (useTemporalUpsampling <= 0 || historyReset) return;

    int prevVolumetricFboId = 1 - currentVolumetricFboId;
    const FrameBufferObject* prevVolumetricFBO = lpVolumetricFBO[prevVolumetricFboId];
    const FrameBufferObject* prevVolumDepthFBO = lpHalfResDepthFBO[prevVolumetricFboId];

    if (useTemporalUpsampling == 1) {
        glActiveTextureARB(GL_TEXTURE0);
        prevVolumetricFBO->bindColorTexture(0);

        gpupTemporalBlend->bindGPUProgram();
        gpupTemporalBlend->setTextureToUniform(gpupTemporalBlend_texVolumetricPrevFrame, 0);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        glDisable(GL_BLEND);
        FrameBufferObject::disableRenderToColorDepth();
    } else {
        glActiveTextureARB(GL_TEXTURE2);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE1);
        prevVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        prevVolumetricFBO->bindColorTexture(0);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

        gpupTemporalUpsample->bindGPUProgram();
        gpupTemporalUpsample->setTextureToUniform(gpupTemporalUpsample_texVolumetricPrevFrame, 0);
        gpupTemporalUpsample->setTextureToUniform(gpupTemporalUpsample_texVolumDepthPrevFrame, 1);
        gpupTemporalUpsample->setTextureToUniform(gpupTemporalUpsample_texVolumDepthCurrFrame, 2);

        glUniformMatrix4fv(gpupTemporalUpsample_invVP, 1, false, invVP.toFloatPtr());
        glUniformMatrix4fv(gpupTemporalUpsample_prevInvVP, 1, false, gPrevInvVP.toFloatPtr());
        glUniform3fv(gpupTemporalUpsample_viewPos, 1, cameraPos.toFloatPtr());
        glUniform3fv(gpupTemporalUpsample_prevViewPos, 1, gPrevViewPos.toFloatPtr());
        glUniform2f(gpupTemporalUpsample_linearDepthParam, linearDepthProjectionA, linearDepthProjectionB);
        glUniformMatrix4fv(gpupTemporalUpsample_prevFrameVP, 1, false, gPrevVPMatrix.toFloatPtr());

        const float temporalUpSamplingBaseFrameTime = 1 / 30.0f;
        const float timeBasedMaxContribution =
            std::max(maxCurrentFrameContribution * (std::max(0.001f, elapsedTime) / temporalUpSamplingBaseFrameTime),
                     maxCurrentFrameContribution);
        glUniform1f(gpupTemporalUpsample_timeBasedMaxContribution, timeBasedMaxContribution);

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

        glActiveTextureARB(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTextureARB(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTextureARB(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void PipelineRenderer::renderBilateralBlurPass(const FrameBufferObject* curVolumetricFBO,
                                               const FrameBufferObject* curVolumDepthFBO) {
    if (volumetricBlur == 1) {
        lpTempHalfResColorFBO->enableRenderToColorAndDepth(0);
        lpTempHalfResColorFBO->saveAndSetViewPort();
        glActiveTextureARB(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        curVolumetricFBO->bindColorTexture(0);
        gpupBilatDirBlur->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(1.0f / float(curVolumetricFBO->getWidth()), 0.0f, 0.0f, 0.0f);
            glUniform4fv(gpupBilatDirBlur_blurDirStep, 1, blurDirStep.toFloatPtr());
            gpupBilatDirBlur->setTextureToUniform(gpupBilatDirBlur_textureSrc, 0);
        }
        renderScreenQuad();
        lpTempHalfResColorFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();

        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        glActiveTextureARB(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        lpTempHalfResColorFBO->bindColorTexture(0);
        gpupBilatDirBlur->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(0.0f, 1.0f / float(curVolumetricFBO->getHeight()), 0.0f, 0.0f);
            glUniform4fv(gpupBilatDirBlur_blurDirStep, 1, blurDirStep.toFloatPtr());
            gpupBilatDirBlur->setTextureToUniform(gpupBilatDirBlur_textureSrc, 0);
        }
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();
    } else if (volumetricBlur == 2) {
        lpTempHalfResColorFBO->enableRenderToColorAndDepth(0);
        lpTempHalfResColorFBO->saveAndSetViewPort();
        glActiveTextureARB(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        curVolumetricFBO->bindColorTexture(0);
        gpupBilatDirBlur2->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(1.0f / float(curVolumetricFBO->getWidth()), 0.0f, 0.0f, 0.0f);
            glUniform4fv(gpupBilatDirBlur2_blurDirStep, 1, blurDirStep.toFloatPtr());
            gpupBilatDirBlur2->setTextureToUniform(gpupBilatDirBlur2_textureSrc, 0);
            gpupBilatDirBlur2->setTextureToUniform(gpupBilatDirBlur2_textureDepth, 1);
        }
        renderScreenQuad();
        lpTempHalfResColorFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();

        curVolumetricFBO->enableRenderToColorAndDepth(0);
        curVolumetricFBO->saveAndSetViewPort();
        glActiveTextureARB(GL_TEXTURE1);
        curVolumDepthFBO->bindColorTexture(0);
        glActiveTextureARB(GL_TEXTURE0);
        lpTempHalfResColorFBO->bindColorTexture(0);
        gpupBilatDirBlur2->bindGPUProgram();
        {
            Vector4 blurDirStep = Vector4(0.0f, 1.0f / float(curVolumetricFBO->getHeight()), 0.0f, 0.0f);
            glUniform4fv(gpupBilatDirBlur2_blurDirStep, 1, blurDirStep.toFloatPtr());
            gpupBilatDirBlur2->setTextureToUniform(gpupBilatDirBlur2_textureSrc, 0);
            gpupBilatDirBlur2->setTextureToUniform(gpupBilatDirBlur2_textureDepth, 1);
        }
        renderScreenQuad();
        curVolumetricFBO->restoreViewPort();
        FrameBufferObject::disableRenderToColorDepth();
    }
}

void PipelineRenderer::renderCompositePass(const FrameBufferObject* curVolumetricFBO, int viewportWidth,
                                           int viewportHeight) {
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_ALWAYS);

    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK);
    glViewport(0, 0, (GLsizei)viewportWidth, (GLsizei)viewportHeight);
    glActiveTextureARB(GL_TEXTURE1);
    curVolumetricFBO->bindColorTexture(0);
    glActiveTextureARB(GL_TEXTURE0);
    lpMainFBO->bindColorTexture(0);
    gpupComposite->bindGPUProgram();
    gpupComposite->setTextureToUniform(gpupComposite_hdrLinTex, 0);
    gpupComposite->setTextureToUniform(gpupComposite_hdrVolTex, 1);
    renderScreenQuad();
    GPUProgram::unbindGPUProgram();

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void PipelineRenderer::renderPipeline(const Camera3D& camera, const PointLightState& light, float totalTime,
                                      float elapsedTime, int viewportWidth, int viewportHeight, bool& historyReset,
                                      bool shadowCache, int shadowTimeSliceMode) {
    Vector4 lightPosRad = light.getPositionAndRadius(totalTime);
    Vector4 lightColor = light.getColor();

    const float mainViewNearDepth = 0.1f;
    const float mainViewFarDepth = 100.0f;
    const float linearDepthProjectionA = mainViewFarDepth / (mainViewFarDepth - mainViewNearDepth);
    const float linearDepthProjectionB =
        (-mainViewFarDepth * mainViewNearDepth) / (mainViewFarDepth - mainViewNearDepth);

    const float cubeShadowNear = 0.01f;
    const float cubeShadowFar = lightPosRad.w;
    Vector2 cubeShadowProjParam;
    cubeShadowProjParam.y = cubeShadowFar / (cubeShadowFar - cubeShadowNear);
    cubeShadowProjParam.x = cubeShadowNear * cubeShadowProjParam.y;

    Matrix4 lViewMatrix = camera.getViewMatrix();
    Matrix4 lProjectionMatrix;
    lProjectionMatrix.setPerspective(camera.fov, float(viewportWidth) / float(viewportHeight), mainViewNearDepth,
                                     mainViewFarDepth);
    Matrix4 lViewProjectionMatrix = lProjectionMatrix * lViewMatrix;
    Matrix4 invVP = lViewProjectionMatrix;
    invVP.inverse();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(lViewProjectionMatrix.toFloatPtr());

    // 1. Main Scene Pass
    renderMainScenePass(lightPosRad, lightColor);

    // 2. Shadow Map Pass
    renderShadowMapPass(lightPosRad, light.isDirty, light.isAnimated, shadowCache, shadowTimeSliceMode);

    const FrameBufferObject* curVolumetricFBO = lpVolumetricFBO[currentVolumetricFboId];
    const FrameBufferObject* curVolumDepthFBO = lpHalfResDepthFBO[currentVolumetricFboId];

    // 3. Depth Downsample Pass
    renderDepthDownsamplePass(curVolumDepthFBO);

    // 4. Volumetric Light Raymarching Pass
    renderVolumetricLightPass(curVolumetricFBO, curVolumDepthFBO, invVP, camera.getPosition(), lightPosRad, lightColor,
                              cubeShadowProjParam, linearDepthProjectionA, linearDepthProjectionB);

    // 5. Temporal Upsampling / Filter Pass
    renderTemporalUpsamplingPass(curVolumetricFBO, curVolumDepthFBO, invVP, camera.getPosition(),
                                 linearDepthProjectionA, linearDepthProjectionB, elapsedTime, historyReset);

    // 6. Bilateral Blur Pass
    renderBilateralBlurPass(curVolumetricFBO, curVolumDepthFBO);

    // 7. Composite Pass to Back Buffer
    renderCompositePass(curVolumetricFBO, viewportWidth, viewportHeight);

    // History tracking
    gPrevVPMatrix = lViewProjectionMatrix;
    gPrevInvVP = invVP;
    gPrevViewPos = camera.getPosition();
    currentVolumetricFboId = 1 - currentVolumetricFboId;
    historyReset = false;
}
