#version 450
layout(location = 0) in vec4 v_color;
layout(location = 1) in vec2 v_place;
layout(location = 0) out vec4 o_color;
layout(set = 0, binding = 0) uniform sampler2D image;

void main()
{
    o_color = texture(image, v_place) * v_color;
}
