#ifndef PIPELINE_RENDERER_H
#define PIPELINE_RENDERER_H

#ifdef __linux__
#include <GL/glew.h>

#include <GL/glut.h>
#else
#include <glew/glew.h>

#include <glut/glut.h>
#endif

#include <memory>

#include "math/MathLib.h"
#include "render/CubeBufferObject.h"
#include "render/FrameBufferObject.h"
#include "render/ShaderManager/GPUProgramManager.h"
#include "scene/Camera3D.h"
#include "scene/Scene.h"

struct ViewportDimension {
    int width = 1280;
    int height = 720;
};

struct LinearDepthProjection {
    float paramA = 0.0f;
    float paramB = 0.0f;
};

struct VolumetricRaymarchParams {
    Matrix4 invVP;
    Vector3 cameraPos;
    Vector4 lightPosRad;
    Vector4 lightColor;
    Vector2 cubeShadowProjParam;
    LinearDepthProjection linearDepth;
};

struct TemporalUpsampleParams {
    Matrix4 invVP;
    Vector3 cameraPos;
    LinearDepthProjection linearDepth;
    float elapsedTime = 0.0f;
    bool historyReset = false;
};

struct FrameRenderParams {
    const Camera3D& camera;
    PointLightState* lights = gPointLights;
    int numLights = MAX_SCENE_LIGHTS;
    float totalTime = 0.0f;
    float elapsedTime = 0.0f;
    ViewportDimension viewport;
    bool& historyReset;
    bool shadowCache = true;
    int shadowTimeSliceMode = 1;
};

class PipelineRenderer {
   public:
    PipelineRenderer();
    ~PipelineRenderer();

    bool init();
    void shutdown();

    void createFBOs(int w, int h, int resDiv);
    void releaseFBOs();
    void rebuildCubeShadow(unsigned int res);

    void renderPipeline(const FrameRenderParams& params);

    static bool captureScreenshotPNG(const char* filepath, int width, int height);
    static bool dumpTexturePNG(const char* filepath, GLuint texId, int width, int height);

    // FBO getters
    const FrameBufferObject* getMainFBO() const { return lpMainFBO.get(); }
    const FrameBufferObject* getVolumetricFBO(int idx) const { return lpVolumetricFBO[idx].get(); }
    const FrameBufferObject* getHalfResDepthFBO(int idx) const { return lpHalfResDepthFBO[idx].get(); }
    const FrameBufferObject* getFinalVolumetricFBO() const {
        if (volumetricBlur > 0 && lpTempHalfResColorFBO[1]) {
            return lpTempHalfResColorFBO[1].get();
        }
        return getCurVolumetricFBO();
    }
    int getCurrentVolumetricFboId() const { return currentVolumetricFboId; }

    // Shaders getters
    const GPUProgram* getSurfaceShader() const { return gpupSurface; }
    GLuint getSurfaceObjectMatUniform() const { return gpupSurface_objectMat; }

    // Tuning & options
    bool useBilateralUpsampling = true;
    bool useTemporalNoise = true;
    int useTemporalUpsampling = 2;  // 0=Off, 1=Blend, 2=TAA Upsampling
    int volumetricBlur = 2;         // 0=Off, 1=5-tap Bilateral, 2=9-tap Bilateral
    float maxCurrentFrameContribution = 0.5f;
    float phaseAnisotropy = 0.0f;  // Mie scattering anisotropy (-1 to 1)
    int numRaymarchSteps = 11;     // Raymarching step count [4..64]
    bool depthAsRGBA = false;

   private:
    const FrameBufferObject* getCurVolumetricFBO() const { return lpVolumetricFBO[currentVolumetricFboId].get(); }
    const FrameBufferObject* getCurVolumDepthFBO() const { return lpHalfResDepthFBO[currentVolumetricFboId].get(); }

    void renderShadowMapPass(int lightIdx, const Vector4& lightPosRad, PointLightState& light, bool shadowCache,
                             int shadowTimeSliceMode);
    void renderMainScenePass(const Matrix4& viewProjMatrix, const PointLightState* lights, int numLights,
                             float totalTime);
    void renderDepthDownsamplePass();
    void renderVolumetricLightPass(const Matrix4& invVP, const Vector3& cameraPos,
                                   const LinearDepthProjection& linearDepth, const PointLightState* lights,
                                   int numLights, float totalTime);
    void renderTemporalUpsamplingPass(const TemporalUpsampleParams& params);
    void renderBilateralBlurPass();
    void renderCompositePass(ViewportDimension viewport, LinearDepthProjection linearDepth);

    // GPU Programs & Uniforms
    const GPUProgram* gpupSurface = nullptr;
    GLuint gpupSurface_viewProjMat = 0;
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
    GLuint gpupVolumetricPointLight_phaseAnisotropy = 0;
    GLuint gpupVolumetricPointLight_numRaymarchSteps = 0;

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
    GLuint gpupComposite_mainDepthTex = 0;
    GLuint gpupComposite_lowDepthTex = 0;
    GLuint gpupComposite_lowResTexelSize = 0;
    GLuint gpupComposite_linearDepthParam = 0;
    GLuint gpupComposite_useBilateralUpsample = 0;

    // Textures
    GLuint giRenderedTexture = 0;
    GLuint giRedTexture = 0;
    GLuint giDensityNoiseTexture = 0;
    GLuint giRaymarchNoiseTexture = 0;
    unsigned int gu2dNoiseTextureSize = 8;
    unsigned int gu3dNoiseTextureSize = 16;

    // Frame Buffers (RAII managed)
    std::unique_ptr<FrameBufferObject> lpMainFBO;
    std::unique_ptr<FrameBufferObject> lpVolumetricFBO[2];
    std::unique_ptr<FrameBufferObject> lpHalfResDepthFBO[2];
    std::unique_ptr<FrameBufferObject> lpTempHalfResColorFBO[2];
    std::unique_ptr<CubeBufferObject> cubeShadows[MAX_SCENE_LIGHTS];
    int currentVolumetricFboId = 0;

    // Temporal History
    Matrix4 gPrevVPMatrix;
    Matrix4 gPrevInvVP;
    Vector3 gPrevViewPos;
};

extern PipelineRenderer gPipelineRenderer;

#endif  // PIPELINE_RENDERER_H
