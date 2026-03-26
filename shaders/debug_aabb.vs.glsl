#version 330 core

in vec2 inPosition;

uniform mat4x3 aabb;
uniform mat3 modelMatrix;
uniform mat3 viewMatrix;
uniform mat4 projectionMatrix;

void main()
{
    mat4x3 points = modelMatrix * aabb;
    float minX = min(points[0].x, min(points[1].x, min(points[2].x, points[3].x)));
    float maxX = max(points[0].x, max(points[1].x, max(points[2].x, points[3].x)));
    float minY = min(points[0].y, min(points[1].y, min(points[2].y, points[3].y)));
    float maxY = max(points[0].y, max(points[1].y, max(points[2].y, points[3].y)));
    vec2 requiredPos = vec2((1.0 - inPosition.x) * minX + inPosition.x * maxX, (1.0 - inPosition.y) * minY + inPosition.y * maxY);

    gl_Position = projectionMatrix * vec4(vec2(viewMatrix * vec3(requiredPos, 1.f)), 0.f, 1.f);
}
