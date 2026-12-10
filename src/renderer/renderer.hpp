#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <memory>

#include "camera.hpp"
#include "device.hpp"
#include "descriptor_manager.hpp"
#include "models.hpp"
#include "pipeline.hpp"
#include "context.hpp"
#include "swapchain.hpp"
#include <vulkan_shared.h>

class Renderer{

    GraphicsContext&                        context;
    const VulkanDevice&                     device;
    const Camera&                           camera;

    std::unique_ptr<Swapchain>              swapchain = nullptr;
    std::unique_ptr<Pipeline>               graphicsPipeline = nullptr;

    //renderer/rendererResource.cpp
    // * * * * * * * *
    vk::raii::CommandPool                   commandPool = nullptr;
    std::vector<vk::raii::CommandBuffer>    commandBuffers;

    vk::raii::Image                         depthImage = nullptr;
    vk::raii::DeviceMemory                  depthImageMemory = nullptr;
    vk::raii::ImageView                     depthImageView = nullptr;

    std::vector<vk::raii::Buffer>           uniformBuffers;
    std::vector<vk::raii::DeviceMemory>     uniformBuffersMemory;
    std::vector<void *>                     uniformBuffersMapped;
    uint32_t                                frameIndex = 0;
    uint32_t                                imageIndex = 0;

    std::vector<Mesh*>                      meshes{};

    std::unique_ptr<DescriptorManager>      descriptorManager = nullptr;
public:
    Renderer(const VulkanDevice& device, GraphicsContext& context, const Camera& camera);

    Renderer(const Renderer&) = delete;
    Renderer& operator=(Renderer&) = delete;
    Renderer(const Renderer&&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    ~Renderer() = default;
    /*
     * transition target images' layouts for each set of incoming data, 
     * then assemble attachments and their details to be sent to render info   
     * then bind the pipeline to send attachment info
     *
     * finally reset the target image to empty and release command buffer to
     * be redrawn to
     */
    vk::raii::CommandBuffer* beginFrame();
    void endFrame();
    void beginSwapchainRenderPass(const vk::raii::CommandBuffer& commandBuffer);
    void endSwapchainRenderPass(const vk::raii::CommandBuffer& commandBuffer);
    
    void init();
    void queueModel(Mesh* mesh);
    void update();
    void cleanup();

    // * * * * * * 
    // pipeline layout generation
    void createPipeline(const PipelineType type);

private:
    // * * * * * * * * * * * * 
    //
    //renderer/rendererResources.cpp
    //
    // * * * * * * * * * * * * 
    /*
     *   
     */
    void createCommandPool();

    void createCommandBuffers();
    
    vk::raii::CommandBuffer& currentCmdBuffer() { return commandBuffers[frameIndex]; } 

    /*
     * create a staging buffer to copy vertex data over and then copy
     * to a vertex buffer optimized for the gpu
     */
    void createUniformBuffers();

    /*
     * uses chrono to track exact time and update irrespective of frame rate
     * TODO: investigate push constants
     */
    void updateUniformBuffer(uint32_t currentImage);

    void createDepthResources();

    void descriptorSetup();
    void genDescriptorSet(const std::vector<vk::raii::Buffer>& uniformBuffers) const; 
    const std::vector<vk::raii::DescriptorSet>& getDescriptorSets() const {
        return descriptorManager->getSets();}


    // texture loading
    // * * * * * * * * * * * * 
    /*
     * Textures should always get stored in GPU granted they aren't getting 
     * frequently updated (they shouldn't be), and we have the vram for them
     * To do this images are staged in host and then sent to GPU
     */ 
    // void createTextureImage(
    //     fs::path imageName
    //     ,   vk::raii::Image& textureImage
    //     ,   vk::raii::DeviceMemory textureImageMemory
    // );

    // void createTextureImageView(
    //     vk::raii::Image& textureImage
    //     ,   vk::raii::ImageView& textureImageView 
    // );

    // /*
    //  * Sampler enables filters and transforms for the image before
    //  * passing texels to shader
    //  * Is independant of images and image views and can be used across multiple
    //  */
    // void createTextureSampler(vk::raii::Sampler& textureSampler);

    //renderer/pipelineResources.cpp
    // * * * * * * * * * * * * 
    void transition_image_layout(
        vk::Image image, vk::ImageLayout old_layout, vk::ImageLayout new_layout, 
        vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask, 
        vk::PipelineStageFlags2 src_stage_mask, vk::PipelineStageFlags2 dst_stage_mask,
        vk::ImageAspectFlags image_aspect_flags
    );
    // queries for first supported format in a list of candidates
    vk::Format findDepthFormat();

    void copyBuffer(
            vk::raii::Buffer &srcBuffer, 
            vk::raii::Buffer &dstBuffer, 
            vk::DeviceSize size
    );

};

// * * * * * * * * * * * * 
//
// GRAPHICS PIPELINE
//
// * * * * * * * * * * * * 
//
// Input Assembler      // creates model using data from vertex buffer and often an index 
//      |               //      buffer
//      V
// Vertex Shader        // transforms model space to screen for every vertex
//      |
//      V
// Tesselation Shader   // allows subdivison of geometry based on certain rules to
//      |               //      increase mesh quality
//      V
// Geometry Shader      // like tesselation but for primitives: (e.g. triangles, lines
//      |               //      squares, etc...) not great performance and rarely used
//      V
// Rasterization        // breaks primitives into fragments (i.e. pixels) and discards 
//      |               //      pixels that fall outside screen space or fail depth test
//      V
// Fragment Shader      // for all remaining fragements, this shader determines: which 
//      |               //      framebuffer the fragement will go to, color value, and
//      |               //      depth values, based on data ( normals, coords, ...)
//      V
// Color Blending       // blending changes fragments based on previous objects like 
//                      // like how gradients and alpha work 
// * * * * * * * * * * * * 



