#version 450
// Positions are pixels. "area" turns them into the -1 to 1 range.
layout(location = 0) in vec2 a_position;
layout(location = 1) in vec4 a_color;
layout(location = 2) in vec2 a_place;
layout(location = 0) out vec4 v_color;
layout(location = 1) out vec2 v_place;
layout(push_constant) uniform Push { vec4 area; } push;

void main()
{
    gl_Position = vec4(a_position * push.area.xy + push.area.zw, 0.0, 1.0);
    v_color = a_color;
    v_place = a_place;
}
