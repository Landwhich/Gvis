// #pragma once
// 
// #define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
// #include <vulkan/vulkan_raii.hpp>
// 
// #include "resource_manager.hpp"
// #include "vulkan_shared.h"
// 
// namespace gv = GVIS;
// 
// struct Texture : public Resource{
// 
//     explicit Texture(const std::string& id) : Resource(id) {};
//     ~Texture() override { Unload(); } 
// 
//     bool doLoad(const Renderer& renderer) override;
//     void doUnload() override;
// 
//     const vk::raii::ImageView& getImageView() const { return textureImageView; }
//     const vk::raii::Sampler& getSampler() const { return textureSampler; }
// 
//   private:
//     std::string                 name; 
// 
//     vk::raii::Image             textureImage = nullptr;
//     vk::raii::DeviceMemory      textureImageMemory = nullptr;
//     vk::raii::ImageView         textureImageView = nullptr;   
//     vk::raii::Sampler           textureSampler = nullptr;
//     
// };
