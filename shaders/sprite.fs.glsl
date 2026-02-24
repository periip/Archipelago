#version 330 core
out vec4 fragColor;

in vec2 vTexCoord;

uniform sampler2D sampleTexture;
uniform vec4 spriteColor;
// uniform vec2 imageSize;
// uniform vec2 subspacePosition;

void main()
{
    // TODO(Blake): Adjust the shader to support the extra subspace information
    vec2 sampleTextureSize = textureSize(sampleTexture, 0);
    // Do some calculation...
    // subspacePosition /= sampleTextureSize;
    // vTexCoord = vTexCoord * (imageSize / sampleTextureSize);
    // vTexCoord += subspacePosition;

    vec4 textureColor = texture(sampleTexture, vTexCoord);
    float alpha = spriteColor.a * textureColor.a;
    if (alpha < 0.01f) {
        discard;
    }
    fragColor = vec4(alpha * spriteColor.xyz * textureColor.xyz, alpha);
}
