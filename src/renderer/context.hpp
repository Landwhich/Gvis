#include "platform.hpp"

#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

struct GraphicsContext {
    Platform&                               platform;
    // platform members
    vk::raii::Context                       context; 
    vk::raii::Instance                      instance = nullptr;
    vk::raii::SurfaceKHR                    surface = nullptr;

    std::vector<const char*>                validationlayers{};
    std::vector<const char*>                requiredExtensions{}; 

    vk::raii::DebugUtilsMessengerEXT        debugMessenger = nullptr;
    bool                                    resized{};                            

    GraphicsContext(Platform& platform);

    /* 
     * Query window surface from platform object,
     * and create vulkan surface object from that
     */
    bool createSurface();

    void setupDebugMessenger();
    // * * * * * * * * * * * * 
    //
    //renderer/rendererPipeline.cpp
    //
    // * * * * * * * * * * * * 
    /*
     * Vulkan's pipeline is fixed and immutable and so needs to be rebuilt
     * if it needs to be updated, this also means all state must be explicitly
     * set. This is excepted by select few dynamic states. 
     * 
     * Dynamic Rendering (1.3) means we don't need to create explicit render passes
     * and can instead set everything from the pipeline
     */
       
    void framebufferResizeCallback(int width, int height); 
    /*
     * Describe the instance with (name and version)
     * get extensions needed and ensure they are supported
     * + same for layers
     */
    void createVulkanInstance();
    void getRequiredInstanceExtensions();
};
