#include "core/Window.hpp"
#include "gfx/Renderer.hpp"
#include "gfx/Mesh.hpp"
#include "gfx/Model.hpp"
#include "Vertex.hpp"
#include "Frustum.hpp"

#include "camera/Camera.hpp"
#include <chrono>

int main(){
    mve::Window window;
    mve::initWindow(window, 1024, 728, "Vulkan Engine");
    mve::Renderer renderer;
    renderer = mve::createRenderer(window);
    renderer.mode = mve::FrameMode::Hybrid;

    mve::Model model = mve::loadModelwithMT(
        renderer.ctx,
        renderer.descriptorPool,
        renderer.materialLayout,
        "models/viking_room.obj",
        "textures/viking_room.png"
    );

    mve::PipelineDesc desc{
        .vertPath = "shaders/shader.vert.spv",
        .fragPath = "shaders/shader.frag.spv",
        .renderPass = renderer.swapchain.renderPass,
        .binding = Vertex::binding(),
        .attributes = Vertex::attributes(),
        .setLayouts = {renderer.globalLayout, renderer.materialLayout},
        .pushConstants = {{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(glm::mat4)}},
        .cullMode = VK_CULL_MODE_NONE,
        .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE
    };
    mve::Pipeline pipeline = mve::createPipeline(renderer.ctx, desc);

    mve::ComputeTask sky = mve::createScreenTask(renderer, "shaders/shader.comp.spv", {}, sizeof(float));
    float time = 0.0f;

    Camera cam;
    initCamera(cam, window.handle);

    glm::mat4 modelMat{1.0f};
    modelMat = glm::rotate(modelMat, glm::radians(90.0f), glm::vec3(0.0f, 0.0f, -1.0f));

    auto lastTime = std::chrono::steady_clock::now();
    while (!mve::windowShouldClose(window)){
        mve::pollEvents();
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;

        updateCamera(cam, window.handle, dt);
        time += dt;
        
        VkCommandBuffer cmd = mve::beginFrame(renderer);
        if(!cmd) continue;

        float aspect = (float)renderer.swapchain.extent.width / (float)renderer.swapchain.extent.height;
        mve::CameraUBO c = mve::makeCameraUBO(viewMatrix(cam), projMatrix(cam, aspect));
        mve::setCamera(renderer, c);
        mve::Frustum frustum = mve::extractFrustum(c.proj * c.view);
        mve::AABB worldBounds = mve::transformAABB(model.bounds, modelMat);
        
        mve::drawBackground(renderer, cmd, sky, &time);

        mve::beginRenderPass(renderer, cmd);
        mve::bindPipeline(cmd, pipeline);

        mve::bindGlobals(renderer, cmd, pipeline);

        if(mve::isVisible(frustum, worldBounds)){
            mve::bindDescriptorSet(cmd, pipeline, 1, model.material);
            mve::pushConstants(cmd, pipeline, VK_SHADER_STAGE_VERTEX_BIT, modelMat);
            mve::drawMesh(cmd, model.modelMesh);
        }
        
        mve::endRenderPass(cmd);
        mve::endFrame(renderer);
    }
    
    vkDeviceWaitIdle(renderer.ctx.device);
    mve::destroyModelMT(renderer.ctx, model);
    mve::destroyPipeline(renderer.ctx, pipeline);
    mve::destroyComputeTask(renderer, sky);
    mve::destroyRenderer(renderer);
    mve::destroyWindow(window);
    return 0;
}
