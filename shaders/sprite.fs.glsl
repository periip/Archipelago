#version 330 core
out vec4 fragColor;

in vec2 vTexCoord;

uniform sampler2D sampleTexture;
uniform vec4 spriteColor;

uniform vec2 imageSize;
uniform vec2 subspacePosition;
uniform vec2 textureSize;

void main()
{
    // vec2 axisLength = vec2(imageSize.x / textureSize.x, imageSize.y / textureSize.y);

    // float axisX = imageSize.x/textureSize.x;
    // float axisY = imageSize.y/textureSize.y;

    // vec2 origin = vec2(subspacePosition.x / textureSize.x, subspacePosition.y / textureSize.y);

    // float originX = subspacePosition.x/textureSize.x;
    // float originY = subspacePosition.y/textureSize.y;

    // vec2 newTexCoord = vec2(originX + axisX * vTexCoord.x, originY + axisY * vTexCoord.y);

    vec4 textureColor = texture(sampleTexture, vTexCoord);

    float alpha = spriteColor.a * textureColor.a;
    if (alpha < 0.01f) {
        discard;
    }
    fragColor = vec4(alpha * spriteColor.xyz * textureColor.xyz, alpha);
}
