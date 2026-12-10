#include <iostream>
#include <memory>
#include <stdexcept>

#include "camera.hpp"
#include "context.hpp"
#include "models.hpp" 
#include "platform.hpp" 
#include "renderer.hpp"
#include "resource_manager.hpp"
#include "materials.hpp"
// #include "vulkan_shared.h"

// namespace gv = GVIS;

static constexpr uint32_t WIDTH = 800;
static constexpr uint32_t HEIGHT = 600;
constexpr float aspect = static_cast<float>(WIDTH) / static_cast<float>(HEIGHT); 

class GvisApplication {
    Platform* platform = nullptr;
    std::unique_ptr<GraphicsContext> context = nullptr;
    std::unique_ptr<VulkanDevice> device = nullptr;
    std::unique_ptr<Camera> camera = nullptr;
    std::unique_ptr<Renderer> renderer = nullptr;
    std::unique_ptr<ResourceManager> resourceManager = nullptr;
    public:
    GvisApplication(){

        this->createPlatform();
    
        context = std::make_unique<GraphicsContext>(*platform);
        const DeviceParams config{
            .requiredExts = gv::REQUIRED_DEVICE_EXT,
            .optionalExts = {},
        };
        device = std::make_unique<VulkanDevice>(*context, config); 
        camera = std::make_unique<Camera>(45.0f, aspect, 0.1f, 100.0f);
        renderer = std::make_unique<Renderer>(*device, *context, *camera);
        setupInput();

        resourceManager = std::make_unique<ResourceManager>(*device); 

        renderer->init();
        renderer->createPipeline(PipelineType::DefaultFill);

        //auto pVikingTex = resourceManager->LoadResource<Texture>("viking_tex");  
        // auto pVikingRoom = resourceManager->LoadResource<Mesh>("viking_room", "viking_room.obj");  
        auto pCow = resourceManager->LoadResource<Mesh>("cow", "cow.obj");  

        renderer->queueModel(pCow.Get());
        renderer->update();

    }

    void run(){
        mainLoop();
        cleanup();
    }

    void createPlatform(){
        platform = Platform::getInstance();
        const std::string name{"oooOOoo Geeevis"}; 
        if(platform->init(WIDTH, HEIGHT, name) != EXIT_SUCCESS)
            throw std::runtime_error("failed to create glfw window");
    }

    void setupInput() {
        platform->setKey(GLFW_KEY_L,            [this]{ platform->close(); });
        platform->setKey(GLFW_KEY_W,            [this]{ camera->keyboardCallback(Camera::Direction::FORWARD); });
        platform->setKey(GLFW_KEY_S,            [this]{ camera->keyboardCallback(Camera::Direction::BACKWARD); });
        platform->setKey(GLFW_KEY_SPACE,        [this]{ camera->keyboardCallback(Camera::Direction::UP); });
        platform->setKey(GLFW_KEY_E,            [this]{ camera->keyboardCallback(Camera::Direction::UP); });
        platform->setKey(GLFW_KEY_Q,            [this]{ camera->keyboardCallback(Camera::Direction::DOWN); });
        platform->setKey(GLFW_KEY_A,            [this]{ camera->keyboardCallback(Camera::Direction::LEFT); });
        platform->setKey(GLFW_KEY_D,            [this]{ camera->keyboardCallback(Camera::Direction::RIGHT); });

        platform->setScrollCallback([&cam = camera](double x, double y) { cam->zoomCallback( y ); });

        platform->setCursorCallback([&cam = camera](double x, double y) { cam->cursorCallback({ x, y }); });
    }
        

private:
    void mainLoop(){
    
        while (!platform->shouldClose()) {
            platform->poll();
            if (auto buffer = renderer->beginFrame()){
                renderer->beginSwapchainRenderPass(*buffer);
                renderer->endSwapchainRenderPass(*buffer);

                renderer->endFrame();
                device->idle();
            }
        }
    }

    void cleanup(){
        platform->cleanup();
        renderer->cleanup();
    }
};

// throw std::runtime_error("failed");
int main(){
    GvisApplication gvis;

    try {
        gvis.run();
    } catch(const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
