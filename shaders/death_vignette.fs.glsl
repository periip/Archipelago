#version 330 core

in vec2 vTexCoord;

uniform float vignetteStrength;
uniform float vignetteRadius;
uniform float vignetteSoftness;

layout(location = 0) out vec4 color;

void main()
{
    vec2 centered = vTexCoord - vec2(0.5);
    float distance_to_center = length(centered) / 0.70710678;
    float edge_start = vignetteRadius;
    float edge_end = min(1.0, edge_start + vignetteSoftness);
    float vignette = smoothstep(edge_start, edge_end, distance_to_center);
    float alpha = clamp(vignette * vignetteStrength, 0.0, 1.0);
    color = vec4(0.0, 0.0, 0.0, alpha);
}
