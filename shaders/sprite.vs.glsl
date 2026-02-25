#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;

void main()
{
    vTexCoord = inTexCoord;
    gl_Position = 
        projectionMatrix * viewMatrix * modelMatrix * vec4(inPosition, 1.f);
}
