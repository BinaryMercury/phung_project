#version 450

layout(location=0) in vec2 position;
layout(location=1) in vec2 texture_coordinate_in;
layout(location=2) in vec2 offset;
layout(location=3) in vec2 scale;

out gl_PerVertex {
    noperspective vec4 gl_Position;
};
noperspective layout(location=2) out vec2 texture_coordinate_out;

void main() {
    gl_Position = vec4(position.x*scale.x + offset.x, position.y*scale.y + offset.y, 0.0, 1.0);
    texture_coordinate_out = texture_coordinate_in;
}
