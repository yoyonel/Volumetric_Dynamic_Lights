#ifndef PIPELINE_RENDERER_H
#define PIPELINE_RENDERER_H

#ifdef __linux__
#include <GL/glew.h>

#include <GL/glut.h>
#else
#include <glew/glew.h>

#include <glut/glut.h>
#endif

#include "math/MathLib.h"
#include "render/CubeBufferObject.h"
#include "render/FrameBufferObject.h"
#include "render/ShaderManager/GPUProgramManager.h"
#include "scene/Camera3D.h"
#include "scene/Scene.h"

class PipelineRenderer {
   public:
    PipelineRenderer();
    ~PipelineRenderer();

    bool init();
    void shutdown();

    void createFBOs(int w, int h, int resDiv);
    void releaseFBOs();
    void rebuildCubeShadow(unsigned int res);

    void renderPipeline(const Camera3D& camera, const PointLightState& light, float totalTime, float elapsedTime,
                        int viewportWidth, int viewportHeight, bool& historyReset, bool shadowCache,
                        int shadowTimeSliceMode);

    static bool captureScreenshotPNG(const char* filepath, int width, int height);
    static bool dumpTexturePNG(const char* filepath, GLuint texId, int width, int height);

    // FBO getters
    const FrameBufferObject* getMainFBO() const { return lpMainFBO; }
    const FrameBufferObject* getVolumetricFBO(int idx) const { return lpVolumetricFBO[idx]; }
    const FrameBufferObject* getHalfResDepthFBO(int idx) const { return lpHalfResDepthFBO[idx]; }
    int getCurrentVolumetricFboId() const { return currentVolumetricFboId; }

    // Shaders getters
    const GPUProgram* getSurfaceShader() const { return gpupSurface; }
    GLuint getSurfaceObjectMatUniform() const { return gpupSurface_objectMat; }

    // Tuning & options
    bool useBilateralUpsampling = true;
    bool useTemporalNoise = true;
    int useTemporalUpsampling = 2;  // 0=Off, 1=Blend, 2=TAA Upsampling
    int volumetricBlur = 2;         // 0=Off, 1=5-tap Bilateral, 2=9-tap Bilateral
    float maxCurrentFrameContribution = 0.3f;
    bool depthAsRGBA = false;

   private:
    void renderShadowMapPass(const Vector4& lightPosRad, bool isDirty, bool isAnimated, bool shadowCache,
                             int shadowTimeSliceMode);
    void renderMainScenePass(const Vector4& lightPosRad, const Vector4& lightColor);
    void renderDepthDownsamplePass(const FrameBufferObject* curVolumDepthFBO);
    void renderVolumetricLightPass(const FrameBufferObject* curVolumetricFBO, const FrameBufferObject* curVolumDepthFBO,
                                   const Matrix4& invVP, const Vector3& cameraPos, const Vector4& lightPosRad,
                                   const Vector4& lightColor, const Vector2& cubeShadowProjParam,
                                   float linearDepthProjectionA, float linearDepthProjectionB);
    void renderTemporalUpsamplingPass(const FrameBufferObject* curVolumetricFBO,
                                      const FrameBufferObject* curVolumDepthFBO, const Matrix4& invVP,
                                      const Vector3& cameraPos, float linearDepthProjectionA,
                                      float linearDepthProjectionB, float elapsedTime, bool historyReset);
    void renderBilateralBlurPass(const FrameBufferObject* curVolumetricFBO, const FrameBufferObject* curVolumDepthFBO);
    void renderCompositePass(const FrameBufferObject* curVolumetricFBO, int viewportWidth, int viewportHeight);

    // GPU Programs & Uniforms
    const GPUProgram* gpupSurface = nullptr;
    GLuint gpupSurface_lightPosRad = 0;
    GLuint gpupSurface_lightColor = 0;
    GLuint gpupSurface_objectMat = 0;

