#version 450

noperspective in vec4 gl_FragCoord;
noperspective layout(location=2) in vec2 texture_coordinate;
layout(location=0) uniform sampler2D texture_sampler;

layout(location=0) out vec3 color;

void main() {
    color = vec3(texture(texture_sampler, texture_coordinate, 0));
}
