#version 450
layout(location = 0) in vec4 v_color;
layout(location = 1) in vec2 v_place;
layout(location = 0) out vec4 o_color;

void main()
{
    o_color = v_color;
}
