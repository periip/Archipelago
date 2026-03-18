#version 330 core
layout(location = 0) in vec2 inPosition;

uniform vec2 tileOffset;   // world-space center of tile
uniform vec2 tileSize;
uniform mat3 viewMatrix;
uniform mat4 projectionMatrix;

void main() {
    vec2 world = tileOffset + inPosition * tileSize * 0.5;
    vec3 camera = viewMatrix * vec3(world, 1.0);
    gl_Position = projectionMatrix * vec4(camera.xy, 0.f, 1.f);
}