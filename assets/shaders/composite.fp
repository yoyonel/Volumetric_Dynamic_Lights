varying float2 uv;

uniform sampler2D hdrLinTex;
uniform sampler2D hdrVolTex;
uniform sampler2D mainDepthTex;
uniform sampler2D lowDepthTex;
uniform float2 lowResTexelSize;
uniform float2 linearDepthParam;
uniform int useBilateralUpsample;

void main() {
    float4 hdrLin = texture2D(hdrLinTex, uv);
    float3 hdrVolRGB;

    if (useBilateralUpsample > 0) {
        float rawHiDepth = texture2D(mainDepthTex, uv).r;
        float hiLinearDepth = linearDepthParam.y / max(0.00001, (rawHiDepth - linearDepthParam.x));

        float2 lowUV = uv / lowResTexelSize - 0.5;
        float2 lowBaseUV = (floor(lowUV) + 0.5) * lowResTexelSize;
        float2 f = fract(lowUV);

        float2 uv00 = lowBaseUV;
        float2 uv10 = lowBaseUV + float2(lowResTexelSize.x, 0.0);
        float2 uv01 = lowBaseUV + float2(0.0, lowResTexelSize.y);
        float2 uv11 = lowBaseUV + lowResTexelSize;

        float3 vol00 = texture2D(hdrVolTex, uv00).rgb;
        float3 vol10 = texture2D(hdrVolTex, uv10).rgb;
        float3 vol01 = texture2D(hdrVolTex, uv01).rgb;
        float3 vol11 = texture2D(hdrVolTex, uv11).rgb;

        float rawLow00 = DecodeFloatRGBA(texture2D(lowDepthTex, uv00));
        float rawLow10 = DecodeFloatRGBA(texture2D(lowDepthTex, uv10));
        float rawLow01 = DecodeFloatRGBA(texture2D(lowDepthTex, uv01));
        float rawLow11 = DecodeFloatRGBA(texture2D(lowDepthTex, uv11));

        float lowLinear00 = linearDepthParam.y / max(0.00001, (rawLow00 - linearDepthParam.x));
        float lowLinear10 = linearDepthParam.y / max(0.00001, (rawLow10 - linearDepthParam.x));
        float lowLinear01 = linearDepthParam.y / max(0.00001, (rawLow01 - linearDepthParam.x));
        float lowLinear11 = linearDepthParam.y / max(0.00001, (rawLow11 - linearDepthParam.x));

        float s00 = (1.0 - f.x) * (1.0 - f.y);
        float s10 = f.x * (1.0 - f.y);
        float s01 = (1.0 - f.x) * f.y;
        float s11 = f.x * f.y;

        const float depthSigma = 0.5;
        float d00 = exp(-abs(lowLinear00 - hiLinearDepth) / depthSigma);
        float d10 = exp(-abs(lowLinear10 - hiLinearDepth) / depthSigma);
        float d01 = exp(-abs(lowLinear01 - hiLinearDepth) / depthSigma);
        float d11 = exp(-abs(lowLinear11 - hiLinearDepth) / depthSigma);

        float w00 = s00 * d00;
        float w10 = s10 * d10;
        float w01 = s01 * d01;
        float w11 = s11 * d11;
        float totalW = w00 + w10 + w01 + w11;

        if (totalW > 0.001) {
            hdrVolRGB = (vol00 * w00 + vol10 * w10 + vol01 * w01 + vol11 * w11) / totalW;
        } else {
            hdrVolRGB = texture2D(hdrVolTex, uv).rgb;
        }
    } else {
        hdrVolRGB = texture2D(hdrVolTex, uv).rgb;
    }

    float3 color = hdrLin.rgb + hdrVolRGB;
    gl_FragColor = float4(pow(color, float3(1.0 / 2.2)), 1.0);
}
