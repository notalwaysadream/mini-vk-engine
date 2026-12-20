#version 450

layout(set = 0, binding = 0) uniform Camera{
    mat4 view;
    mat4 proj;
    mat4 invView;
    mat4 invProj;
} cam;

layout(push_constant) uniform Push{
    mat4 model;
} pc;

layout(location = 0) in vec3 inPos;
layout(location = 2) in vec2 inTex;

layout(location = 0) out vec4 outPos;
layout(location = 2) out vec2 outUV;

void main(){
    gl_Position = cam.proj * cam.view * pc.model * vec4(inPos, 1.0);
    outUV = inTex;
}
