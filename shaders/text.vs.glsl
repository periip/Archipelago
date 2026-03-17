#version 330 core
layout (location = 0) in vec2 inPosition;
layout (location = 1) in vec2 inTexCoord;

out vec2 vTexCoords;

uniform mat4 projectionMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;
uniform vec2 offset;
uniform vec2 size;

void main()
{
    gl_Position = 
        projectionMatrix * viewMatrix * modelMatrix * 
        vec4(inPosition * size + offset, 0.0, 1.0);
    vTexCoords = inTexCoord;
}