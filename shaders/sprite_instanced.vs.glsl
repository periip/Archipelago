#version 330 core
out vec2 vTexCoord;
out vec4 vColor;

// attributes (per-vertex, different values per instance)
in vec3 inPosition;
in vec2 inTexCoord;
in mat3 inModelMatrix;
in vec4 inColor;
in ivec2 inSubspacePosition;

// uniforms (per-draw call, same for all instances)
uniform mat3 viewMatrix;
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

    vec3 bottomLeftPosition = inModelMatrix * vec3((-0.5f + marginOffset.x, -0.5f + marginOffset.y) * worldSize, 1.f);
    vec3 bottomRightPosition = inModelMatrix * vec3((0.5f - marginOffset.z, -0.5f + marginOffset.y) * worldSize, 1.f);
    vec3 topLeftPosition = inModelMatrix * vec3((-0.5f + marginOffset.x, 0.5f - marginOffset.w) * worldSize, 1.f);
    vec3 topRightPosition = inModelMatrix * vec3((0.5f - marginOffset.z, 0.5f - marginOffset.w) * worldSize, 1.f);

    vec3 worldPosition = inModelMatrix * vec3((inPosition.xy - anchor) * worldSize, 1.f);
    vec3 cameraPosition = viewMatrix * worldPosition;

    // Choose z-value based on the lowest point of the sprite
    cameraPosition.z = -(min(bottomLeftPosition.y, min(bottomRightPosition.y, min(topLeftPosition.y, topRightPosition.y))));
    
    gl_Position = projectionMatrix * vec4(cameraPosition, 1.f);
}
