#version 330 core
out vec2 vTexCoord;

in vec2 inPosition;
in vec2 inTexCoord;

uniform mat3 tweenMatrix;
uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec2 worldSize;
uniform vec2 anchor;
uniform float outlineSize;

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

    vec2 localPosition = vec2(tweenMatrix * vec3((inPosition.xy - anchor) * worldSize, 1.f));
    gl_Position =
        projectionMatrix * viewMatrix * modelMatrix * vec4(localPosition, 0.f, 1.f);
}

