////
// AnvilRHI (Vulkan)
////

#include "AnvilRHI.h"

#if defined( ANVIL_RHI_VULKAN )

#include "Vulkan/VK_Pipeline.h"
#include <fstream>
#include <stdexcept>
#include <vector>
#include <vulkan/vulkan.h>

namespace ARHI
{
    static std::vector<char> ReadSpvFile( const char *_filepath )
    {
        std::ifstream file( _filepath, std::ios::ate | std::ios::binary );
        if ( !file.is_open() )
        {
            throw std::runtime_error( std::string( "Failed to open shader file: " ) + _filepath );
        }

        size_t fileSize = static_cast<size_t>( file.tellg() );
        std::vector<char> buffer( fileSize );

        file.seekg( 0 );
        file.read( buffer.data(), static_cast<std::streamsize>( fileSize ) );
        file.close();

        return buffer;
    }

    static VkShaderModule CreateShaderModule( VkDevice _device, const std::vector<char> &_code )
    {
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = _code.size();
        createInfo.pCode = reinterpret_cast<const uint32_t *>( _code.data() );

        VkShaderModule shaderModule = VK_NULL_HANDLE;
        if ( vkCreateShaderModule( _device, &createInfo, nullptr, &shaderModule ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create shader module" );
        }
        return shaderModule;
    }

    static VkFormat ToVkVertexFormat( EVertexFormat _format )
    {
        switch ( _format )
        {
            case EVertexFormat::Float2:
                return VK_FORMAT_R32G32_SFLOAT;
            case EVertexFormat::Float3:
                return VK_FORMAT_R32G32B32_SFLOAT;
            case EVertexFormat::Float4:
                return VK_FORMAT_R32G32B32A32_SFLOAT;
            default:
                throw std::runtime_error( "Unsupported vertex format" );
        }
    }

    static VkCullModeFlags ToVkCullMode( ECullMode _mode )
    {
        switch ( _mode )
        {
            case ECullMode::None:
                return VK_CULL_MODE_NONE;
            case ECullMode::Front:
                return VK_CULL_MODE_FRONT_BIT;
            case ECullMode::Back:
                return VK_CULL_MODE_BACK_BIT;
            default:
                return VK_CULL_MODE_NONE;
        }
    }

    void Pipeline::Create( const Device &_device, const SwapChain &_swapChain, const PipelineDesc &_desc )
    {
        VkDevice logicalDevice = _device.GetLogicalDevice();

        if ( _desc.UseUniformBuffer )
        {
            VkDescriptorSetLayoutBinding uboLayoutBinding{};
            uboLayoutBinding.binding = 0;
            uboLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            uboLayoutBinding.descriptorCount = 1;
            uboLayoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

            VkDescriptorSetLayoutCreateInfo layoutInfo{};
            layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
            layoutInfo.bindingCount = 1;
            layoutInfo.pBindings = &uboLayoutBinding;

            if ( vkCreateDescriptorSetLayout( logicalDevice, &layoutInfo, nullptr, &mDescriptorSetLayout ) != VK_SUCCESS )
            {
                throw std::runtime_error( "Failed to create descriptor set layout" );
            }

            VkDescriptorPoolSize poolSize{};
            poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            poolSize.descriptorCount = 1;

            VkDescriptorPoolCreateInfo poolInfo{};
            poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
            poolInfo.poolSizeCount = 1;
            poolInfo.pPoolSizes = &poolSize;
            poolInfo.maxSets = 1;

            if ( vkCreateDescriptorPool( logicalDevice, &poolInfo, nullptr, &mDescriptorPool ) != VK_SUCCESS )
            {
                throw std::runtime_error( "Failed to create descriptor pool" );
            }

            VkDescriptorSetAllocateInfo allocInfo{};
            allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
            allocInfo.descriptorPool = mDescriptorPool;
            allocInfo.descriptorSetCount = 1;
            allocInfo.pSetLayouts = &mDescriptorSetLayout;

            if ( vkAllocateDescriptorSets( logicalDevice, &allocInfo, &mDescriptorSet ) != VK_SUCCESS )
            {
                throw std::runtime_error( "Failed to allocate descriptor set" );
            }
        }

        std::vector<char> vertCode = ReadSpvFile( _desc.VertexShaderPath );
        std::vector<char> fragCode = ReadSpvFile( _desc.FragmentShaderPath );

        VkShaderModule vertShaderModule = CreateShaderModule( logicalDevice, vertCode );
        VkShaderModule fragShaderModule = CreateShaderModule( logicalDevice, fragCode );

        VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
        vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertShaderStageInfo.module = vertShaderModule;
        vertShaderStageInfo.pName = "main";

        VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
        fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragShaderStageInfo.module = fragShaderModule;
        fragShaderStageInfo.pName = "main";

        const VkPipelineShaderStageCreateInfo shaderStages[2] = { vertShaderStageInfo, fragShaderStageInfo };

        VkVertexInputBindingDescription bindingDescription{};
        bindingDescription.binding = 0;
        bindingDescription.stride = _desc.Layout.Stride;
        bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        std::vector<VkVertexInputAttributeDescription> attributeDescriptions( _desc.Layout.Attributes.size() );
        for ( size_t i = 0; i < _desc.Layout.Attributes.size(); ++i )
        {
            attributeDescriptions[i].binding = 0;
            attributeDescriptions[i].location = _desc.Layout.Attributes[i].Location;
            attributeDescriptions[i].format = ToVkVertexFormat( _desc.Layout.Attributes[i].Format );
            attributeDescriptions[i].offset = _desc.Layout.Attributes[i].Offset;
        }

        VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
        vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        if ( _desc.Layout.Stride > 0 && !attributeDescriptions.empty() )
        {
            vertexInputInfo.vertexBindingDescriptionCount = 1;
            vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
            vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>( attributeDescriptions.size() );
            vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();
        }

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssembly.primitiveRestartEnable = VK_FALSE;

        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        const VkDynamicState dynamicStates[2] = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR
        };

        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = 2;
        dynamicState.pDynamicStates = dynamicStates;

        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.depthClampEnable = VK_FALSE;
        rasterizer.rasterizerDiscardEnable = VK_FALSE;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.lineWidth = 1.0f;
        rasterizer.cullMode = ToVkCullMode( _desc.CullMode );
        rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterizer.depthBiasEnable = VK_FALSE;

        VkPipelineMultisampleStateCreateInfo multisampling{};
        multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampling.sampleShadingEnable = VK_FALSE;
        multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = _desc.EnableDepthTest ? VK_TRUE : VK_FALSE;
        depthStencil.depthWriteEnable = _desc.EnableDepthWrite ? VK_TRUE : VK_FALSE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
        depthStencil.depthBoundsTestEnable = VK_FALSE;
        depthStencil.stencilTestEnable = VK_FALSE;

        VkPipelineColorBlendAttachmentState colorBlendAttachment{};
        colorBlendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT |
            VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT |
            VK_COLOR_COMPONENT_A_BIT;
        colorBlendAttachment.blendEnable = VK_FALSE;

        VkPipelineColorBlendStateCreateInfo colorBlending{};
        colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlending.logicOpEnable = VK_FALSE;
        colorBlending.attachmentCount = 1;
        colorBlending.pAttachments = &colorBlendAttachment;

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        if ( mDescriptorSetLayout != nullptr )
        {
            pipelineLayoutInfo.setLayoutCount = 1;
            pipelineLayoutInfo.pSetLayouts = &mDescriptorSetLayout;
        }

        if ( vkCreatePipelineLayout( logicalDevice, &pipelineLayoutInfo, nullptr, &mPipelineLayout ) != VK_SUCCESS )
        {
            vkDestroyShaderModule( logicalDevice, fragShaderModule, nullptr );
            vkDestroyShaderModule( logicalDevice, vertShaderModule, nullptr );
            throw std::runtime_error( "Failed to create pipeline layout" );
        }

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = shaderStages;
        pipelineInfo.pVertexInputState = &vertexInputInfo;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisampling;
        pipelineInfo.pDepthStencilState = &depthStencil;
        pipelineInfo.pColorBlendState = &colorBlending;
        pipelineInfo.pDynamicState = &dynamicState;
        pipelineInfo.layout = mPipelineLayout;
        pipelineInfo.renderPass = _swapChain.GetRenderPass();
        pipelineInfo.subpass = 0;

        VkResult result = vkCreateGraphicsPipelines( logicalDevice, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &mGraphicsPipeline );

        vkDestroyShaderModule( logicalDevice, fragShaderModule, nullptr );
        vkDestroyShaderModule( logicalDevice, vertShaderModule, nullptr );

        if ( result != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create graphics pipeline" );
        }
    }

