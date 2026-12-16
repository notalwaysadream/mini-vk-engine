#include "game/camera/Camera.hpp"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

static const glm::vec3 WORLD_UP(0.0f, 0.0f, 1.0f);

glm::vec3 cameraForward(const Camera& c) {
    return glm::normalize(glm::vec3(
        std::cos(c.pitch) * std::cos(c.yaw),
        std::cos(c.pitch) * std::sin(c.yaw),
        std::sin(c.pitch)
    ));
}

glm::vec3 cameraRight(const Camera& c) {
    return glm::normalize(glm::cross(cameraForward(c), WORLD_UP));
}

glm::mat4 viewMatrix(const Camera& c) {
    return glm::lookAt(c.position, c.position + cameraForward(c), WORLD_UP);
}

glm::mat4 projMatrix(const Camera& c, float aspect) {
    glm::mat4 p = glm::perspective(glm::radians(c.fovY), aspect, c.nearZ, c.farZ);
    p[1][1] *= -1.0f;
    return p;
}

void initCamera(Camera& c, GLFWwindow* window) {
    if (!window) return;

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    if (glfwRawMouseMotionSupported()) {
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }

    glfwGetCursorPos(window, &c.lastMouseX, &c.lastMouseY);
}

void updateCamera(Camera& c, GLFWwindow* window, float dt) {
    if (!window) return;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    double mouseX = 0.0, mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);

    float dx = static_cast<float>(mouseX - c.lastMouseX);
    float dy = static_cast<float>(c.lastMouseY - mouseY);
    c.lastMouseX = mouseX;
    c.lastMouseY = mouseY;

    c.yaw  -= dx * c.sensitivity;
    c.pitch = std::clamp(c.pitch + dy * c.sensitivity, -1.55f, 1.55f);

    float forwardInput = 0.0f;
    float rightInput   = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forwardInput += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forwardInput -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) rightInput   += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) rightInput   -= 1.0f;

    glm::vec3 forward = cameraForward(c);
    glm::vec3 right   = cameraRight(c);

    glm::vec3 delta = forward * forwardInput + right * rightInput;
    if (glm::length(delta) > 0.0001f) {
        c.position += glm::normalize(delta) * c.moveSpeed * dt;
    }
}
