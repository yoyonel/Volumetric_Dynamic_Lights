
varying float2      uv;

uniform sampler2D   hiResDepthTex;
uniform float4      offsets;






void main()
{
    float depth00 = texture2D(hiResDepthTex, uv + offsets.xy).r;
    float depth01 = texture2D(hiResDepthTex, uv + offsets.xw).r;
    float depth11 = texture2D(hiResDepthTex, uv + offsets.zw).r;
    float depth10 = texture2D(hiResDepthTex, uv + offsets.zy).r;

    float dMin = min(min(depth00, depth01), min(depth11, depth10));
    float dMax = max(max(depth00, depth01), max(depth11, depth10));

    // Rank filter: median of 4 samples eliminates 1-pixel thin silhouette dilation
    float dMid1 = max(min(depth00, depth01), min(depth11, depth10));
    float dMid2 = min(max(depth00, depth01), max(depth11, depth10));
    float dMedian = (dMid1 + dMid2) * 0.5;
    float dAvg = (depth00 + depth01 + depth11 + depth10) * 0.25;

    float downsampledDepth = (dMax - dMin > 0.02) ? dMedian : dAvg;

#ifdef D_DEPTH_PACKED_AS_RGBA
    gl_FragColor = downsampledDepth == 1.0 ? float4(1.0, 0.0, 0.0, 0.0) : EncodeFloatRGBA(downsampledDepth);
#else
    gl_FragColor = EncodeFloatRGBA(downsampledDepth);
#endif
    
    // That does not work :(
    //gl_FragDepth = 0.5;//min( min(depth00,depth01) , min(depth11,depth10) );
}
