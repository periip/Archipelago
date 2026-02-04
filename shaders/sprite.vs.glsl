#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec2 sampleTextureSize;
uniform mat4 tweenAfterMatrix;
uniform mat4 tweenBeforeMatrix;

void main()
{
    vTexCoord = inTexCoord;
    gl_Position = 
        projectionMatrix * viewMatrix * 
        tweenAfterMatrix * modelMatrix * tweenBeforeMatrix * 
        vec4(inPosition.xy * sampleTextureSize, inPosition.z, 1.0);
}