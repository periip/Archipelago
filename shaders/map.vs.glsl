#version 330 core

in vec2 inPosition;
in vec2 inTileOffset;
in vec2 inTileSize;
in vec2 inSrcOffset;
in int inHFlip;
in int inVFlip;
in int inDiagFlip;

out vec2 vTexCoord;
out vec2 vPosition;
out vec2 vTileOffset;
out vec2 vTileSize;
out vec2 vSrcOffset;
flat out int vFlipFlags;

uniform vec2 mapSize;

void main()
{
    vec2 localUV = (inPosition + 1.0) / 2.0;

    vec2 pixelPos = inTileOffset + localUV * inTileSize;
    vec2 ndc = (pixelPos / mapSize) * 2.0 - 1.0;
    ndc.y = -ndc.y;  // Tiled Y=0 is top, OpenGL Y=0 is bottom: flip to match OpenGL

    vTexCoord = localUV;
    vPosition = ndc;
    vTileOffset = inTileOffset;
    vTileSize = inTileSize;
    vSrcOffset = inSrcOffset;
    
    // Encode flip flags as a bitmask for the fragment shader
    vFlipFlags = inHFlip | (inVFlip << 1) | (inDiagFlip << 2);
    
    gl_Position = vec4(ndc, 0.0, 1.0);
}