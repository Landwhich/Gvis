#include <iostream>
#include <memory>
#include <stdexcept>

#include "camera.hpp"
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
    std::shared_ptr<Camera> camera = nullptr;
    std::shared_ptr<Renderer> renderer = nullptr;
    std::unique_ptr<ResourceManager> resourceManager = nullptr;
    public:
    GvisApplication(){

        camera = std::make_shared<Camera>(45.0f, aspect, 0.1f, 100.0f);

        this->createPlatform();

        renderer = std::make_shared<Renderer>(platform, camera);
        renderer->Initialize();

        resourceManager = std::make_unique<ResourceManager>(renderer->getContext()); 
        auto pVikingTex = resourceManager->LoadResource<Texture>("viking_tex");  
        auto pVikingRoom = resourceManager->LoadResource<Mesh>("viking_room", "viking_room.obj");  
        auto pCow = resourceManager->LoadResource<Mesh>("cow", "cow.obj");  

        renderer->RenderModel(pCow.Get());
        //renderer->RenderModel(pVikingRoom.Get());
        renderer->Build(pVikingTex->getImageView(), pVikingTex->getSampler());

    }

    void run(){
        mainLoop();
        cleanup();
    }

    void createPlatform(){
        platform = Platform::getInstance();
        const std::string name{"oooOOoo Geeevis"}; 
        if(platform->Init(WIDTH, HEIGHT, name) != EXIT_SUCCESS)
            throw std::runtime_error("failed to create glfw window");
        processInput();
    }

    void processInput() {
        platform->SetKey(GLFW_KEY_L,            [this]{ platform->Close(); });
        platform->SetKey(GLFW_KEY_W,            [this]{ camera->keyboardCallback(Camera::Direction::FORWARD); });
        platform->SetKey(GLFW_KEY_S,            [this]{ camera->keyboardCallback(Camera::Direction::BACKWARD); });
        platform->SetKey(GLFW_KEY_SPACE,        [this]{ camera->keyboardCallback(Camera::Direction::UP); });
        platform->SetKey(GLFW_KEY_E,            [this]{ camera->keyboardCallback(Camera::Direction::UP); });
        platform->SetKey(GLFW_KEY_Q,            [this]{ camera->keyboardCallback(Camera::Direction::DOWN); });
        platform->SetKey(GLFW_KEY_A,            [this]{ camera->keyboardCallback(Camera::Direction::LEFT); });
        platform->SetKey(GLFW_KEY_D,            [this]{ camera->keyboardCallback(Camera::Direction::RIGHT); });

        platform->setScrollCallback([cam = camera](double x, double y) { cam->zoomCallback( y ); });

        platform->setCursorCallback([cam = camera](double x, double y) { cam->cursorCallback({ x, y }); });
    }
        

private:
    void mainLoop(){
    
        while (!platform->ShouldClose()) {
            platform->Poll();
            renderer->DrawFrame();
        }
        renderer->IdleDevice();
    }

    void cleanup(){
        platform->Cleanup();
        renderer->Cleanup();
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
