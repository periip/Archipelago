#version 330

uniform sampler2D screenTexture;

// World colour
uniform vec4 ambientColour;

in vec2 vTexCoord;
in vec4 vWorldPos;

layout(location = 0) out vec4 color;

void main()
{
    vec4 baseColour = texture(screenTexture, vTexCoord);

    // Apply lighting effect for this pixel
    color = baseColour * ambientColour;
}
