
varying float2      uv;

uniform sampler2D   hdrLinTex;
uniform sampler2D   hdrVolTex;


uniform sampler2D hiResDepthTex;
uniform sampler2D halfDepthTex;

uniform float4 upsampleOffsets;

uniform float4 rtResolutionAndInv;



void main()
{
    float4 hdrVol = texture2D(hdrVolTex, uv);
    float4 hdrLin = texture2D(hdrLinTex, uv);
    float3 color = hdrLin.rgb + hdrVol.rgb;
    gl_FragColor = float4(pow(color, float3(1.0 / 2.2)), 1.0);
}




