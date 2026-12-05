#include "swapchain.hpp"

/* image views
 */

Swapchain::Swapchain(const VulkanDevice& device, GraphicsContext& context)
    :   device(device)
    ,   context{context}
{
    this->createSwapChain();
    this->createImageViews();
}

void Swapchain::createImageViews() {
    assert(imageViews.empty());

    imageViews.reserve(images.size());
    for ( auto &image: images ) {
        imageViews.emplace_back(device.createImageView(
            image, surfaceFormat.format, 
            vk::ImageAspectFlagBits::eColor, 1
        ));
    }
}

/* Swap chain setup 
 */
void Swapchain::createSwapChain(){
    vk::SurfaceCapabilitiesKHR surfaceCapabilities = device.getPhysicalDevice().getSurfaceCapabilitiesKHR(*context.surface);
    extent                                = chooseSwapExtent(surfaceCapabilities);
    uint32_t minImageCount                         = chooseSwapMinImageCount(surfaceCapabilities);

    std::vector<vk::SurfaceFormatKHR> availableFormats = device.getPhysicalDevice().getSurfaceFormatsKHR(*context.surface);
    surfaceFormat                             = chooseSwapSurfaceFormat(availableFormats);

    std::vector<vk::PresentModeKHR> availablePresentModes = device.getPhysicalDevice().getSurfacePresentModesKHR(*context.surface);
    vk::PresentModeKHR              presentMode           = chooseSwapPresentMode(availablePresentModes);

    vk::SwapchainCreateInfoKHR swapChainCreateInfo{
        .surface          = *context.surface,
        .minImageCount    = minImageCount,
        .imageFormat      = surfaceFormat.format,
        .imageColorSpace  = surfaceFormat.colorSpace,
        .imageExtent      = extent,
        .imageArrayLayers = 1,
        .imageUsage       = vk::ImageUsageFlagBits::eColorAttachment,
        .imageSharingMode = vk::SharingMode::eExclusive,
        .preTransform     = surfaceCapabilities.currentTransform,
        .compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque,
        .presentMode      = presentMode,
        .clipped          = true
    };

    swapChain       = vk::raii::SwapchainKHR(device.getDevice(), swapChainCreateInfo);
    images = swapChain.getImages();
}

void Swapchain::cleanupSwapChain(){
    imageViews.clear();
    swapChain = nullptr; 
}

void Swapchain::recreateSwapChain(){

    int width = 0, height = 0;
    context.platform.getFramebufferSize(&width, &height);
    if ((!width || !height) && !context.platform.ShouldClose()){
        context.platform.getFramebufferSize(&width, &height);
        context.platform.Wait();
    }  
    if (context.platform.ShouldClose())
        return;

    device.idle();
    // may be neat to implement pass recreation  
    // to change image format in swapChain
    cleanupSwapChain();
    createSwapChain();
    createImageViews();
}

vk::Extent2D Swapchain::chooseSwapExtent(vk::SurfaceCapabilitiesKHR const &capabilities) {
    if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
        return capabilities.currentExtent;
    int width, height;
    context.platform.getFramebufferSize(&width, &height);

    return {
        std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
        std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
    };
}

uint32_t Swapchain::chooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const &surfaceCapabilities){
    auto minImageCount = std::max(3u, surfaceCapabilities.minImageCount);
    if ((0 < surfaceCapabilities.maxImageCount) && (surfaceCapabilities.maxImageCount < minImageCount))
        minImageCount = surfaceCapabilities.maxImageCount;
    return minImageCount;
}

vk::SurfaceFormatKHR Swapchain::chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& availableFormats) {
    const auto formatIt = std::ranges::find_if(
        availableFormats, [](const auto &format) { 
        return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear; 
    });
    return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
}

vk::PresentModeKHR Swapchain::chooseSwapPresentMode(std::vector<vk::PresentModeKHR> const &availablePresentModes) {
    assert(std::ranges::any_of(availablePresentModes, [](auto presentMode) { 
        return presentMode == vk::PresentModeKHR::eFifo; 
    }));
    return std::ranges::any_of(availablePresentModes,
        [](const vk::PresentModeKHR value) { return vk::PresentModeKHR::eMailbox == value; }) ?
        vk::PresentModeKHR::eMailbox
        : vk::PresentModeKHR::eFifo;
}
