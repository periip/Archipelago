#version 330 core
out vec4 fragColor;

in vec2 vTexCoord;

uniform mat3 modelMatrix;
uniform mat3 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec2 worldSize;
uniform vec2 anchor;

uniform sampler2D sampleTexture;
uniform vec2 sampleTextureSize;
uniform vec4 outlineColor;
uniform vec2 screenResolution;
uniform float outlineSize;

uniform ivec2 imageSize;
uniform ivec2 subspacePosition;
uniform ivec2 textureSize;

void main()
{
    // In a nutshell: we want conversion between texture space and screen space
    vec3 horizontalCameraMaxPos = viewMatrix * modelMatrix * vec3((vec2(1.f / (1.f + outlineSize), 0.f) - anchor) * worldSize, 1.f);
    vec3 verticalCameraMaxPos = viewMatrix * modelMatrix * vec3((vec2(0.f, 1.f / (1.f + outlineSize)) - anchor) * worldSize, 1.f);
    vec3 cameraOriginPos = viewMatrix * modelMatrix * vec3((vec2(0.f) - anchor) * worldSize, 1.f);

    vec4 horizontalMaxPos = projectionMatrix * vec4(horizontalCameraMaxPos.xy, 0.f, 1.f);
    vec4 verticalMaxPos = projectionMatrix * vec4(verticalCameraMaxPos.xy, 0.f, 1.f);
    vec4 originPos = projectionMatrix * vec4(cameraOriginPos.xy, 0.f, 1.f);

    vec2 ndcHorizontalPos = horizontalMaxPos.xy / horizontalMaxPos.w;
    vec2 ndcVerticalPos = verticalMaxPos.xy / verticalMaxPos.w;
    vec2 ndcOriginPos = originPos.xy / originPos.w;

    vec2 screenHorizontalPos = (ndcHorizontalPos * 0.5f + 0.5f) * screenResolution;
    vec2 screenVerticalPos = (ndcVerticalPos * 0.5f + 0.5f) * screenResolution;
    vec2 screenOriginPos = (ndcOriginPos * 0.5f + 0.5f) * screenResolution;

    vec2 horizontalVector = screenHorizontalPos - screenOriginPos;
    vec2 verticalVector = screenVerticalPos - screenOriginPos;

    mat2 imageToScreen = mat2(horizontalVector, verticalVector);
    // This is actually solving system of two equations :)
    mat2 screenToImage = inverse(imageToScreen);
    
    // Calculate image size in normalized space
    vec2 axis = vec2(imageSize) / vec2(textureSize);
    // Calculate the bottom left corner in normalized coordinates
    vec2 origin = vec2(subspacePosition) / vec2(textureSize);
    float weight = 0.f;
    int limit = int(ceil(6 * outlineSize)) + int(int(ceil(6 * outlineSize)) % 2 == 0);

    for (int i = -limit / 2; i <= limit / 2; ++i) {
        for (int j = -limit / 2; j <= limit / 2; ++j) {
            vec2 texDelta = (screenToImage * vec2(float(i), float(j))) * axis;
            vec2 sampleCoord = vTexCoord + texDelta;
            int val = int(all(greaterThanEqual(sampleCoord, origin)) && all(lessThanEqual(sampleCoord, origin + axis))) * int(round(texture(sampleTexture, sampleCoord).a));
            // Gaussian kernel
            weight += float(val) / (sqrt(2.f * acos(-1.f)) * outlineSize) * exp(-(pow(float(i), 2.f) + pow(float(j), 2.f)) / (2.f * pow(outlineSize, 2.f)));
            // Box kernel
            // weight += float(val) / pow(limit, 2.f);
        }
    }

    if (weight < 0.1f) {
        discard;
    }


    // Do some simple lerping to avoid too sharp outline
    fragColor = vec4(outlineColor.xyz, clamp((weight - 0.1f) / 0.09f * outlineColor.a, 0.f, outlineColor.a));
    // fragColor = vec4(vec3(1.f), screenToImage );
}
