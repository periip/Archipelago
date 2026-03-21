#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat3 modelMatrix;
uniform mat3 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec2 worldSize;
uniform vec2 anchor;
uniform float bottomY;

uniform sampler2D sampleTexture;

uniform ivec2 imageSize;
uniform ivec2 subspacePosition;
uniform ivec2 textureSize;

void main()
{
    vec2 axis = vec2(imageSize) / vec2(textureSize);
    vec2 origin = vec2(subspacePosition) / vec2(textureSize);

    vTexCoord = origin + axis * inTexCoord;
    vec3 worldPosition = modelMatrix * vec3((inPosition.xy - anchor) * worldSize, 1.f);
    vec3 cameraPosition = viewMatrix * worldPosition;

    // Choose z-value based on the lowest point of the sprite
    cameraPosition.z = -bottomY;    

    gl_Position = projectionMatrix * vec4(cameraPosition, 1.f);
}
