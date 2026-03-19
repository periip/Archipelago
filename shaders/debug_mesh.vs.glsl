#version 330 core

in vec2 inPosition;

uniform mat3 viewMatrix;
uniform mat4 projectionMatrix;

void main()
{
    gl_Position = projectionMatrix * vec4(vec2(viewMatrix * vec3(inPosition, 1.0)), 0.f, 1.f);
}