    void Pipeline::BindUniformBuffer( const Device &_device, const Buffer &_uniformBuffer, uint32_t _binding )
    {
        if ( mDescriptorSet == nullptr )
        {
            return;
        }

        VkDescriptorBufferInfo bufferInfo{};
        bufferInfo.buffer = _uniformBuffer.GetBuffer();
        bufferInfo.offset = 0;
        bufferInfo.range = _uniformBuffer.GetSize();

        VkWriteDescriptorSet descriptorWrite{};
        descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrite.dstSet = mDescriptorSet;
        descriptorWrite.dstBinding = _binding;
        descriptorWrite.dstArrayElement = 0;
        descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptorWrite.descriptorCount = 1;
        descriptorWrite.pBufferInfo = &bufferInfo;

        vkUpdateDescriptorSets( _device.GetLogicalDevice(), 1, &descriptorWrite, 0, nullptr );
    }

    void Pipeline::Destroy( const Device &_device )
    {
        VkDevice logicalDevice = _device.GetLogicalDevice();

        if ( mGraphicsPipeline != nullptr )
        {
            vkDestroyPipeline( logicalDevice, mGraphicsPipeline, nullptr );
            mGraphicsPipeline = nullptr;
        }

        if ( mPipelineLayout != nullptr )
        {
            vkDestroyPipelineLayout( logicalDevice, mPipelineLayout, nullptr );
            mPipelineLayout = nullptr;
        }

        if ( mDescriptorPool != nullptr )
        {
            vkDestroyDescriptorPool( logicalDevice, mDescriptorPool, nullptr );
            mDescriptorPool = nullptr;
            mDescriptorSet = nullptr;
        }

        if ( mDescriptorSetLayout != nullptr )
        {
            vkDestroyDescriptorSetLayout( logicalDevice, mDescriptorSetLayout, nullptr );
            mDescriptorSetLayout = nullptr;
        }
    }
} // namespace ARHI

#endif