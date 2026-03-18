#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat3 modelMatrix;
uniform mat3 viewMatrix;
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

    vec3 worldPosition = modelMatrix * vec3((inPosition.xy - anchor) * worldSize, 1.f);
    vec3 cameraPosition = viewMatrix * worldPosition;
    gl_Position = projectionMatrix * vec4(cameraPosition.xy, 0.f, 1.f);
}

