#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>


#include "device.hpp"
#include "context.hpp"
#include <vulkan_shared.h>

struct Swapchain{
    explicit Swapchain(const VulkanDevice& device, GraphicsContext& context);
    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;
    Swapchain(const Swapchain&&) = delete;
    Swapchain& operator=(const Swapchain&&) = delete;

    /*
     * vulkan has no 'framebuffer' as it owns the buffer(s) directly  
     * we need to query for explicit surface support as well on top of generic support
     *      for surface formats, capabilities, and modes
     * - capabilities store thigs like amount of images that can be stored in swapchain, 
     *   width and height of images etc...
     * - formats store things like color space and pixel format
     * - modes dictate how the image will be displayed based on certain cond.s
     *   - vk::PresentModeKHR::eImmediate means display as soon as the next image is 
     *     available
     *   - vk::PresentModeKHR::eFifo (i.e. vsync) means images are in a queue and added
     *     to swapchain only when it is empty
     *   - vk::PresentModeKHR::eFifoRelaxed like vsync but plays catch up if last frame
     *     was delayed
     *   - vk::PresentModeKHR::eMailbox is like vsync, but when swapchain is full, old 
     *     frames get replaced (i.e. 'triple-buffering') 
     * - query window extent from the platform to match swapchain extent 
     */
    void create();

    void recreate();

    /*
     * Images are created in 'Renderer::createImageView()' 
     * reserves space in the swapchain imageViews vector and fills it with image 
     *      views (interfaces for images). 
     */
    void createImageViews();

    void createSyncObjects();

    void cleanup();


    std::pair<vk::Result, uint32_t> acquireNextImage(const uint32_t frameIndex);

    void resetFences(const uint32_t frameIndex);

    vk::Extent2D chooseSwapExtent(vk::SurfaceCapabilitiesKHR const &capabilities);
    uint32_t chooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const &surfaceCapabilities);

    vk::SurfaceFormatKHR chooseSwapSurfaceFormat(
            const std::vector<vk::SurfaceFormatKHR>& availableFormats);

    vk::PresentModeKHR chooseSwapPresentMode(
            std::vector<vk::PresentModeKHR> const &availablePresentModes);


    const VulkanDevice&                     device;
    GraphicsContext&                        context; 

    vk::raii::SwapchainKHR                  swapChain = nullptr;

    vk::Extent2D                            extent;
    vk::SurfaceFormatKHR                    surfaceFormat;

    std::vector<vk::Image>                  images;
    std::vector<vk::raii::ImageView>        imageViews;

    std::vector<vk::raii::Semaphore>        presentCompleteSemaphores; 
    std::vector<vk::raii::Semaphore>        renderFinishedSemaphores; 
    std::vector<vk::raii::Fence>            inFlightFences; 
};
