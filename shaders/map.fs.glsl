#version 330

uniform sampler2D screenTexture;
uniform sampler2D grassTexture;
uniform vec3 grassTileColor;
uniform vec2 playerPosition;

in vec2 vTexCoord;
in vec2 vPosition;

layout(location = 0) out vec4 color;

void main()
{
    vec2 size = textureSize(screenTexture, 0);
    vec4 screenColor = texture(screenTexture, vTexCoord);
    vec4 grassColor = texture(grassTexture, (vec2(playerPosition.x / 16.f, playerPosition.y / 16.f * size.x / size.y) + vPosition) * vec2(32.f / 16.f, 32.f / 16.f / size.x * size.y));
    vec3 cmpColor = abs(grassTileColor.rgb - screenColor.rgb);
    float factor = clamp(exp(exp(max(max(cmpColor.r, cmpColor.g), cmpColor.b)) - 1.f) - 1.f, 0.f, 1.f);
    color = vec4(factor * screenColor.rgb + (1.f - factor) * grassTileColor * grassColor.rgb, screenColor.a);
    // color = grassColor;
    // color = vec4(vec3(factor), 1.f);
}
