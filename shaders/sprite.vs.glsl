#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat4 modelMatrix;

void main()
{
    vTexCoord = inTexCoord;
    gl_Position = modelMatrix * vec4(inPosition, 1.0);
}