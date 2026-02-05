#version 330

uniform sampler2D screenTexture;

in vec2 vTexCoord;

layout(location = 0) out vec4 color;

void main()
{
    color = texture(screenTexture, vTexCoord);
    // color = vec4(1.f);
}
