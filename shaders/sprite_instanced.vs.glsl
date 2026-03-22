#version 330 core
out vec2 vTexCoord;
out vec4 vColor;

// attributes (per-vertex, different values per instance)
in vec3 inPosition;
in vec2 inTexCoord;
in mat3 inModelMatrix;
in vec4 inColor;
in ivec2 inSubspacePosition;
in vec2 inWorldSize;
in vec2 inAnchor;
in ivec2 inImageSize;
in ivec2 inTextureSize;
in float inBottomY;

// uniforms (per-draw call, same for all instances)
uniform mat3 viewMatrix;
uniform mat4 projectionMatrix;

void main()
{
    vColor = inColor;

    vec2 axis = vec2(inImageSize) / vec2(inTextureSize);
    vec2 origin = vec2(inSubspacePosition) / vec2(inTextureSize);

    vTexCoord = origin + axis * inTexCoord;
    vec3 worldPosition = inModelMatrix * vec3((inPosition.xy - inAnchor) * inWorldSize, 1.f);
    vec3 cameraPosition = viewMatrix * worldPosition;

    cameraPosition.z = -inBottomY;
    
    gl_Position = projectionMatrix * vec4(cameraPosition, 1.f);
}
