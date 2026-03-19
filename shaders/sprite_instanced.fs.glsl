#version 330 core
out vec4 fragColor;

in vec2 vTexCoord;
in vec4 vColor;

uniform sampler2D sampleTexture;
uniform bool shapeOnly;

void main()
{
    vec4 textureColor = texture(sampleTexture, vTexCoord);

    float alpha = (shapeOnly ? 1.f : vColor.a) * textureColor.a;
    if (alpha < 0.5f) {
        discard;
    }
    fragColor = vec4(alpha * vColor.xyz * (shapeOnly ? vec3(1.0) : textureColor.xyz), alpha);
}
