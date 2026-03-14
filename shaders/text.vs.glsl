#version 330 core
layout (location = 0) in vec2 inPosition;
layout (location = 1) in vec2 inTexCoord;

out vec2 vTexCoords;

uniform mat3 tweenMatrix;
uniform mat4 projectionMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;
uniform vec2 offset;
uniform vec2 size;

void main()
{
    vec2 localPosition = vec2(tweenMatrix * vec3(inPosition * size + offset, 1.f));
    gl_Position = 
        projectionMatrix * viewMatrix * modelMatrix * 
        vec4(localPosition, 0.0, 1.0);
    vTexCoords = inTexCoord;
}