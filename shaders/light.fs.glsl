#version 330

uniform sampler2D screenTexture;

// Player position in world space
uniform vec2 playerPos;

// World colour
uniform vec4 ambientColour;

// Flashlight
uniform vec2 flashDir; // normalized
uniform float flashLength; // in world units
uniform float flashAngle;  // Cosine of the cone's half-width (computed on CPU)
uniform vec4 flashColor;

in vec2 vTexCoord;
in vec4 vWorldPos;

layout(location = 0) out vec4 color;

void main()
{
    vec4 baseColour = texture(screenTexture, vTexCoord);

    // Accumulate light on this pixel
    vec4 localLight = vec4(0.0);

    // Flashlight
    vec2 worldPos = vWorldPos.xy / vWorldPos.w;
    vec2 toFragment = worldPos - playerPos;
    float distToFragment = length(toFragment);

    if (distToFragment < flashLength) {
        // Get the direction from the player to the fragment
        vec2 fragDir = toFragment / distToFragment;

        // Falloff of the flashlight beam
        float flashDistanceAttenuation = 1.0 - smoothstep(flashLength * 0.1, flashLength, distToFragment);

        // Get the angle for the cone of the flashlight
        float theta = dot(fragDir, flashDir);

        float eps = 0.1;
        float angularAttenuation = smoothstep(flashAngle - eps, flashAngle + eps, theta);

        localLight += flashColor * flashDistanceAttenuation * angularAttenuation;
    }


    // Blend with ambient light to get the final lighting for this pixel
    vec4 finalLighting = clamp(max(localLight, ambientColour), 0.0, 1.0);


    // Apply lighting effect for this pixel
    color = baseColour * finalLighting;
}
