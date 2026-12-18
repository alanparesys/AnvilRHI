////
// AnvilRHI (Vulkan)
////

#pragma once

#if defined( ANVIL_RHI_VULKAN )

#include "../ARHI_Types.h"
#include "VK_Buffer.h"
#include "VK_Device.h"
#include "VK_SwapChain.h"

struct VkPipelineLayout_T;
struct VkPipeline_T;
struct VkDescriptorSetLayout_T;
struct VkDescriptorPool_T;
struct VkDescriptorSet_T;

namespace ARHI
{
    class Pipeline
    {
    private:
        VkDescriptorSetLayout_T *mDescriptorSetLayout = nullptr;
        VkDescriptorPool_T *mDescriptorPool = nullptr;
        VkDescriptorSet_T *mDescriptorSet = nullptr;
        VkPipelineLayout_T *mPipelineLayout = nullptr;
        VkPipeline_T *mGraphicsPipeline = nullptr;

    public:
        void Create( const Device &_device, const SwapChain &_swapChain, const PipelineDesc &_desc );
        void Destroy( const Device &_device );

        void BindUniformBuffer( const Device &_device, const Buffer &_uniformBuffer, uint32_t _binding = 0 );

        VkPipelineLayout_T *GetLayout() const { return mPipelineLayout; }
        VkPipeline_T *GetPipeline() const { return mGraphicsPipeline; }
        VkDescriptorSet_T *GetDescriptorSet() const { return mDescriptorSet; }
    };
} // namespace ARHI

#endif