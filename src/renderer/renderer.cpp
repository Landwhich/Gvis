#include <iostream>

#include "renderer.hpp"
#include "vulkan_shared.h"

namespace gv = GVIS;

Renderer::Renderer(
    const VulkanDevice& device, GraphicsContext& context, const Camera& camera
) 
    :   context{context}
    ,   device{device}
    ,   camera{camera}
{
    std::cout << " - Creating Swap Chain...\n";
    swapchain = std::make_unique<Swapchain>(device, context);    
}

void Renderer::Initialize(){

    std::cout << " - Creating Pipeline...\n";
    graphicsPipeline = std::make_shared<Pipeline>(device.getDevice());
    graphicsPipeline->DescriptorSetup();
    graphicsPipeline->Create(swapchain->surfaceFormat, findDepthFormat());
    
    std::cout << " - Creating Command Pool...\n";
    this->createCommandPool();
}

void Renderer::Render(){
    std::cout << " - Creating Resources...\n";
    this->createDepthResources();
    // this->createTextureImage();
    // this->createTextureImageView();
    // this->createTextureSampler();

    this->createUniformBuffers();
    std::cout << " - Creating Pipeline Descriptors...\n";
    graphicsPipeline->GenDescriptorSet(uniformBuffers);
    this->createCommandBuffers();
    this->createSyncObjects();
}

void Renderer::Queue(Mesh* mesh){
    mesh->createBuffers(commandPool);
    meshes.push_back(mesh);
}

// void Renderer::RenderModel(GVIS::Mesh* mesh){
//     for (const auto& v : mesh->vertices)
//         this->vertices.push_back(v);
//     for (const auto& i : mesh->indices)
//         this->indices.push_back(i);
// }

void Renderer::IdleDevice(){
    device.idle();
}

void Renderer::Cleanup(){
    swapchain->cleanupSwapChain();
}

void Renderer::DrawFrame(){
    auto fenceResult = device.getDevice().waitForFences(*this->inFlightFences[frameIndex], vk::True, UINT64_MAX);
    if (fenceResult != vk::Result::eSuccess)
        throw std::runtime_error("failed to wait for fence!");

    auto [result, imageIndex] = swapchain->swapChain.acquireNextImage(
        UINT64_MAX, *this->presentCompleteSemaphores[frameIndex], nullptr
    );

    if (result == vk::Result::eErrorOutOfDateKHR) {
        swapchain->recreateSwapChain();
        createDepthResources();
        return;
    }
    if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
        throw std::runtime_error("failed to acquire swap chain image!");
    }

    // avoid stalls from early returns above ^
    // Only reset the fence if we are submitting work
    device.getDevice().resetFences(*this->inFlightFences[frameIndex]);

    commandBuffers[frameIndex].reset();
    recordCommandBuffer(imageIndex);

    updateUniformBuffer(frameIndex);

    vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
    const vk::SubmitInfo submitInfo{
        .waitSemaphoreCount   = 1,
        .pWaitSemaphores      = &*presentCompleteSemaphores[frameIndex],
        .pWaitDstStageMask    = &waitDestinationStageMask,
        .commandBufferCount   = 1,
        .pCommandBuffers      = &*commandBuffers[frameIndex],
        .signalSemaphoreCount = 1,
        .pSignalSemaphores    = &*renderFinishedSemaphores[imageIndex]
    };
    device.getQueue().submit(submitInfo, *inFlightFences[frameIndex]);

    const vk::PresentInfoKHR presentInfo{
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*renderFinishedSemaphores[imageIndex],
        .swapchainCount     = 1,
        .pSwapchains        = &*swapchain->swapChain,
        .pImageIndices      = &imageIndex
    };

    auto presentResult = device.getQueue().presentKHR(presentInfo);

    if ((presentResult == vk::Result::eSuboptimalKHR) 
        || (presentResult == vk::Result::eErrorOutOfDateKHR) 
        || context.resized
    ) {
        context.resized = false;
        swapchain->recreateSwapChain();
    } else {
    // There are no other success codes than eSuccess; on any error code, presentKHR already threw an exception.
        assert(presentResult == vk::Result::eSuccess);
    }

    frameIndex = (frameIndex + 1) % gv::MAX_FRAMES_IN_FLIGHT;
}

