#version 330

uniform sampler2D screenTexture;

uniform vec4 ambientColour;
uniform vec4 lightColour;
uniform float lightRadius;
uniform vec2 playerPos;

in vec2 vTexCoord;

layout(location = 0) out vec4 color;

void main()
{
    color = texture(screenTexture, vTexCoord);

    // Distance between the player and this pixel
    vec2 diff = vTexCoord - playerPos;
    float dist = dot(diff, diff);

    // Local player light source 
    float attenuation = 1.0 - smoothstep(0.0, lightRadius * lightRadius, dist);
    vec4 localLight = lightColour * attenuation;

    // Blend with the ambient light
    vec4 finalLighting = max(localLight, ambientColour);

    // Apply the lighting to the pixel color
    color = color * finalLighting;
}
