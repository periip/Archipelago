#version 330

uniform sampler2D screenTexture;

// World colour
uniform vec4 ambientColour;

// Player position for fog of war
uniform vec2 playerPos;

// Fog of war settings
uniform float fogRadius; // Visibility radius (0 = infinite visibility, no fog)
uniform float maxFogRadius; // Maximum fog radius (used to scale fog intensity during transition)
uniform vec4 fogColor; // Color of the fog (usually dark)

in vec2 vTexCoord;
in vec4 vWorldPos;

layout(location = 0) out vec4 color;

void main()
{
    vec4 baseColour = texture(screenTexture, vTexCoord);

    // Apply ambient lighting effect
    vec4 litColor = baseColour * ambientColour;

    // Apply fog of war if maxFogRadius > 0 (fog is active or transitioning)
    if (maxFogRadius > 0.0) {
        vec2 worldPos = vWorldPos.xy / vWorldPos.w;
        float distToPlayer = length(worldPos - playerPos);

        float progress = clamp(fogRadius / maxFogRadius, 0.0, 1.0);
        float visibleRadius = maxFogRadius / max(progress, 0.0001);
        float innerRadius = visibleRadius * 0.6;
        float outerRadius = visibleRadius;

        // smoothstep creates a smooth transition between inner and outer radius
        float fogAmount = smoothstep(innerRadius, outerRadius, distToPlayer);

        // Mix between lit color and fog color based on distance
        color = mix(litColor, fogColor, fogAmount);
    } else {
        // No fog - normal lighting
        color = litColor;
    }
}