    const GPUProgram* gpupVolumetricPointLight = nullptr;
    GLuint gpupVolumetricPointLight_viewDepthTex = 0;
    GLuint gpupVolumetricPointLight_virtualShadowCubeMapTex = 0;
    GLuint gpupVolumetricPointLight_shadowCubeMapIndirectionTex = 0;
    GLuint gpupVolumetricPointLight_halfDepthTex = 0;
    GLuint gpupVolumetricPointLight_noise3dTex = 0;
    GLuint gpupVolumetricPointLight_noise2dTex = 0;
    GLuint gpupVolumetricPointLight_invVP = 0;
    GLuint gpupVolumetricPointLight_viewPos = 0;
    GLuint gpupVolumetricPointLight_rtResolutionAndInv = 0;
    GLuint gpupVolumetricPointLight_linearDepthParam = 0;
    GLuint gpupVolumetricPointLight_lightPosRad = 0;
    GLuint gpupVolumetricPointLight_lightColor = 0;
    GLuint gpupVolumetricPointLight_cubeShadowProjParam = 0;
    GLuint gpupVolumetricPointLight_noiseTexturesSize = 0;
    GLuint gpupVolumetricPointLight_noiseOffset = 0;

    const GPUProgram* gpupBilatDirBlur = nullptr;
    GLuint gpupBilatDirBlur_blurDirStep = 0;
    GLuint gpupBilatDirBlur_textureSrc = 0;

    const GPUProgram* gpupBilatDirBlur2 = nullptr;
    GLuint gpupBilatDirBlur2_blurDirStep = 0;
    GLuint gpupBilatDirBlur2_textureSrc = 0;
    GLuint gpupBilatDirBlur2_textureDepth = 0;

    const GPUProgram* gpupTemporalBlend = nullptr;
    GLuint gpupTemporalBlend_texVolumetricPrevFrame = 0;

    const GPUProgram* gpupTemporalUpsample = nullptr;
    GLuint gpupTemporalUpsample_texVolumetricPrevFrame = 0;
    GLuint gpupTemporalUpsample_texVolumDepthPrevFrame = 0;
    GLuint gpupTemporalUpsample_texVolumDepthCurrFrame = 0;
    GLuint gpupTemporalUpsample_invVP = 0;
    GLuint gpupTemporalUpsample_prevInvVP = 0;
    GLuint gpupTemporalUpsample_viewPos = 0;
    GLuint gpupTemporalUpsample_prevViewPos = 0;
    GLuint gpupTemporalUpsample_linearDepthParam = 0;
    GLuint gpupTemporalUpsample_prevFrameVP = 0;
    GLuint gpupTemporalUpsample_timeBasedMaxContribution = 0;

    const GPUProgram* gpupDepthDownSample = nullptr;
    GLuint gpupDepthDownSample_hiResDepthTex = 0;
    GLuint gpupDepthDownSample_offsets = 0;

    const GPUProgram* gpupComposite = nullptr;
    GLuint gpupComposite_hdrLinTex = 0;
    GLuint gpupComposite_hdrVolTex = 0;

    // Textures
    GLuint giRenderedTexture = 0;
    GLuint giRedTexture = 0;
    GLuint giDensityNoiseTexture = 0;
    GLuint giRaymarchNoiseTexture = 0;
    unsigned int gu2dNoiseTextureSize = 8;
    unsigned int gu3dNoiseTextureSize = 16;

    // Frame Buffers
    FrameBufferObject* lpMainFBO = nullptr;
    FrameBufferObject* lpVolumetricFBO[2] = {nullptr, nullptr};
    FrameBufferObject* lpHalfResDepthFBO[2] = {nullptr, nullptr};
    FrameBufferObject* lpTempHalfResColorFBO = nullptr;
    CubeBufferObject* cubeShadow = nullptr;
    int currentVolumetricFboId = 0;

    // Temporal History
    Matrix4 gPrevVPMatrix;
    Matrix4 gPrevInvVP;
    Vector3 gPrevViewPos;
};

extern PipelineRenderer gPipelineRenderer;

#endif  // PIPELINE_RENDERER_H
