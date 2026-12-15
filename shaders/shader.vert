#version 450

layout(set = 0, binding = 0) uniform Camera{
    mat4 view;
    mat4 proj;
} cam;
layout(push_constant) uniform Push{
    mat4 model;
} pc;

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;
layout(location = 2) in vec2 aTexCoord;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec2 fragTexCoord;

void main(){
    gl_Position = cam.proj * cam.view * pc.model *  vec4(aPos, 1.0);
    fragColor = aColor;
    fragTexCoord = aTexCoord;
}
