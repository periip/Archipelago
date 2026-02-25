#version 330 core
out vec4 fragColor;

in vec2 vTexCoord;

uniform sampler2D sampleTexture;
uniform vec4 spriteColor;

void main()
{
    vec4 textureColor = texture(sampleTexture, vTexCoord);

    float alpha = spriteColor.a * textureColor.a;
    if (alpha < 0.01f) {
        discard;
    }
    fragColor = vec4(alpha * spriteColor.xyz * textureColor.xyz, alpha);
}
