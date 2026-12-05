#include "vulkan_shared.h"

vk::raii::CommandBuffer GVIS::vkutil::BeginSingleTimeCommands(
        const vk::raii::CommandPool& commandPool, const vk::raii::Device& device
) {
    vk::CommandBufferAllocateInfo allocInfo{
        .commandPool = commandPool
        ,   .level = vk::CommandBufferLevel::ePrimary
        ,   .commandBufferCount = 1
    };
    vk::raii::CommandBuffer commandBuffer = std::move(vk::raii::CommandBuffers(device, allocInfo).front());

    vk::CommandBufferBeginInfo beginInfo{.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit};
    commandBuffer.begin(beginInfo);

    return commandBuffer;
}

void GVIS::vkutil::EndSingleTimeCommands(
        vk::raii::CommandBuffer &&commandBuffer, const vk::raii::Queue& queue
) {
    commandBuffer.end();

    vk::SubmitInfo submitInfo{.commandBufferCount = 1, .pCommandBuffers = &*commandBuffer};
    queue.submit(submitInfo, nullptr);
    queue.waitIdle();
}

void GVIS::vkutil::CopyBufferToImage(
    vk::raii::CommandBuffer &commandBuffer, 
    const vk::raii::Buffer &buffer, 
    vk::raii::Image &image, 
    uint32_t width, 
    uint32_t height
) {
    vk::BufferImageCopy region{
        .bufferOffset      = 0,
        .bufferRowLength   = 0,
        .bufferImageHeight = 0,
        .imageSubresource  = {
            .aspectMask = vk::ImageAspectFlagBits::eColor, 
            .mipLevel = 0, 
            .baseArrayLayer = 0, 
            .layerCount = 1
        },
        .imageOffset       = {0, 0, 0},
        .imageExtent       = {width, height, 1}};

    commandBuffer.copyBufferToImage(buffer, image, vk::ImageLayout::eTransferDstOptimal, region);
}


void GVIS::vkutil::TransitionImageLayout(
    vk::raii::CommandBuffer &commandBuffer, 
    const vk::raii::Image &image, 
    vk::ImageLayout oldLayout, 
    vk::ImageLayout newLayout,  
    uint32_t mipLevels
) {
    vk::ImageMemoryBarrier barrier {
        .oldLayout           = oldLayout,
        .newLayout           = newLayout,
        // queue family index is for ownership transfer
        // ignored is not the default and is therefore required here
        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
        .image               = image,
        .subresourceRange    = {
            .aspectMask = vk::ImageAspectFlagBits::eColor, 
            .levelCount = mipLevels, 
            .layerCount = 1
        },
    };
    vk::PipelineStageFlags sourceStage;
    vk::PipelineStageFlags destinationStage;

    if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal) {
        barrier.srcAccessMask = {};
        barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

        sourceStage      = vk::PipelineStageFlagBits::eTopOfPipe;
        destinationStage = vk::PipelineStageFlagBits::eTransfer;
    } else if (oldLayout == vk::ImageLayout::eTransferDstOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
        barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
        barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

        sourceStage      = vk::PipelineStageFlagBits::eTransfer;
        destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
    } else {
        throw std::invalid_argument("unsupported layout transition!");
    }
    commandBuffer.pipelineBarrier(sourceStage, destinationStage, {}, {}, nullptr, barrier);
}

