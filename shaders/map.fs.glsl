#version 330 core

uniform sampler2D mapTexture;
uniform vec2 srcOffset;
uniform vec2 tileSize;

in vec2 vTexCoord;
in vec2 vTileOffset;
in vec2 vTileSize;

layout(location = 0) out vec4 color;

void main()
{
    vec2 texSize = vec2(textureSize(mapTexture, 0));
    vec2 uv = (srcOffset + vTexCoord * tileSize) / texSize;
    color = texture(mapTexture, uv);
}