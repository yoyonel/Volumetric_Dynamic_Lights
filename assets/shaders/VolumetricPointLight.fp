
varying float2 uv;
varying float3 viewRay;

uniform mat4 invVP;
uniform float3 viewPos;
uniform float2 linearDepthParam;
uniform float4 lightPosRad;
uniform float4 lightColor;
uniform float2 cubeShadowProjParam;

uniform sampler2D viewDepthTex;
uniform sampler2D halfDepthTex;

uniform samplerCube shadowCubeMapIndirectionTex;
uniform sampler2D virtualShadowCubeMapTex;

uniform sampler3D noise3dTex;
uniform sampler2D noise2dTex;
uniform float4 noiseTexturesSize;
uniform float2 noiseOffset;
uniform float4 rtResolutionAndInv;
uniform float phaseAnisotropy;
uniform int numRaymarchSteps;

// Henyey-Greenstein Normalized Phase Function (phase == 1.0 when g == 0.0)
float henyeyGreensteinPhase(float cosTheta, float g)
{
    float g2 = g * g;
    float denom = 1.0 + g2 - 2.0 * g * cosTheta;
    return (1.0 - g2) / max(0.0001, denom * sqrt(denom));
}


// ad-hoc Attenuation
float lighting(float4 sphereLight, float3 p)
{
    float3 L        = sphereLight.xyz - p.xyz;
    float  Ldist    = length(sphereLight.xyz - p.xyz);
    float3 Lnorm    = L / Ldist;

    float linearAtenuation = min( 1.0, max(0.0, (sphereLight.w-Ldist)/sphereLight.w));
    float attenuation = linearAtenuation ;//* min( 1.0, 1.0 / (Ldist*Ldist));
    
    return attenuation;
}

// Simple sphere intersection
void intersectSphere(float3 dO, float3 dV, out float3 i0, out float3 i1, out float iDepth0, out float iDepth1)
{
    float3 center = float3(0.0,0.0,0.0);
    float r = 4.75;

    float3 Q = lightPosRad.xyz - dO;
    float c = length(Q);
    float v = dot(Q,dV);
    float d = (lightPosRad.w*lightPosRad.w) - ( c*c - v*v );

    if(d<0.0f)
    {
        iDepth0 = iDepth1 = 0.0;
    }
    else
    {
        d = sqrt(d);
        iDepth0 = v-d;
        iDepth1 = v+d;
        i0 = dO + dV*iDepth0;
        i1 = dO + dV*iDepth1;
    }
}




void main()
{
    float2 uv2 = (uv*rtResolutionAndInv.xy + noiseOffset) / noiseTexturesSize.xx;
    float pixelRayMarchNoise = texture2D(noise2dTex,uv2).r;

    // Sample the half res min depth
    float depth = DecodeFloatRGBA(texture2D(halfDepthTex,uv).rgba);

    // Reconstruct linear distance (0..1 mapping to 0..far)
    float linearDepth01 = linearDepthParam.y / (depth - linearDepthParam.x);
    
    // Reconstruct world space position
    float3 worldPos = viewPos + viewRay*linearDepth01;
    
    // Parameters
    float3 viewVec = worldPos.xyz-viewPos;
    float worldPosDist = length(viewVec);
    float3 viewVecNorm = viewVec/worldPosDist;


    // Compute start and end of sphere light
    float3 dO = viewPos;
    float3 dV = viewVecNorm;
    float3 i0;
    float3 i1;
    float  iDepth0;
    float  iDepth1;
    intersectSphere(dO, dV, i0, i1, iDepth0, iDepth1);
    //
    float startDepth = max(0.0, iDepth0);
    startDepth = min(worldPosDist, startDepth);
    float endDepth = max(0.0, iDepth1);
    endDepth = min(worldPosDist, endDepth);

    // Early-out if ray misses light sphere or is fully occluded
    if (endDepth <= startDepth || iDepth1 <= 0.0)
    {
        gl_FragColor = float4(0.0, 0.0, 0.0, 1.0);
        return;
    }


// Some options
#define D_DEPTH_RAY_DITHER
//#define D_3D_VOLUME_NOISE
//#define D_TRAPEZIUM_INTEGRAL
//#define D_SIMPSON_INTEGRAL

    // Ray march
    const float tScat = 0.08;
    int steps = (numRaymarchSteps > 0) ? numRaymarchSteps : 11;
    float stepLen = 1.0 / float(steps);

    float stepLenWorld = stepLen * (endDepth - startDepth);
    float3 stepVec = stepLenWorld * viewVecNorm;
    float3 curPos = viewPos + viewVecNorm * startDepth;
    float scatteredLightAmount = 0.0f;

#ifdef D_DEPTH_RAY_DITHER
    curPos += stepVec * (2.0 * pixelRayMarchNoise - 1.0);
#endif

    for(float l = stepLen; l < 0.99999; l += stepLen)
    {
        curPos += stepVec;
        
        float3 lightDir = lightPosRad.xyz - curPos;
        float Ldist = length(lightDir);
        float linearAttenuation = clamp((lightPosRad.w - Ldist) / lightPosRad.w, 0.0, 1.0);
        float l1 = linearAttenuation * stepLenWorld * tScat;

        // Sample the virtual depth cubemap
        float3 lightDirNorm = -lightDir / Ldist;
        vec2 indirection = textureCube(shadowCubeMapIndirectionTex, lightDirNorm).ra;
        float lightPointDepth = texture2D(virtualShadowCubeMapTex, indirection).r;
        
        // Compute the depth map value for the current position
        float3 lightDirAbs = abs(lightDir);
        float lightDirDepth = max(lightDirAbs.x, max(lightDirAbs.y, lightDirAbs.z));
        float curPosDepth = (-1.0 / lightDirDepth) * cubeShadowProjParam.x + cubeShadowProjParam.y;
        float shadow = (lightPointDepth > curPosDepth) ? 1.0 : 0.0;
        float phase = (abs(phaseAnisotropy) < 0.001) ? 1.0 : henyeyGreensteinPhase(dot(lightDir / Ldist, viewVecNorm), phaseAnisotropy);

        scatteredLightAmount += l1 * shadow * phase;
    }
    
#ifdef D_TRAPEZIUM_INTEGRAL
    scatteredLightAmount *= 0.5;
#elif defined(D_SIMPSON_INTEGRAL)
    scatteredLightAmount *= 3.0/8.0;
#endif

    gl_FragColor = float4(scatteredLightAmount * lightColor.rgb, 1.0);
}






