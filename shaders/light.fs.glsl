#version 330

uniform sampler2D screenTexture;

// World colour
uniform vec4 ambientColour;

// Player position for fog of war
uniform vec2 playerPos;

// Fog of war settings
uniform float fogRadius; // Visibility radius (0 = infinite visibility, no fog)
uniform vec4 fogColor; // Color of the fog (usually dark)

in vec2 vTexCoord;
in vec4 vWorldPos;

layout(location = 0) out vec4 color;

void main()
{
    vec4 baseColour = texture(screenTexture, vTexCoord);

    // Apply ambient lighting effect
    vec4 litColor = baseColour * ambientColour;

    // Apply fog of war if fogRadius > 0
    if (fogRadius > 0.0) {
        vec2 worldPos = vWorldPos.xy / vWorldPos.w;
        float distToPlayer = length(worldPos - playerPos);
        
        // Create smooth falloff for fog visibility
        // innerRadius: fully visible
        // outerRadius: fully fogged
        float innerRadius = fogRadius * 0.6;
        float outerRadius = fogRadius;
        
        // smoothstep creates a smooth transition between inner and outer radius
        float fogAmount = smoothstep(innerRadius, outerRadius, distToPlayer);
        
        // Mix between lit color and fog color based on distance
        color = mix(litColor, fogColor, fogAmount);
    } else {
        // No fog - normal lighting
        color = litColor;
    }
}
