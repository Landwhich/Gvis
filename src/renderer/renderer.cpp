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

vk::raii::CommandBuffer* Renderer::beginFrame(){
    auto [result, newImageIndex] = swapchain->acquireNextImage(frameIndex);

    imageIndex = newImageIndex;

    if (result == vk::Result::eErrorOutOfDateKHR) {
        swapchain->recreate();
        createDepthResources();
        return nullptr;
    }

    if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady 
                && "beginFrame: bad result" );
    }

    swapchain->resetFences(frameIndex); 

    auto &commandBuffer = commandBuffers[frameIndex];
    // the vk::CommandBufferBeginInfo struct will be left blank until needed
    commandBuffer.begin({});
    return &commandBuffer;
}

void Renderer::endFrame(){
    updateUniformBuffer(frameIndex);

    vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
    const vk::SubmitInfo submitInfo{
        .waitSemaphoreCount   = 1,
        .pWaitSemaphores      = &*swapchain->presentCompleteSemaphores[frameIndex],
        .pWaitDstStageMask    = &waitDestinationStageMask,
        .commandBufferCount   = 1,
        .pCommandBuffers      = &*commandBuffers[frameIndex],
        .signalSemaphoreCount = 1,
        .pSignalSemaphores    = &*swapchain->renderFinishedSemaphores[imageIndex]
    };
    device.getQueue().submit(submitInfo, *swapchain->inFlightFences[frameIndex]);

    const vk::PresentInfoKHR presentInfo{
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*swapchain->renderFinishedSemaphores[imageIndex],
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
        swapchain->recreate();
    } else {
    // There are no other success codes than eSuccess; on any error code, presentKHR already threw an exception.
        assert(presentResult == vk::Result::eSuccess);
    }

    frameIndex = (frameIndex + 1) % gv::MAX_FRAMES_IN_FLIGHT;
}

void Renderer::beginSwapchainRenderPass(const vk::raii::CommandBuffer& commandBuffer){
    // Before starting rendering, transition the swapchain image to vk::ImageLayout::eColorAttachmentOptimal
    // transitioning the image is required to make sure it's laid out properly for differing draw ops
    transition_image_layout(
        swapchain->images[imageIndex],
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eColorAttachmentOptimal,               // layout format
        // srcAccessMask (no need to wait for previous operations)
        {},                                                                
        vk::AccessFlagBits2::eColorAttachmentWrite,             // dstAccessMask
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,     // srcStage
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,     // dstStage
        vk::ImageAspectFlagBits::eColor
    );
    transition_image_layout(
        *depthImage,
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eDepthAttachmentOptimal,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::ImageAspectFlagBits::eDepth
    );

    // default values for depth and colour
    vk::ClearValue clearColor{};
    clearColor.color = vk::ClearColorValue(std::array<float, 4>{{0.1f, 0.0f, 0.0f, 1.0f}});
    vk::ClearValue clearDepth{};
    clearDepth.depthStencil = vk::ClearDepthStencilValue(1.0f, 0);

    vk::RenderingAttachmentInfo attachmentInfo = {
        .imageView   = swapchain->imageViews[imageIndex],
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp      = vk::AttachmentLoadOp::eClear,
        .storeOp     = vk::AttachmentStoreOp::eStore,
        .clearValue  = clearColor
    };
    vk::RenderingAttachmentInfo depthAttachmentInfo = {
        .imageView   = depthImageView,
        .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
        .loadOp      = vk::AttachmentLoadOp::eClear,
        .storeOp     = vk::AttachmentStoreOp::eDontCare,
        .clearValue  = clearDepth
    };

    vk::RenderingInfo renderingInfo = {
        .renderArea           = {.offset = {0, 0}, .extent = swapchain->extent},
        .layerCount           = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments    = &attachmentInfo,
        .pDepthAttachment     = &depthAttachmentInfo
    };
    commandBuffer.beginRendering(renderingInfo);

    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *graphicsPipeline->pipeline());
    commandBuffer.setViewport(0, vk::Viewport{
    0.0f, 0.0,  
    static_cast<float>(swapchain->extent.width), 
    static_cast<float>(swapchain->extent.height), 
    // height * -1 to compensate for y flip
    // -static_cast<float>(swapChainExtent.height), 
    0.0f, 1.0f
    });
    commandBuffer.setScissor(0, vk::Rect2D{vk::Offset2D{0, 0}, swapchain->extent});
}

void Renderer::endSwapchainRenderPass(const vk::raii::CommandBuffer& commandBuffer){
    for (const auto& mesh : meshes) mesh->bind(commandBuffer); 
    commandBuffers[frameIndex].bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics, graphicsPipeline->layout(), 0, 
            *getDescriptorSets()[frameIndex], nullptr );
    for (const auto& mesh : meshes) mesh->draw(commandBuffer); 
    commandBuffer.endRendering();

    // After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
    transition_image_layout(
        swapchain->images[imageIndex],
        vk::ImageLayout::eColorAttachmentOptimal,
        vk::ImageLayout::ePresentSrcKHR,
        vk::AccessFlagBits2::eColorAttachmentWrite,             // srcAccessMask
        {},                                                     // dstAccessMask
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,     // srcStage
        vk::PipelineStageFlagBits2::eBottomOfPipe,              // dstStage
        vk::ImageAspectFlagBits::eColor
    );
    commandBuffer.end();
}

void Renderer::init(){

    std::cout << " - Creating Command Pool...\n";
    this->createCommandPool();
    std::cout << " - Creating Descriptor Manager...\n";
    descriptorManager = std::make_unique<DescriptorManager>(device.getDevice());
    descriptorSetup();
}

void Renderer::update(){
    std::cout << " - Creating Resources...\n";
    this->createDepthResources();
    // this->createTextureImage();
    // this->createTextureImageView();
    // this->createTextureSampler();

    this->createUniformBuffers();
    std::cout << " - Creating Pipeline Descriptors...\n";
    genDescriptorSet(uniformBuffers);
    this->createCommandBuffers();
    swapchain->createSyncObjects();
}

void Renderer::createPipeline(PipelineType type) {
    std::cout << " - Creating Pipeline...\n";
    switch (type & PipelineType::CategoryMask) {
    case PipelineType::Fill:
        graphicsPipeline = std::make_unique<Pipeline>(device.getDevice(), 
            descriptorManager->getLayout(), type, swapchain->surfaceFormat, findDepthFormat());
        break;
    case PipelineType::Line:
        graphicsPipeline = std::make_unique<Pipeline>(device.getDevice(), 
            descriptorManager->getLayout(), type, swapchain->surfaceFormat, findDepthFormat());
        break;
    default:
        assert(false && "Pipeline Type not suported");
        break;
    }
}

void Renderer::queueModel(Mesh* mesh){
    mesh->createBuffers(commandPool);
    meshes.push_back(mesh);
}

void Renderer::cleanup(){ swapchain->cleanup(); }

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

