#include "context.hpp"

#include <iostream>
#include "vulkan_shared.h"

namespace gv = GVIS;

GraphicsContext::GraphicsContext(Platform& platform)
    : platform{platform}
{
    // Renderer registers a lambda, no GLFW/user-pointer knowledge needed
    platform.setResizeCallback([this](int w, int h) { framebufferResizeCallback(w, h); });
    std::cout << " - Creating Vulkan Instance...\n";
    this->createVulkanInstance();
    this->setupDebugMessenger();
    if(!this->createSurface())
        throw std::runtime_error("failed to create vulkan surface"); 
}

void GraphicsContext::createVulkanInstance(){

    //const bool usePortability{std::getenv("GVIS_PORTABILITY") != nullptr};

    constexpr vk::ApplicationInfo appInfo {
        .pApplicationName       = "GVIS_ENGINE"
        , .applicationVersion   = VK_MAKE_VERSION( 1, 0, 0)
        , .pEngineName          = "No engine"  
        , .engineVersion        = VK_MAKE_VERSION( 1, 0, 0)
        , .apiVersion           = vk::ApiVersion14
    }; 

    std::vector<const char*> requiredLayers;      
    if (gv::VALIDATION_LAYERS_ENABLED){
        requiredLayers.assign(gv::VALIDATION_LAYERS.begin(), gv::VALIDATION_LAYERS.end());
    }

    auto layerProperties = context.enumerateInstanceLayerProperties();
    auto unsupportedLayerIt = std::ranges::find_if(
        requiredLayers,
        [&layerProperties](auto const& requiredLayer) {
            return std::ranges::none_of(
            layerProperties,
            [requiredLayer](auto const& layerProperty) {
                return strcmp(layerProperty.layerName, requiredLayer) == 0;  
            }
        );}
    );   

    if (unsupportedLayerIt != requiredLayers.end())
        throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));

    getRequiredInstanceExtensions();
    auto extensionProperties = context.enumerateInstanceExtensionProperties();
    auto unsupportedPropertyIt = std::ranges::find_if(
        requiredExtensions,
        [&extensionProperties](auto const &requiredExtension) {
            return std::ranges::none_of(extensionProperties,
            [requiredExtension](auto const &extensionProperty) { 
                return strcmp(extensionProperty.extensionName, requiredExtension) == 0; });
        }
    );

    if (unsupportedPropertyIt != requiredExtensions.end())
        throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedPropertyIt));

    auto makeInstance = [&](bool portability) {
        auto exts = requiredExtensions;               // GLFW list, portability already filtered out
        vk::InstanceCreateFlags flags{};
        if (portability) {
#ifdef __APPLE__
            exts.push_back(vk::KHRGetPhysicalDeviceProperties2ExtensionName);
            exts.push_back(vk::KHRPortabilityEnumerationExtensionName);
            flags |= vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR;
#endif
        }
        std::cout << "instance flags: " << vk::to_string(flags) << "\n";
        for (auto* e : exts) std::cout << "instance ext: " << e << "\n";
        vk::InstanceCreateInfo ci{
            .pApplicationInfo = &appInfo, .flags = flags,
            .enabledLayerCount = (uint32_t)requiredLayers.size(),
            .ppEnabledLayerNames = requiredLayers.data(),
            .enabledExtensionCount = (uint32_t)exts.size(),
            .ppEnabledExtensionNames = exts.data() };
        return vk::raii::Instance(context, ci);
    };

    try        { instance = makeInstance(false); }
    catch (const vk::IncompatibleDriverError&) { instance = makeInstance(true); } 
}

void GraphicsContext::getRequiredInstanceExtensions(){
    // fetching glfw exts
    auto [platformExtensionCount, platformExtensions] = platform.getPlatformExtensions();

    this->requiredExtensions.assign(platformExtensions, platformExtensions + platformExtensionCount);
    // fetching validation layer exts
    if (gv::VALIDATION_LAYERS_ENABLED)
        this->requiredExtensions.push_back(vk::EXTDebugUtilsExtensionName);
}



bool GraphicsContext::createSurface(){
    VkSurfaceKHR _surface;
    if(platform.createWindowSurface(&this->instance, &_surface)) 
        return false;
    this->surface = vk::raii::SurfaceKHR(this->instance, _surface);
    return true;
}


/* image views
 */

// static is used cause glfw sucks at in interpretting per-object "this"
// therefor have to use a static class method
void GraphicsContext::framebufferResizeCallback(int width, int height) {
    this->resized = true;
}

static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT severity, 
    vk::DebugUtilsMessageTypeFlagsEXT type, 
    const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData, 
    void *
) {
    if (severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError 
        || severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning
    ) {
        std::cerr   << "validation layer: type " << to_string(type) 
                    << " msg: " << pCallbackData->pMessage << std::endl;
    }

    return vk::False;
}

void GraphicsContext::setupDebugMessenger(){
    if (!gv::VALIDATION_LAYERS_ENABLED)
        return;

    vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
    );

    vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | 
        vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | 
        vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
    );

    vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
        .messageSeverity = severityFlags,
        .messageType     = messageTypeFlags,
        .pfnUserCallback = &debugCallback
    };

    this->debugMessenger = this->instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
}
