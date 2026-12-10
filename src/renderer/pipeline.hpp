#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <cstdint>
#include <type_traits>

enum class PipelineType : uint32_t{
    // Masks:
    Fill        = 1 << 8,   
    Line        = 1 << 9,   
    // lops off the 255 subtype bits
    CategoryMask        = 0xFF00,
    // All pipeline subtypes
    DefaultFill = Fill | 1,
};

constexpr PipelineType operator&(const PipelineType& left, const PipelineType& right) noexcept{ 
    using T = std::underlying_type_t<PipelineType>;
    return static_cast<PipelineType>(static_cast<T>(left) & static_cast<T>(right)); 
}

class Pipeline{
    const vk::raii::Device&                 device;
    const vk::raii::DescriptorSetLayout&    descriptorLayout;

    vk::raii::Pipeline                      vkpipeline = nullptr; 
    vk::raii::PipelineLayout                pipelineLayout = nullptr;

  public:
    explicit Pipeline(
        const vk::raii::Device& device
        , const vk::raii::DescriptorSetLayout& descriptorLayout
        , const PipelineType pipelineType
        , const vk::SurfaceFormatKHR swapchainSurfaceFormat 
        , vk::Format depthFormat   
    );
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(Pipeline&) = delete;
    Pipeline(Pipeline&&) = delete;
    Pipeline& operator=(Pipeline&&) = delete;
    ~Pipeline() = default; 


    void create(
        vk::SurfaceFormatKHR swapChainSurfaceFormat, vk::Format depthFormat, const PipelineType type);

    const vk::raii::Pipeline& pipeline() const {return vkpipeline;}
    const vk::raii::PipelineLayout& layout() const {return pipelineLayout;}

    // * * * * * * 
    // pipeline layout generation
    // static const vk::raii::PipelineLayout graphicsLayout(
    //        std::string_view shaderFileName, const vk::raii::Device& device);
};
