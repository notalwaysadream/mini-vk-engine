#pragma once
#include "core/Common.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct GLFWwindow;

struct Camera {
    glm::vec3 position{2.5f, -2.5f, 2.0f};
    float yaw = 2.3562f;
    float pitch = -0.5154f;

    float fovY = 70.0f;
    float nearZ = 0.1f;
    float farZ = 500.0f;

    float moveSpeed = 5.0f;
    float sensitivity = 0.0040f;

    double lastMouseX = 0.0;
    double lastMouseY = 0.0;

    int cursorModeValue = GLFW_CURSOR_NORMAL;

    bool mouseLook = false;
    bool tabWasDown = false;
};

void setMouseLook(Camera& c, GLFWwindow* window, bool enabled);
// Call only once before loop
void initCamera(Camera& c, GLFWwindow* window);
// Call inside the loop before mve::beginFrame()
void updateCamera(Camera& c, GLFWwindow* window, float dt);

glm::vec3 cameraForward(const Camera& c);
glm::vec3 cameraRight(const Camera& c);
// Both passed to mve::makeCameraUBO
glm::mat4 viewMatrix(const Camera& c);
glm::mat4 projMatrix(const Camera& c, float aspect);
