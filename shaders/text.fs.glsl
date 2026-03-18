#version 330 core
in vec2 vTexCoords;
out vec4 color;

uniform sampler2D text;
uniform vec4 textColor;

void main()
{    
    float sampled = texture(text, vTexCoords).r;
    color = vec4(textColor.rgb * textColor.a * sampled, textColor.a * sampled);
}