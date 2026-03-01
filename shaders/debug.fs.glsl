#version 330

in vec2 vTexCoord;

layout(location = 0) out vec4 color;

void main()
{
    color = vec4(vec3(0.f), 1.f);
}
