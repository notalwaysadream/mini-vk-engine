#version 450

layout(set = 1, binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec4 outPos;
layout(location = 2) in vec2 outUV;

layout(location = 0) out vec4 fColor;

void main(){
    fColor = texture(texSampler, outUV);
}
