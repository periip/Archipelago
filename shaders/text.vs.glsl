#version 330 core
// layout (location = 0) in vec4 vertex; // <vec2 pos, vec2 tex>

layout (location = 0) in vec2 inPosition;
layout (location = 1) in vec2 inTexCoord;

out vec2 TexCoords;

uniform mat4 projection;

void main()
{
    gl_Position = projection * vec4(inPosition, 0.0, 1.0);
    TexCoords = inTexCoord;
}