// void Renderer::createTextureImage(
//     fs::path imageName
//     ,   vk::raii::Image& textureImage
//     ,   vk::raii::DeviceMemory textureImageMemory
// ){
//     int             texWidth, texHeight, texChannels;
//     stbi_uc*        pixels = stbi_load(imageName.string().c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
// 
//     if (!pixels)
//         throw std::runtime_error(std::string("could not load texture: [stbi] ") + stbi_failure_reason());
// 
//     vk::DeviceSize  imageSize = texWidth * texHeight * 4;
//     
//     auto [stagingBuffer, stagingBufferMemory] = gv::vkutil::CreateBuffer(
//             device.getDevice()
//         ,   device.getPhysicalDevice()
//         ,   imageSize
//         ,   vk::BufferUsageFlagBits::eTransferSrc
//         ,   vk::MemoryPropertyFlagBits::eHostVisible 
//         | vk::MemoryPropertyFlagBits::eHostCoherent
//     );
// 
//     void* data = stagingBufferMemory.mapMemory(0, imageSize);
//     memcpy(data, pixels, imageSize);
//     stagingBufferMemory.unmapMemory();
// 
//     stbi_image_free(pixels);
// 
//     std::tie(textureImage, textureImageMemory) = GVIS::vkutil::CreateImage(
//             device.getDevice()
//         ,   device.getPhysicalDevice()
//         ,   texWidth
//         ,   texHeight
//         ,   vk::Format::eR8G8B8A8Srgb
//         ,   vk::ImageTiling::eOptimal
//         ,   vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled
//         ,   vk::MemoryPropertyFlagBits::eDeviceLocal
//     );
// 
//     vk::raii::CommandBuffer commandBuffer = gv::vkutil::BeginSingleTimeCommands(
//             commandPool, device.getDevice());
//     gv::vkutil::TransitionImageLayout(
//         commandBuffer
//         ,   textureImage
//         ,   vk::ImageLayout::eUndefined
//         ,   vk::ImageLayout::eTransferDstOptimal
//         ,   1 // mip level placeholder
//     );
//     gv::vkutil::CopyBufferToImage(
//         commandBuffer, stagingBuffer, textureImage, 
//         static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight)
//     );
//     gv::vkutil::TransitionImageLayout(
//         commandBuffer
//         ,   textureImage
//         ,   vk::ImageLayout::eTransferDstOptimal
//         ,   vk::ImageLayout::eShaderReadOnlyOptimal
//         ,   1 // mip level placeholder
//     );
//     gv::vkutil::EndSingleTimeCommands(std::move(commandBuffer), device.getQueue());
// }
// 
// void Renderer::createTextureImageView(
//     vk::raii::Image& textureImage
//     ,   vk::raii::ImageView& textureImageView 
// ){
//     // image views from renderer
//     textureImageView = gv::vkutil::CreateImageView(
//             device.getDevice(), *textureImage, vk::Format::eR8G8B8A8Srgb, vk::ImageAspectFlagBits::eColor , 1);
// }
// 
// void Renderer::createTextureSampler(vk::raii::Sampler& textureSampler) {
//     vk::PhysicalDeviceProperties properties = device.getPhysicalDevice().getProperties();
//     vk::SamplerCreateInfo samplerInfo{
//         // filtering options for over and under samples
//         .magFilter               = vk::Filter::eLinear,
//         .minFilter               = vk::Filter::eLinear,
//         .mipmapMode              = vk::SamplerMipmapMode::eLinear,
//         .mipLodBias              = 0.0f,
//         .minLod                  = 0.0f,
//         .maxLod                  = vk::LodClampNone,
//         // address modes for repeating textures per axis
//         .addressModeU            = vk::SamplerAddressMode::eRepeat,
//         .addressModeV            = vk::SamplerAddressMode::eRepeat,
//         .addressModeW            = vk::SamplerAddressMode::eRepeat,
//         .anisotropyEnable        = vk::True,
//         .maxAnisotropy           = properties.limits.maxSamplerAnisotropy,
//         .borderColor             = vk::BorderColor::eIntOpaqueBlack,
//         .unnormalizedCoordinates = vk::False,
//         .compareEnable           = vk::False,
//         .compareOp               = vk::CompareOp::eAlways
//     };
//     // samplerInfo.minLod = static_cast<float>(mipLevels / 2);
//     textureSampler = vk::raii::Sampler(device.getDevice(), samplerInfo);
// }

