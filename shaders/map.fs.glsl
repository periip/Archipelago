#version 330

uniform sampler2D mapTexture;
uniform sampler2D grassTexture;
uniform vec3 grassTileColor;

in vec2 vTexCoord;
in vec2 vPosition;

layout(location = 0) out vec4 color;

void main()
{
    // Obtain the size of map and grass
    vec2 mapTextureSize = textureSize(mapTexture, 0);
    vec2 grassTextureSize = textureSize(grassTexture, 0);
    // Obtain the screen color
    vec4 mapColor = texture(mapTexture, vTexCoord);
    // Obtain the grass color with actual world coordinates
    vec4 grassColor = texture(grassTexture, vTexCoord * mapTextureSize / grassTextureSize);

    // If cmpColor = vec3(0.f), the pixel is a grass tile
    vec3 cmpColor = abs(grassTileColor - mapColor.rgb);

    // Obtain the max component of the cmpColor vector (ensure all components are 
    // zero in order to confirm it is a grass tile)
    float maxComponent = max(max(cmpColor.r, cmpColor.g), cmpColor.b);
    // Transform the information in cmpColor to a 0 or 1 value by some exp functions
    // If it is 1, then it is a grass tile and we use the grass tile texture
    // Else we use back the default map color
    float grassFactor = 1.0f - clamp(exp(exp(maxComponent) - 1.f) - 1.f, 0.f, 1.f);

    // Output the color
    // Due to the Minecraft grass color being gray, I use the grassTileColor for temporary green color
    color = vec4((1.f - grassFactor) * mapColor.rgb + grassFactor * (grassTileColor + 0.4f) * grassColor.rgb, mapColor.a);
}
