#pragma once

#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
#include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif

#include <array>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

namespace GVIS {

static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

const std::string  MODEL_PATH           = "resources/models/viking_room.obj";
const fs::path     MODEL_FILE           = "viking_room.obj";
const std::string  TEXTURE_PATH         = "resources/textures/viking_room.png";

static constexpr std::array<const char*, 1> VALIDATION_LAYERS = {
        "VK_LAYER_KHRONOS_validation"
}; 
static std::vector<const char*> REQUIRED_DEVICE_EXT = {
        vk::KHRSwapchainExtensionName
};

#ifdef NDEBUG
static constexpr bool VALIDATION_LAYERS_ENABLED = false;
#else
static constexpr bool VALIDATION_LAYERS_ENABLED = true;
#endif


namespace vkutil {

void EndSingleTimeCommands(vk::raii::CommandBuffer &&commandBuffer, 
        const vk::raii::Queue& queue);
vk::raii::CommandBuffer BeginSingleTimeCommands(
        const vk::raii::CommandPool& commandPool, const vk::raii::Device& device);

// shaders could be used for this but better to use images in vulkan as they 
// contain simpler 2D texels

void CopyBufferToImage(vk::raii::CommandBuffer &commandBuffer, 
        const vk::raii::Buffer &buffer, vk::raii::Image &image, uint32_t width, 
        uint32_t height);

void TransitionImageLayout(
        vk::raii::CommandBuffer &commandBuffer, const vk::raii::Image &image, 
        vk::ImageLayout oldLayout, vk::ImageLayout newLayout, uint32_t mipLevels);

}} // GVIS::vkutil
