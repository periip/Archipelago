#version 330 core

uniform sampler2D mapTexture;
uniform vec2 srcOffset;
uniform vec2 tileSize;

in vec2 vTexCoord;
in vec2 vTileOffset;
in vec2 vTileSize;
flat in int vFlipFlags;

layout(location = 0) out vec4 color;

void main()
{
    vec2 uv = vTexCoord;
    
    // Extract individual flip flags
    int hFlip = (vFlipFlags & 1);
    int vFlip = (vFlipFlags & 2) >> 1;
    int diagFlip = (vFlipFlags & 4) >> 2;
    
    // Tiled format uses these flags to encode transformations:
    // diagFlip=0: H and V are pure flips
    //   H=0, V=0 → no transformation
    //   H=1, V=0 → horizontal flip
    //   H=0, V=1 → vertical flip
    //   H=1, V=1 → both flips (180° equivalent)
    // diagFlip=1: rotation is involved
    //   H=1, V=0, D=1 → 90° CW rotation
    //   H=0, V=1, D=1 → 270° CW rotation
    //   H=1, V=1, D=1 → other rotation combination
    
    if (diagFlip == 0) {
        if (hFlip != 0) {
            uv.x = 1.0 - uv.x;  // horizontal flip
        }
        if (vFlip != 0) {
            uv.y = 1.0 - uv.y;  // vertical flip
        }
    } else {
        if (hFlip != 0 && vFlip == 0) {
            // 90° CW
            uv = vec2(vTexCoord.y, 1.0 - vTexCoord.x);
        } else if (hFlip == 0 && vFlip != 0) {
            // 270° CW
            uv = vec2(1.0 - vTexCoord.y, vTexCoord.x);
        } else if (hFlip != 0 && vFlip != 0) {
            // 180° rotation
            uv = vec2(1.0 - vTexCoord.x, 1.0 - vTexCoord.y);
        } else if (hFlip == 0 && vFlip == 0) {
            // 90° CCW 
            uv = vec2(vTexCoord.y, vTexCoord.x);
        }
    }
    
    vec2 texSize = vec2(textureSize(mapTexture, 0));
    vec2 finalUV = (srcOffset + uv * tileSize) / texSize;
    color = texture(mapTexture, finalUV);
    if (color.a < 0.5f) discard;
}