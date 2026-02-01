#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;


void main()
{
    vTexCoord = inTexCoord;
    gl_Position = vec4(inPosition, 1.0);
}