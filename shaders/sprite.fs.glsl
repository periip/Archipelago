#version 330 core
out vec4 fragColor;

in vec2 vTexCoord;

uniform sampler2D sampleTexture;
uniform vec4 spriteColor;
uniform bool shapeOnly;

void main()
{
    vec4 textureColor = texture(sampleTexture, vTexCoord);

    float alpha = (shapeOnly ? 1.f : spriteColor.a) * textureColor.a;
    if (alpha < 0.01f) {
        discard;
    }
    fragColor = vec4(alpha * spriteColor.xyz * (shapeOnly ? vec3(1.0) : textureColor.xyz), alpha);
}
