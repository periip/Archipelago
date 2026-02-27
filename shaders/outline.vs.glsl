#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
uniform float outlineSize;

uniform sampler2D sampleTexture;

uniform ivec2 imageSize;
uniform ivec2 subspacePosition;
uniform ivec2 textureSize;

void main()
{
    // Calculate image size in normalized space
    vec2 axis = vec2(imageSize) / vec2(textureSize);
    // Calculate the bottom left corner in normalized coordinates
    vec2 origin = vec2(subspacePosition) / vec2(textureSize);

    vTexCoord = origin + axis * ((1.f + outlineSize) * inTexCoord - vec2(outlineSize / 2.f));
    // vTexCoord = vec2(originX + axisX * inTexCoord.x, originY + axisY * inTexCoord.y);

    gl_Position = 
        projectionMatrix * viewMatrix * modelMatrix * vec4(inPosition, 1.f);
}

