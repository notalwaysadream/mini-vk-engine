#pragma once
#include "Common.hpp"

namespace mve{

struct Window{
    GLFWwindow* handle = nullptr;
    uint32_t width = 0;
    uint32_t height = 0;
    bool resized = false;  
};

void initWindow(Window& w, uint32_t width, uint32_t height, const char* title);
void destroyWindow(Window& w);

inline bool windowShouldClose(const Window& w) {return glfwWindowShouldClose(w.handle);}
inline void pollEvents() {glfwPollEvents();}

}
