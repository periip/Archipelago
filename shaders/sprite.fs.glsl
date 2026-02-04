#version 330 core
out vec4 fragColor;

in vec2 vTexCoord;

uniform sampler2D sampleTexture;
uniform vec4 spriteColor;

void main()
{
    fragColor = spriteColor * texture(sampleTexture, vTexCoord);
}
