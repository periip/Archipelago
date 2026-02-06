#version 330 core
out vec2 vTexCoord;
out vec2 vPosition;

in vec2 inPosition;

void main()
{
    vTexCoord = (inPosition.xy + 1.f) / 2.f;
    vPosition = inPosition;
    gl_Position = vec4(inPosition, 0.0, 1.0);
}