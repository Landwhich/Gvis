#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <vector>

#include "context.hpp"
#include <vulkan_shared.h>

namespace gv = GVIS;

// TODO: cleanup device params
struct DeviceParams{
    std::vector<const char*> requiredExts;             
    std::vector<const char*> optionalExts;
};

// TODO: implement a queue structure for differing queue types 
//      based on params
// TODO: duplicate queue arch to provide optimized queueing for both
// graphics and transfer ops

class VulkanDevice{
  public:
    VulkanDevice(
        GraphicsContext& context
        , const DeviceParams& params
    ); 
    // destructor done via raii
    ~VulkanDevice() = default; 

    void idle() const {logicalDevice.waitIdle();}
    vk::Format findSupportedFormat(const std::vector<vk::Format>& candidates, 
        vk::ImageTiling tiling, vk::FormatFeatureFlags features) const;
    uint32_t findMemoryType(uint32_t typeFilter, 
        vk::MemoryPropertyFlags properties) const; 

    const uint32_t& getQueueIndex() const {return queueIndex;}
    const vk::raii::Queue& getQueue() const {return graphicsQueue;}
    const vk::raii::Device& getDevice() const {return logicalDevice;}
    const vk::raii::PhysicalDevice& getPhysicalDevice() const {
        return physicalDevice;}

  private:
    //vulkan params
    GraphicsContext&            context;

    // vulkan devices
    vk::raii::PhysicalDevice    physicalDevice = nullptr;
    vk::raii::Device            logicalDevice = nullptr;
    // assorted queues
    vk::raii::Queue             graphicsQueue = nullptr;
    //

    // queue index needed for selection during command pool creation
    uint32_t queueIndex = ~0;

    // for multi device instances, we want the option to 
    // use differing layers and extensions
    std::vector<const char*>     deviceExtensions;

    /*
     * Finds a device which supports:
     * - required queue families
     * - the needed device EXTs
     * - needed features
     * should expand this to optimize device on higher-end PCs
     */
    void pickPhysicalDevice();
    bool isDeviceSuitable(vk::raii::PhysicalDevice const& physicalDevice);
    uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties);

    class Renderer;
    /*
     * Create real vulkan device a logical interface to the physical device:
     * - check for swapchain support
     * - find supporting queue given what we need (ofs render doesn't need present func)
     * - query for features and support needed within the device
     * - query for extensions
     * - finally create device and queue 
     */
    void createLogicalDevice();

  public:
    //utility functions for common operations using the device
    std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createBuffer(
        vk::DeviceSize size,                //buffer size 
        vk::BufferUsageFlags usage,         //how the buffer will be used 
        vk::MemoryPropertyFlags properties  
    ) const;

    void copyBuffer(
        const vk::raii::CommandPool& commandPool
        ,   vk::raii::Buffer &srcBuffer
        ,   vk::raii::Buffer &dstBuffer
        ,   vk::DeviceSize size
    ) const;

    std::pair<vk::raii::Image, vk::raii::DeviceMemory> createImage(
        uint32_t width, 
        uint32_t height, 
        vk::Format format, 
        vk::ImageTiling tiling, 
        vk::ImageUsageFlags usage, 
        vk::MemoryPropertyFlags properties 
    ) const;

    vk::raii::ImageView createImageView (
        vk::Image const &image, 
        vk::Format format, 
        vk::ImageAspectFlags aspectFlags, 
        uint32_t mipLevels
    ) const ;
};
