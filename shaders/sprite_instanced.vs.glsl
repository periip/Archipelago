#version 330 core
out vec2 vTexCoord;
out vec4 vColor;

// attributes (per-vertex, different values per instance)
in vec3 inPosition;
in vec2 inTexCoord;
in mat4 inModelMatrix;
in vec4 inColor;
in ivec2 inSubspacePosition;

// uniforms (per-draw call, same for all instances)
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec2 worldSize;
uniform vec2 anchor;
uniform vec4 margin;

uniform sampler2D sampleTexture;

uniform ivec2 imageSize;
uniform ivec2 textureSize;

void main()
{
    vColor = inColor;

    vec2 axis = vec2(imageSize) / vec2(textureSize);
    vec2 origin = vec2(inSubspacePosition) / vec2(textureSize);

    vTexCoord = origin + axis * inTexCoord;
    vec4 marginOffset = vec4(margin.x, margin.y, margin.z, margin.w) / vec4(imageSize, imageSize);

    vec4 bottomLeftPosition = inModelMatrix * vec4(vec2(-0.5f + marginOffset.x, -0.5f + marginOffset.y) * worldSize, 0.f, 1.f);
    vec4 bottomRightPosition = inModelMatrix * vec4(vec2(0.5f - marginOffset.z, -0.5f + marginOffset.y) * worldSize, 0.f, 1.f);
    vec4 topLeftPosition = inModelMatrix * vec4(vec2(-0.5f + marginOffset.x, 0.5f - marginOffset.w) * worldSize, 0.f, 1.f);
    vec4 topRightPosition = inModelMatrix * vec4(vec2(0.5f - marginOffset.z, 0.5f - marginOffset.w) * worldSize, 0.f, 1.f);

    vec4 worldPosition = inModelMatrix * vec4((inPosition.xy - anchor) * worldSize, 0.f, 1.f);

    worldPosition.z = -(min(bottomLeftPosition.y, min(bottomRightPosition.y, min(topLeftPosition.y, topRightPosition.y))));

    gl_Position = projectionMatrix * viewMatrix * worldPosition;
}
