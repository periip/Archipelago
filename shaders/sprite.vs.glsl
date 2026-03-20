#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat3 modelMatrix;
uniform mat3 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec2 worldSize;
uniform vec2 anchor;
uniform vec4 margin;
uniform float minY;

uniform sampler2D sampleTexture;

uniform ivec2 imageSize;
uniform ivec2 subspacePosition;
uniform ivec2 textureSize;

void main()
{
    vec2 axis = vec2(imageSize) / vec2(textureSize);
    vec2 origin = vec2(subspacePosition) / vec2(textureSize);

    vTexCoord = origin + axis * inTexCoord;
    // vTexCoord = vec2(originX + axisX * inTexCoord.x, originY + axisY * inTexCoord.y);
    vec4 marginOffset = vec4(margin.x, margin.y, margin.z, margin.w) / vec4(imageSize, imageSize);

    vec3 bottomLeftPosition = modelMatrix * vec3((-0.5f + marginOffset.x, -0.5f + marginOffset.y) * worldSize, 1.f);
    vec3 bottomRightPosition = modelMatrix * vec3((0.5f - marginOffset.z, -0.5f + marginOffset.y) * worldSize, 1.f);
    vec3 topLeftPosition = modelMatrix * vec3((-0.5f + marginOffset.x, 0.5f - marginOffset.w) * worldSize, 1.f);
    vec3 topRightPosition = modelMatrix * vec3((0.5f - marginOffset.z, 0.5f - marginOffset.w) * worldSize, 1.f);

    vec3 worldPosition = modelMatrix * vec3((inPosition.xy - anchor) * worldSize, 1.f);
    vec3 cameraPosition = viewMatrix * worldPosition;

    // Choose z-value based on the lowest point of the sprite
    // cameraPosition.z = -(min(bottomLeftPosition.y, min(bottomRightPosition.y, min(topLeftPosition.y, topRightPosition.y))));
    cameraPosition.z = -minY;    

    gl_Position = projectionMatrix * vec4(cameraPosition, 1.f);
}
