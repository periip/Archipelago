#version 330

uniform sampler2D screenTexture;
uniform float timePercentage;

in vec2 vTexCoord;

layout(location = 0) out vec4 color;

void main()
{
    vec4 blueTint = vec4(136, 118, 163, 255) / 255.f;
    vec4 orangeTint = vec4(219, 192, 162, 255) / 255.f;
    vec4 whiteTint = vec4(1.f);
    color = texture(screenTexture, vTexCoord);
    if (timePercentage < 0.2f) {
        color *= mix(blueTint, orangeTint, timePercentage / 0.2f);
    } else if (timePercentage < 0.4f) {
        color *= mix(orangeTint, whiteTint, (timePercentage - 0.2f) / 0.2f);
    } else if (timePercentage < 0.6f) {
        color *= mix(whiteTint, orangeTint, (timePercentage - 0.4f) / 0.2f);
    } else if (timePercentage < 0.8f) {
        color *= mix(orangeTint, blueTint, (timePercentage - 0.6f) / 0.2f);
    } else {
        color *= blueTint;
    }

    color = clamp(color, 0.f, 1.f);
}
