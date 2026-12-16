#include "Window.hpp"

namespace mve{

static void onFramebufferResize(GLFWwindow* handle, int width, int height){
    auto* w = static_cast<Window*>(glfwGetWindowUserPointer(handle));
    w->width = (uint32_t)width;
    w->height = (uint32_t)height;
    w->resized = true;
}

void initWindow(Window& w, uint32_t width, uint32_t height, const char* title){
    glfwInit();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    w.handle = glfwCreateWindow((int)width, (int)height, title, nullptr, nullptr);
    w.width = width;
    w.height = height;

    glfwSetWindowUserPointer(w.handle, &w);
    glfwSetFramebufferSizeCallback(w.handle, onFramebufferResize);
}

void destroyWindow(Window& w){
    glfwDestroyWindow(w.handle);
    glfwTerminate();
    w = {};
}

}
