#include "models.hpp"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#pragma GCC diagnostic pop


#include <iostream>

/*
 * tiny obj impl
 */
bool Mesh::doLoad(){
    tinyobj::attrib_t                attrib;
    std::vector<tinyobj::shape_t>    shapes;
    std::vector<tinyobj::material_t> materials;
    std::string                      warn, err;
    
    std::unordered_map<Vertex, uint32_t> uniqueVertices{};

    fs::path path{("resources/models") / this->modelPath}; 

    if (!tinyobj::LoadObj(
        &attrib, &shapes, &materials, &warn, &err, path.string().c_str())
    ) {
        std::cerr << modelPath.string();
        return false;
    }

    for (const auto& shape : shapes){
        for (const auto& index : shape.mesh.indices){
            Vertex vertex{};

            vertex.pos = {
                attrib.vertices[3 * index.vertex_index + 0],
                attrib.vertices[3 * index.vertex_index + 1],
                attrib.vertices[3 * index.vertex_index + 2]
            };

            //if (!attrib.texcoords.empty()) {
            //    vertex.texCoord = {
            //        attrib.texcoords[2 * index.texcoord_index + 0],
            //        1.0f - attrib.texcoords[2 * index.texcoord_index + 1]
            //    };
            //}

            vertex.color = {1.0f, 1.0f, 1.0f};

            auto [it, inserted] = uniqueVertices.insert({vertex, static_cast<uint32_t>(this->vertices.size())});
            if (inserted)
                this->vertices.push_back(vertex);

            indices.push_back(it->second);
        }
    }
    return true;
}


void Mesh::createBuffers(const vk::raii::CommandPool& commandPool) {
    createIndexBuffers(commandPool);
    createVertexBuffers(commandPool);
}

void Mesh::createIndexBuffers(const vk::raii::CommandPool& commandPool) {
    vk::DeviceSize bufferSize = sizeof(indices[0]) * indices.size();

    auto [stagingBuffer, stagingBufferMemory] = device.createBuffer(
        bufferSize, 
        vk::BufferUsageFlagBits::eTransferSrc, 
        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
    );

    void *data = stagingBufferMemory.mapMemory(0, bufferSize);
    memcpy(data, indices.data(), (size_t) bufferSize);
    stagingBufferMemory.unmapMemory();

    std::tie(indexBuffer, indexBufferMemory) = device.createBuffer(
        bufferSize, 
        vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst, 
        vk::MemoryPropertyFlagBits::eDeviceLocal
    );

    device.copyBuffer(commandPool, stagingBuffer, indexBuffer, bufferSize);
}


void Mesh::createVertexBuffers(const vk::raii::CommandPool& commandPool) {
    auto vertexCount = static_cast<uint32_t>(vertices.size());
    assert(vertexCount >= 3 && "Vertex count must be at least 3");
    VkDeviceSize bufferSize = sizeof(vertices[0]) * vertexCount;

    auto [stagingBuffer, stagingBufferMemory] = device.createBuffer(
        bufferSize
        ,   vk::BufferUsageFlagBits::eTransferSrc
        ,   vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
    );

    void *dataStaging = stagingBufferMemory.mapMemory(0, bufferSize);
    memcpy(dataStaging, vertices.data(), bufferSize);
    stagingBufferMemory.unmapMemory();

    std::tie(vertexBuffer, vertexBufferMemory) = device.createBuffer(
        bufferSize, 
        vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst, 
        vk::MemoryPropertyFlagBits::eDeviceLocal
    );

    device.copyBuffer(commandPool, stagingBuffer, vertexBuffer, bufferSize);
}

void Mesh::bind(const vk::raii::CommandBuffer& commandBuffer){
    commandBuffer.bindVertexBuffers(0, *vertexBuffer, {0});
    commandBuffer.bindIndexBuffer(*indexBuffer, 0, vk::IndexTypeValue<decltype(indices)::value_type>::value);
}

void Mesh::draw(const vk::raii::CommandBuffer& commandBuffer){
    commandBuffer.drawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);
}

vk::VertexInputBindingDescription Mesh::Vertex::getBindingDescription() {
    return {
        .binding = 0
        , .stride = sizeof(Vertex)
        , .inputRate = vk::VertexInputRate::eVertex
    };
}

std::array<vk::VertexInputAttributeDescription, 2> Mesh::Vertex::getAttributeDescriptions() {
    return {{
        {.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, pos)}
        ,   {.location = 1, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, color)}
        //,   {.location = 2, .binding = 0, .format = vk::Format::eR32G32Sfloat, .offset = offsetof(Vertex, texCoord)}
    }};
}

