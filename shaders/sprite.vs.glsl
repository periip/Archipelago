#version 330 core
out vec2 vTexCoord;

in vec3 inPosition;
in vec2 inTexCoord;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec2 worldSize;
uniform vec2 anchor;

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

    vec4 bottomLeftPosition = modelMatrix * vec4(vec2(-0.5f) * worldSize, 0.f, 1.f);
    vec4 bottomRightPosition = modelMatrix * vec4(vec2(0.5f, -0.5f) * worldSize, 0.f, 1.f);
    vec4 topLeftPosition = modelMatrix * vec4(vec2(-0.5f, 0.5f) * worldSize, 0.f, 1.f);
    vec4 topRightPosition = modelMatrix * vec4(vec2(0.5f) * worldSize, 0.f, 1.f);

    vec4 worldPosition = modelMatrix * vec4((inPosition.xy - anchor) * worldSize, 0.f, 1.f);

    // Choose z-value based on the lowest point of the sprite
    worldPosition.z = -(min(bottomLeftPosition.y, min(bottomRightPosition.y, min(topLeftPosition.y, topRightPosition.y))));
    // vec4 finalPosition = projectionMatrix * viewMatrix * worldPosition;

    // gl_Position = 
    //     projectionMatrix * viewMatrix * modelMatrix * vec4((inPosition.xy - anchor) * worldSize, inPosition.z, 1.f);
    gl_Position = projectionMatrix * viewMatrix * worldPosition;
}
