#version 330 core
out vec2 vTexCoord;
out vec4 vWorldPos;

uniform mat4 invViewProjection;

in vec2 inPosition;

void main()
{
    vTexCoord = (inPosition.xy + 1.f) / 2.f;
    vWorldPos = invViewProjection * vec4(inPosition, 0.0, 1.0);
    gl_Position = vec4(inPosition, 0.0, 1.0);
}
