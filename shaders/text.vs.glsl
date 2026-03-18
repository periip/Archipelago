#version 330 core
layout (location = 0) in vec2 inPosition;
layout (location = 1) in vec2 inTexCoord;

out vec2 vTexCoords;

uniform mat4 projectionMatrix;
uniform mat3 viewMatrix;
uniform mat3 modelMatrix;
uniform vec2 offset;
uniform vec2 size;

void main()
{
    vec3 worldPosition = modelMatrix * vec3(inPosition * size + offset, 1.f);
    vec3 cameraPosition = viewMatrix * worldPosition;
    gl_Position = projectionMatrix * vec4(cameraPosition.xy, 0.f, 1.f);
    vTexCoords = inTexCoord;
}