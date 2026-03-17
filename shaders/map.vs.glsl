#version 330 core

in vec2 inPosition;
out vec2 vTexCoord;
out vec2 vPosition;
out vec2 vTileOffset;
out vec2 vTileSize;
flat out int vFlipFlags;

uniform vec2 tileOffset;
uniform vec2 tileSize;
uniform vec2 mapSize;
uniform bool hFlip;
uniform bool vFlip;
uniform bool diagFlip;

void main()
{
    vec2 localUV = (inPosition + 1.0) / 2.0;

    vec2 pixelPos = tileOffset + localUV * tileSize;
    vec2 ndc = (pixelPos / mapSize) * 2.0 - 1.0;
    ndc.y = -ndc.y;  // Tiled Y=0 is top, OpenGL Y=0 is bottom: flip to match OpenGL

    vTexCoord = localUV;
    vPosition = ndc;
    vTileOffset = tileOffset;
    vTileSize = tileSize;
    
    // Encode flip flags as a bitmask for the fragment shader
    vFlipFlags = (hFlip ? 1 : 0) | ((vFlip ? 1 : 0) << 1) | ((diagFlip ? 1 : 0) << 2);
    
    gl_Position = vec4(ndc, 0.0, 1.0);
}