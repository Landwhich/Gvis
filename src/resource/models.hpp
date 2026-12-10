#pragma once

// uses range of 0 to 1 instead of default -1 to 1
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
// for custom hash function needed for vertex deduplication
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>
#include <vulkan/vulkan_raii.hpp>

#include <array>
#include <filesystem>
#include <string>
#include <vector>

#include "resource_manager.hpp"
#include "materials.hpp"
#include "device.hpp"

namespace fs = std::filesystem;

// forward decls
class Renderer;
struct Mesh : public Resource {
  public:
    struct Vertex {
        glm::vec3 pos;
        glm::vec3 color;
        //glm::vec2 texCoord;

        /*
        * Vertex bindings describe the "rate" at which vertices are parsed
        * in a sense. things like insatancing stride bytes etc...
        */
        static vk::VertexInputBindingDescription getBindingDescription();
        /*
        * Vertex attributes are each grouping of data: pos, colour, tex etc...
        */
        static std::array<vk::VertexInputAttributeDescription, 2> getAttributeDescriptions();

        bool operator==(const Vertex& other) const {
            //return pos == other.pos && color == other.color && texCoord == other.texCoord;
            return pos == other.pos && color == other.color;
        }
    };

    explicit Mesh(const std::string& id, const VulkanDevice& device, const fs::path& path) 
        : Resource(id)
        ,   device(device)
        ,   modelPath(path) {};
    ~Mesh() { Unload(); }

    bool doLoad() override;
    void doUnload() override {};

    void createBuffers(const vk::raii::CommandPool& commandPool);
    void bind(const vk::raii::CommandBuffer& commandBuffer);
    void draw(const vk::raii::CommandBuffer& commandBuffer);

  private:
    
    void createIndexBuffers(const vk::raii::CommandPool& commandPool);
    void createVertexBuffers(const vk::raii::CommandPool& commandPool);

    const VulkanDevice&         device;

    std::vector<uint32_t>       indices; 
    std::vector<Vertex>         vertices; 
    vk::raii::Buffer            vertexBuffer = nullptr; 
    vk::raii::Buffer            indexBuffer = nullptr; 
    vk::raii::DeviceMemory      vertexBufferMemory = nullptr;
    vk::raii::DeviceMemory      indexBufferMemory = nullptr;

    const fs::path& modelPath;

};
namespace std {
    template<> struct hash<Mesh::Vertex> {
        size_t operator()(Mesh::Vertex const& vertex) const {
            return ((hash<glm::vec3>()(vertex.pos) 
            ^ (hash<glm::vec3>()(vertex.color) << 1)) >> 1); 
//            ^ (hash<glm::vec2>()(vertex.texCoord) << 1);
        }
    };
}
