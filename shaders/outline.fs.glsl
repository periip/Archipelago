#version 330 core
out vec4 fragColor;

in vec2 vTexCoord;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;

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
    vec4 horizontalMaxPos = (projectionMatrix * viewMatrix * modelMatrix * vec4(1.f / (1.f + outlineSize), 0.f, 0.f, 1.f));
    vec4 verticalMaxPos = (projectionMatrix * viewMatrix * modelMatrix * vec4(0.f, 1.f / (1.f + outlineSize), 0.f, 1.f));
    vec4 originPos = (projectionMatrix * viewMatrix * modelMatrix * vec4(0.f, 0.f, 0.f, 1.f));

    vec2 ndcHorizontalPos = horizontalMaxPos.xy / horizontalMaxPos.w;
    vec2 ndcVerticalPos = verticalMaxPos.xy / verticalMaxPos.w;
    vec2 ndcOriginPos = originPos.xy / originPos.w;

    vec2 screenHorizontalPos = (ndcHorizontalPos * 0.5f + 0.5f) * screenResolution;
    vec2 screenVerticalPos = (ndcVerticalPos * 0.5f + 0.5f) * screenResolution;
    vec2 screenOriginPos = (ndcOriginPos * 0.5f + 0.5f) * screenResolution;

    vec2 horizontalVector = screenHorizontalPos - screenOriginPos;
    vec2 verticalVector = screenVerticalPos - screenOriginPos;

    mat2 imageToScreen = mat2(horizontalVector, verticalVector);
    mat2 screenToImage = inverse(imageToScreen);
    
    // Calculate image size in normalized space
    vec2 axis = vec2(imageSize) / vec2(textureSize);
    // Calculate the bottom left corner in normalized coordinates
    vec2 origin = vec2(subspacePosition) / vec2(textureSize);
    int count = 0;
    // float count = 0.f;
    int limit = int(ceil(6 * outlineSize)) + int(int(ceil(6 * outlineSize)) % 2 == 0);
    for (int i = -limit / 2; i <= limit / 2; ++i) {
        for (int j = -limit / 2; j <= limit / 2; ++j) {
            vec2 texDelta = (screenToImage * vec2(float(i), float(j))) * axis;
            vec2 sampleCoord = vTexCoord + texDelta;
            int val = int(all(greaterThanEqual(sampleCoord, origin)) && all(lessThanEqual(sampleCoord, origin + axis))) * int(ceil(texture(sampleTexture, sampleCoord).a));
            count += val;
            // count += float(val) / (2.f * acos(-1.f) * pow(outlineSize, 2.f)) * exp(-(pow(float(i), 2.f) + pow(float(j), 2.f)) / (2.f * outlineSize));
        }
    }

    if (count == 0) {
        discard;
    }

    fragColor = outlineColor;
}
