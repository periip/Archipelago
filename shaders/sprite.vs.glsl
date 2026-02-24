#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec2 sampleTextureSize;

uniform sampler2D sampleTexture;

uniform vec2 imageSize;
uniform vec2 subspacePosition;
uniform vec2 textureSize;

void main()
{
    float axisX = imageSize.x/textureSize.x;
    float axisY = imageSize.y/textureSize.y;

    float originX = subspacePosition.x/textureSize.x;
    float originY = subspacePosition.y/textureSize.y;

    vTexCoord = vec2(originX + axisX * inTexCoord.x, originY + axisY * inTexCoord.y);
    // vTexCoord = inTexCoord;

    gl_Position = 
        projectionMatrix * viewMatrix * modelMatrix * 
        vec4(inPosition.xy * sampleTextureSize, inPosition.z, 1.0);
}