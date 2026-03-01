#version 330 core

in vec2 inPosition;

uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;

void main()
{
    gl_Position = projectionMatrix * viewMatrix * vec4(inPosition, -inPosition.y, 1.0);
}
