#version 330 core
layout(location = 0) in vec2 inPosition;

uniform vec2 tileOffset;   // world-space center of tile
uniform vec2 tileSize;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;

void main() {
    vec2 world = tileOffset + inPosition * tileSize * 0.5;
    gl_Position = projectionMatrix * viewMatrix * vec4(world, 0.0, 1.0);
}
